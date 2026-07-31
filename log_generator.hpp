#pragma once

#include <cstddef>
#include <vector>

// Log severity levels (matches GPU-side constants).
enum class LogLevel : int {
    INFO  = 0,
    WARN  = 1,
    ERROR = 2
};

// Structure-of-Arrays (SoA) layout for coalesced GPU global memory access.
// Each array has exactly `count` elements; index i represents one log record.
struct LogSoA {
    std::vector<int>   ids;             // Unique log identifier
    std::vector<int>   levels;          // 0=INFO, 1=WARN, 2=ERROR
    std::vector<float> response_times;  // Latency in milliseconds

    [[nodiscard]] std::size_t count() const noexcept { return ids.size(); }
};

// Synthesize `num_logs` records in SoA layout on the CPU.
// Uses a deterministic seed for reproducible benchmarks.
LogSoA generateLogs(std::size_t num_logs, unsigned seed = 42);
