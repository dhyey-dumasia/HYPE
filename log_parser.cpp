#include "log_parser.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

namespace {

// Case-insensitive substring search.
bool containsCI(const std::string& haystack, const char* needle) {
    const std::size_t nLen = std::strlen(needle);
    if (nLen > haystack.size()) return false;
    for (std::size_t i = 0; i <= haystack.size() - nLen; ++i) {
        bool match = true;
        for (std::size_t j = 0; j < nLen; ++j) {
            if (std::tolower(static_cast<unsigned char>(haystack[i + j])) !=
                std::tolower(static_cast<unsigned char>(needle[j]))) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

// Extract the first integer starting at `pos` in `line`.  Advances `pos`
// past the integer.  Returns -1 if no digit is found.
int extractInt(const std::string& line, std::size_t& pos) {
    while (pos < line.size() && !std::isdigit(static_cast<unsigned char>(line[pos])))
        ++pos;
    if (pos >= line.size()) return -1;
    int val = 0;
    while (pos < line.size() && std::isdigit(static_cast<unsigned char>(line[pos]))) {
        val = val * 10 + (line[pos] - '0');
        ++pos;
    }
    return val;
}

// Extract a floating-point number starting at `pos`.  Returns -1.0f on failure.
float extractFloat(const std::string& line, std::size_t& pos) {
    while (pos < line.size() &&
           !std::isdigit(static_cast<unsigned char>(line[pos])) &&
           line[pos] != '.')
        ++pos;
    if (pos >= line.size()) return -1.0f;

    float val    = 0.0f;
    bool  hasDot = false;
    float frac   = 1.0f;
    while (pos < line.size() &&
           (std::isdigit(static_cast<unsigned char>(line[pos])) || line[pos] == '.')) {
        if (line[pos] == '.') {
            if (hasDot) break;  // second dot → stop
            hasDot = true;
        } else {
            if (hasDot) {
                frac *= 0.1f;
                val += (line[pos] - '0') * frac;
            } else {
                val = val * 10.0f + (line[pos] - '0');
            }
        }
        ++pos;
    }
    return val;
}

// Map an HTTP status code to a LogLevel integer (0=INFO, 1=WARN, 2=ERROR).
int httpStatusToLevel(int code) {
    if (code >= 500) return 2;  // 5xx → ERROR
    if (code >= 400) return 1;  // 4xx → WARN
    return 0;                   // 1xx/2xx/3xx → INFO
}

// Scan a line for severity keywords and return a LogLevel integer.
// Searches for ERROR first (most specific), then WARN/WARNING, else INFO.
int keywordToLevel(const std::string& line) {
    if (containsCI(line, "ERROR") || containsCI(line, "FATAL") ||
        containsCI(line, "CRIT"))
        return 2;
    if (containsCI(line, "WARN"))
        return 1;
    return 0;  // INFO / DEBUG / TRACE / unknown → INFO
}

// ---------------------------------------------------------------------------
// Format-specific parsers
// ---------------------------------------------------------------------------

// -- Apache Combined Log Format --
// Example:
//   127.0.0.1 - frank [10/Oct/2023:13:55:36 -0700] "GET /api HTTP/1.1" 200 2326 "..." "..."
//
// Fields: IP ident user [timestamp] "request" status bytes "referer" "ua"
// We extract: status (field after closing quote of request) and bytes.
bool parseApacheLine(const std::string& line, int& level, float& responseTime) {
    // Find the closing quote of the request field.  The request string is the
    // first quoted substring after the ']' of the timestamp.
    std::size_t reqEnd = std::string::npos;
    {
        auto bracket = line.find(']');
        if (bracket == std::string::npos) return false;
        auto qOpen = line.find('"', bracket);
        if (qOpen == std::string::npos) return false;
        reqEnd = line.find('"', qOpen + 1);
        if (reqEnd == std::string::npos) return false;
    }

    // Status code is the next integer after the closing quote.
    std::size_t pos = reqEnd + 1;
    int status = extractInt(line, pos);
    if (status < 100 || status > 599) return false;

    level = httpStatusToLevel(status);

    // Bytes sent is the next integer.
    int bytes = extractInt(line, pos);
    responseTime = (bytes > 0) ? static_cast<float>(bytes) : 0.0f;

    return true;
}

// -- HDFS log format --
// Example:
//   081109 203518 148 INFO dfs.DataNode$DataXceiver: Receiving block ...
//
// Fields: date time pid LEVEL component: message
bool parseHDFSLine(const std::string& line, int& level, float& responseTime) {
    // The level keyword is typically the 4th whitespace-delimited token.
    int tokenIndex = 0;
    std::size_t i  = 0;
    while (i < line.size() && tokenIndex < 3) {
        // skip whitespace
        while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        // skip token
        while (i < line.size() && !std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        ++tokenIndex;
    }
    // skip whitespace before level token
    while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i]))) ++i;

    // Read the level token.
    std::size_t start = i;
    while (i < line.size() && !std::isspace(static_cast<unsigned char>(line[i]))) ++i;
    std::string token = line.substr(start, i - start);

    if (token == "ERROR" || token == "FATAL")
        level = 2;
    else if (token == "WARN" || token == "WARNING")
        level = 1;
    else
        level = 0;  // INFO, DEBUG, TRACE

    responseTime = 0.0f;  // HDFS logs don't carry timing info
    return true;
}

// -- Syslog format --
// Example:
//   Jun 14 15:16:01 combo sshd(pam_unix)[19939]: authentication failure; ...
//
// No structured severity field — we keyword-scan the message portion.
bool parseSyslogLine(const std::string& line, int& level, float& responseTime) {
    if (line.empty()) return false;
    level        = keywordToLevel(line);
    responseTime = 0.0f;
    return true;
}

// -- Generic format --
// Example:
//   2023-10-10 13:55:36.123 [INFO] [Thread-1] msg response_time=12.5ms
//
// We look for a bracketed level token and an optional response_time=<float>
// field.
bool parseGenericLine(const std::string& line, int& level, float& responseTime) {
    if (line.empty()) return false;

    // --- level ---
    // Search for [INFO], [WARN], [ERROR], etc.
    level = 0;  // default INFO
    auto lb = line.find('[');
    while (lb != std::string::npos) {
        auto rb = line.find(']', lb + 1);
        if (rb == std::string::npos) break;
        std::string tag = line.substr(lb + 1, rb - lb - 1);
        // Uppercase for comparison.
        for (auto& c : tag) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (tag == "ERROR" || tag == "FATAL" || tag == "CRITICAL") {
            level = 2; break;
        } else if (tag == "WARN" || tag == "WARNING") {
            level = 1; break;
        } else if (tag == "INFO" || tag == "DEBUG" || tag == "TRACE") {
            level = 0; break;
        }
        lb = line.find('[', rb + 1);
    }

    // --- response time ---
    responseTime = 0.0f;
    auto rt_pos = line.find("response_time=");
    if (rt_pos == std::string::npos) rt_pos = line.find("rt=");
    if (rt_pos == std::string::npos) rt_pos = line.find("latency=");
    if (rt_pos == std::string::npos) rt_pos = line.find("duration=");
    if (rt_pos != std::string::npos) {
        std::size_t eq = line.find('=', rt_pos);
        if (eq != std::string::npos) {
            ++eq;
            responseTime = extractFloat(line, eq);
            if (responseTime < 0.0f) responseTime = 0.0f;
        }
    }

    return true;
}

// ---------------------------------------------------------------------------
// Auto-detection
// ---------------------------------------------------------------------------

// Inspect the first non-empty lines of the file to guess the format.
LogFormat detectFormat(std::ifstream& file) {
    const int kSampleLines = 20;
    std::string line;
    int apacheScore  = 0;
    int hdfsScore    = 0;
    int syslogScore  = 0;
    int genericScore = 0;
    int sampled      = 0;

    auto startPos = file.tellg();

    while (sampled < kSampleLines && std::getline(file, line)) {
        if (line.empty()) continue;
        ++sampled;

        // Apache heuristic: contains a quoted HTTP request and a bracketed
        // timestamp like [10/Oct/2023:...]
        if (line.find('"') != std::string::npos &&
            line.find('[') != std::string::npos &&
            (containsCI(line, "GET") || containsCI(line, "POST") ||
             containsCI(line, "PUT") || containsCI(line, "HEAD") ||
             containsCI(line, "DELETE"))) {
            apacheScore += 3;
        }

        // HDFS heuristic: starts with 6 digits (YYMMDD) and contains
        // dfs.DataNode or dfs.FSNamesystem etc.
        if (line.size() > 6 &&
            std::isdigit(static_cast<unsigned char>(line[0])) &&
            std::isdigit(static_cast<unsigned char>(line[5])) &&
            containsCI(line, "dfs.")) {
            hdfsScore += 3;
        }

        // Syslog heuristic: starts with a 3-letter month abbreviation.
        if (line.size() > 15) {
            // Months: Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec
            std::string mon = line.substr(0, 3);
            for (auto& c : mon) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            static const char* months[] = {
                "JAN","FEB","MAR","APR","MAY","JUN",
                "JUL","AUG","SEP","OCT","NOV","DEC"
            };
            for (auto m : months) {
                if (mon == m) { syslogScore += 2; break; }
            }
        }

        // Generic heuristic: bracketed level tag like [INFO]
        if (line.find("[INFO]")  != std::string::npos ||
            line.find("[WARN]")  != std::string::npos ||
            line.find("[ERROR]") != std::string::npos ||
            line.find("[DEBUG]") != std::string::npos) {
            genericScore += 2;
        }
    }

    // Seek back to where we were (or beginning).
    file.clear();
    file.seekg(startPos);

    // Pick the highest-scoring format.
    int maxScore = 0;
    LogFormat best = LogFormat::GENERIC;  // fallback

    if (apacheScore > maxScore) { maxScore = apacheScore; best = LogFormat::APACHE; }
    if (hdfsScore   > maxScore) { maxScore = hdfsScore;   best = LogFormat::HDFS;   }
    if (syslogScore > maxScore) { maxScore = syslogScore; best = LogFormat::SYSLOG; }
    if (genericScore> maxScore) { maxScore = genericScore; best = LogFormat::GENERIC;}

    return best;
}

}  // anonymous namespace

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

