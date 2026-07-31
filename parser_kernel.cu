#include "parser_kernel.hpp"

// Device-side log level constants (must match LogLevel enum on host).
constexpr int kLevelWarn  = 1;
constexpr int kLevelError = 2;

// ---------------------------------------------------------------------------
// Analytics kernel — one thread per log entry.
//
// Each thread reads a single level and response time from SoA arrays (coalesced
// access within a warp), then contributes to global counters via atomicAdd.
//
// Metrics computed:
//   • d_error_count       — number of ERROR logs
//   • d_warn_count        — number of WARN  logs
//   • d_response_time_sum — sum of all response times (average computed on host)
// ---------------------------------------------------------------------------
__global__ void analyzeLogsKernel(
    const int*   d_levels,
    const float* d_response_times,
    int          num_logs,
    int*         d_error_count,
    int*         d_warn_count,
    float*       d_response_time_sum
) {
    const int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= num_logs) return;

    const int   level = d_levels[idx];
    const float rt    = d_response_times[idx];

    // Accumulate total response time (float atomicAdd requires CC 6.x+).
    atomicAdd(d_response_time_sum, rt);

    if (level == kLevelError) {
        atomicAdd(d_error_count, 1);
    } else if (level == kLevelWarn) {
        atomicAdd(d_warn_count, 1);
    }
}
