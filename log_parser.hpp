#pragma once

#include "log_generator.hpp"  // LogSoA, LogLevel

#include <string>
#include <cstddef>

// Supported log file formats.
enum class LogFormat {
    AUTO,      // Auto-detect from file content
    APACHE,    // Apache Combined Log Format (HTTP access logs)
    HDFS,      // Hadoop Distributed File System application logs
    SYSLOG,    // Linux / Unix syslog format
    GENERIC    // Generic format: ISO timestamp + [LEVEL] + message
};

// Parse a text-based log file into SoA layout for GPU processing.
//
// Reads the file line-by-line on the CPU, extracts log severity level and
// response time (where available), and populates a LogSoA struct identical
// to what generateLogs() produces.
//
// Parameters:
//   filepath  — path to the log file on disk
//   format    — explicit format hint, or AUTO to detect from content
//
// Returns:
//   LogSoA with levels[], response_times[], and ids[] populated.
//   Prints parsing statistics (total lines, parsed, skipped) to stdout.
LogSoA parseLogFile(const std::string& filepath,
                    LogFormat format = LogFormat::AUTO);

// Convert a format name string (e.g. "apache") to LogFormat enum.
// Returns LogFormat::AUTO for unrecognised strings.
LogFormat formatFromString(const std::string& name);

// Human-readable name for a LogFormat value.
const char* formatToString(LogFormat fmt);
