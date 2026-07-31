#pragma once

#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>

// CUDA error-checking macro — wraps API calls and aborts with a readable message.
#define cudaCheckError(call)                                                     \
    do {                                                                         \
        cudaError_t err = (call);                                                \
        if (err != cudaSuccess) {                                                \
            fprintf(stderr, "CUDA error at %s:%d — %s\n", __FILE__, __LINE__,   \
                    cudaGetErrorString(err));                                    \
            exit(EXIT_FAILURE);                                                  \
        }                                                                        \
    } while (0)

// Aggregated analytics produced by the GPU kernel.
struct AnalyticsResult {
    int   error_count;        // Total ERROR-level logs (level == 2)
    int   warn_count;         // Total WARN-level logs  (level == 1)
    float avg_response_time;  // Mean response time across all logs (ms)
};

// Analytics kernel — one thread per log entry (defined in parser_kernel.cu).
__global__ void analyzeLogsKernel(
    const int*   d_levels,
    const float* d_response_times,
    int          num_logs,
    int*         d_error_count,
    int*         d_warn_count,
    float*       d_response_time_sum
);

// Recommended thread-block size for this workload (256 threads → 8 warps).
constexpr int kBlockSize = 256;
