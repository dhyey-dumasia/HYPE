#include "log_generator.hpp"
#include "log_parser.hpp"
#include "parser_kernel.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

using Clock = std::chrono::high_resolution_clock;
using Ms    = std::chrono::duration<double, std::milli>;

constexpr std::size_t kDefaultNumLogs = 10'000'000;

void printUsage(const char* prog) {
    printf("Usage:\n");
    printf("  %s                          Synthetic mode (%zu logs)\n",
           prog, kDefaultNumLogs);
    printf("  %s <file>                   Parse log file (auto-detect format)\n", prog);
    printf("  %s <file> <format>          Parse log file with explicit format\n", prog);
    printf("\nSupported formats: apache, hdfs, syslog, generic, auto\n");
}

void printBanner(const char* mode, std::size_t numLogs) {
    puts("============================================================");
    puts("  High-Throughput Log Stream Parser & Analytics Engine");
    puts("============================================================");
    printf("  Mode         : %s\n", mode);
    printf("  Log records  : %zu\n", numLogs);
    puts("  Memory layout: Structure of Arrays (SoA)");
    puts("============================================================\n");
}

void printResults(const AnalyticsResult& r, std::size_t total) {
    const int info_count = static_cast<int>(total) - r.error_count - r.warn_count;

    puts("\n--- Analytics Results ---");
    printf("  ERROR count          : %d  (%.2f%%)\n", r.error_count,
           100.0 * r.error_count / static_cast<double>(total));
    printf("  WARN  count          : %d  (%.2f%%)\n", r.warn_count,
           100.0 * r.warn_count / static_cast<double>(total));
    printf("  INFO  count          : %d  (%.2f%%)\n", info_count,
           100.0 * info_count / static_cast<double>(total));
    printf("  Avg response time    : %.4f ms\n", r.avg_response_time);
}

}  // namespace