LogFormat formatFromString(const std::string& name) {
    std::string lower = name;
    for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    if (lower == "apache")  return LogFormat::APACHE;
    if (lower == "hdfs")    return LogFormat::HDFS;
    if (lower == "syslog")  return LogFormat::SYSLOG;
    if (lower == "generic") return LogFormat::GENERIC;
    if (lower == "auto")    return LogFormat::AUTO;
    return LogFormat::AUTO;
}

const char* formatToString(LogFormat fmt) {
    switch (fmt) {
        case LogFormat::AUTO:    return "auto";
        case LogFormat::APACHE:  return "Apache";
        case LogFormat::HDFS:    return "HDFS";
        case LogFormat::SYSLOG:  return "Syslog";
        case LogFormat::GENERIC: return "Generic";
    }
    return "unknown";
}

LogSoA parseLogFile(const std::string& filepath, LogFormat format) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        fprintf(stderr, "[ERROR] Cannot open log file: %s\n", filepath.c_str());
        return {};
    }

    // --- Estimate line count for pre-allocation ---
    file.seekg(0, std::ios::end);
    const auto fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // Rough estimate: average log line ≈ 120 bytes.
    const std::size_t estimatedLines =
        static_cast<std::size_t>(fileSize) / 120 + 1024;

    // --- Auto-detect format if needed ---
    if (format == LogFormat::AUTO) {
        format = detectFormat(file);
        // detectFormat already seeks back to start.
    }

    printf("[Parser] File   : %s\n", filepath.c_str());
    printf("[Parser] Format : %s\n", formatToString(format));
    printf("[Parser] Size   : %.2f MB\n",
           static_cast<double>(fileSize) / (1024.0 * 1024.0));

    // --- Select the line parser ---
    using LineFn = bool(*)(const std::string&, int&, float&);
    LineFn parseLine = nullptr;

    switch (format) {
        case LogFormat::APACHE:  parseLine = parseApacheLine;  break;
        case LogFormat::HDFS:    parseLine = parseHDFSLine;    break;
        case LogFormat::SYSLOG:  parseLine = parseSyslogLine;  break;
        case LogFormat::GENERIC: parseLine = parseGenericLine; break;
        default:                 parseLine = parseGenericLine; break;
    }

    // --- Parse ---
    LogSoA logs;
    logs.ids.reserve(estimatedLines);
    logs.levels.reserve(estimatedLines);
    logs.response_times.reserve(estimatedLines);

    std::string line;
    int lineNum   = 0;
    int parsed    = 0;
    int skipped   = 0;

    while (std::getline(file, line)) {
        ++lineNum;

        // Strip trailing \r (Windows line endings).
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty()) {
            ++skipped;
            continue;
        }

        int   level        = 0;
        float responseTime = 0.0f;

        if (parseLine(line, level, responseTime)) {
            logs.ids.push_back(parsed);
            logs.levels.push_back(level);
            logs.response_times.push_back(responseTime);
            ++parsed;
        } else {
            ++skipped;
        }
    }

    printf("[Parser] Lines  : %d total, %d parsed, %d skipped\n",
           lineNum, parsed, skipped);

    return logs;
}