int main(int argc, char* argv[]) {
    // ------------------------------------------------------------------
    // Argument parsing
    // ------------------------------------------------------------------
    if (argc > 1 && (std::strcmp(argv[1], "-h") == 0 ||
                     std::strcmp(argv[1], "--help") == 0)) {
        printUsage(argv[0]);
        return EXIT_SUCCESS;
    }

    const bool fileMode = (argc >= 2);

    // ------------------------------------------------------------------
    // Phase 1 — Log ingestion (CPU)
    // ------------------------------------------------------------------
    LogSoA logs;

    if (fileMode) {
        // --- File mode: parse a real log file ---
        const std::string filepath = argv[1];
        LogFormat format = LogFormat::AUTO;
        if (argc >= 3) {
            format = formatFromString(argv[2]);
        }

        const auto t_parse_start = Clock::now();
        logs = parseLogFile(filepath, format);
        const auto t_parse_end = Clock::now();

        if (logs.count() == 0) {
            fprintf(stderr, "[ERROR] No log records parsed from %s\n",
                    filepath.c_str());
            return EXIT_FAILURE;
        }

        printBanner("File (real-world dataset)", logs.count());
        printf("[CPU] Log file parsing   : %.3f ms\n",
               Ms(t_parse_end - t_parse_start).count());
    } else {
        // --- Synthetic mode: generate random logs ---
        printBanner("Synthetic (generated)", kDefaultNumLogs);

        const auto t_gen_start = Clock::now();
        logs = generateLogs(kDefaultNumLogs);
        const auto t_gen_end = Clock::now();
        printf("[CPU] Log generation     : %.3f ms\n",
               Ms(t_gen_end - t_gen_start).count());
    }

    const int n = static_cast<int>(logs.count());

    // ------------------------------------------------------------------
    // Phase 2 — GPU device allocation
    // ------------------------------------------------------------------
    int*   d_levels            = nullptr;
    float* d_response_times    = nullptr;
    int*   d_error_count       = nullptr;
    int*   d_warn_count        = nullptr;
    float* d_response_time_sum = nullptr;

    cudaCheckError(cudaMalloc(&d_levels,            n * sizeof(int)));
    cudaCheckError(cudaMalloc(&d_response_times,    n * sizeof(float)));
    cudaCheckError(cudaMalloc(&d_error_count,       sizeof(int)));
    cudaCheckError(cudaMalloc(&d_warn_count,        sizeof(int)));
    cudaCheckError(cudaMalloc(&d_response_time_sum, sizeof(float)));

    cudaCheckError(cudaMemset(d_error_count,       0, sizeof(int)));
    cudaCheckError(cudaMemset(d_warn_count,        0, sizeof(int)));
    cudaCheckError(cudaMemset(d_response_time_sum, 0, sizeof(float)));

    // ------------------------------------------------------------------
    // Phase 3 — H2D transfer (SoA: levels + response_times)
    // ------------------------------------------------------------------
    const auto t_h2d_start = Clock::now();

    cudaCheckError(cudaMemcpy(d_levels,         logs.levels.data(),         n * sizeof(int),   cudaMemcpyHostToDevice));
    cudaCheckError(cudaMemcpy(d_response_times, logs.response_times.data(), n * sizeof(float), cudaMemcpyHostToDevice));

    const auto t_h2d_end = Clock::now();
    printf("[GPU] H2D transfer       : %.3f ms  (%.1f MB)\n",
           Ms(t_h2d_end - t_h2d_start).count(),
           (n * (sizeof(int) + sizeof(float))) / (1024.0 * 1024.0));

    // ------------------------------------------------------------------
    // Phase 4 — Analytics kernel (one thread per log)
    // ------------------------------------------------------------------
    const int grid_size = (n + kBlockSize - 1) / kBlockSize;

    const auto t_kernel_start = Clock::now();

    analyzeLogsKernel<<<grid_size, kBlockSize>>>(
        d_levels, d_response_times, n,
        d_error_count, d_warn_count, d_response_time_sum
    );
    cudaCheckError(cudaGetLastError());
    cudaCheckError(cudaDeviceSynchronize());

    const auto t_kernel_end = Clock::now();
    printf("[GPU] Analytics kernel   : %.3f ms  (%d blocks × %d threads)\n",
           Ms(t_kernel_end - t_kernel_start).count(), grid_size, kBlockSize);

    // ------------------------------------------------------------------
    // Phase 5 — D2H readback of reduction results
    // ------------------------------------------------------------------
    const auto t_d2h_start = Clock::now();

    AnalyticsResult result{};
    float response_time_sum = 0.0f;

    cudaCheckError(cudaMemcpy(&result.error_count,  d_error_count,       sizeof(int),   cudaMemcpyDeviceToHost));
    cudaCheckError(cudaMemcpy(&result.warn_count,   d_warn_count,        sizeof(int),   cudaMemcpyDeviceToHost));
    cudaCheckError(cudaMemcpy(&response_time_sum,   d_response_time_sum, sizeof(float), cudaMemcpyDeviceToHost));

    const auto t_d2h_end = Clock::now();
    printf("[GPU] D2H transfer       : %.3f ms\n", Ms(t_d2h_end - t_d2h_start).count());

    result.avg_response_time = (n > 0)
        ? response_time_sum / static_cast<float>(n)
        : 0.0f;

    // ------------------------------------------------------------------
    // Cleanup
    // ------------------------------------------------------------------
    cudaCheckError(cudaFree(d_levels));
    cudaCheckError(cudaFree(d_response_times));
    cudaCheckError(cudaFree(d_error_count));
    cudaCheckError(cudaFree(d_warn_count));
    cudaCheckError(cudaFree(d_response_time_sum));

    printResults(result, static_cast<std::size_t>(n));

    const double h2d_ms    = Ms(t_h2d_end - t_h2d_start).count();
    const double kernel_ms = Ms(t_kernel_end - t_kernel_start).count();
    const double d2h_ms    = Ms(t_d2h_end - t_d2h_start).count();
    const double total_gpu = h2d_ms + kernel_ms + d2h_ms;

    puts("\n--- Performance Summary ---");
    printf("  H2D transfer           : %.3f ms  (%.1f%%)\n", h2d_ms,    100.0 * h2d_ms / total_gpu);
    printf("  Kernel execution       : %.3f ms  (%.1f%%)\n", kernel_ms, 100.0 * kernel_ms / total_gpu);
    printf("  D2H transfer           : %.3f ms  (%.1f%%)\n", d2h_ms,    100.0 * d2h_ms / total_gpu);
    printf("  Total GPU pipeline     : %.3f ms\n", total_gpu);
    printf("  Throughput             : %.2f M logs/sec\n",
           static_cast<double>(n) / total_gpu / 1'000.0);

    return EXIT_SUCCESS;
}
