#include "log_generator.hpp"

#include <random>

LogSoA generateLogs(std::size_t num_logs, unsigned seed) {
    LogSoA logs;
    logs.ids.reserve(num_logs);
    logs.levels.reserve(num_logs);
    logs.response_times.reserve(num_logs);

    // Weighted distribution: ~70% INFO, ~20% WARN, ~10% ERROR (typical production ratio).
    std::mt19937                          rng(seed);
    std::discrete_distribution<int>       level_dist({70, 20, 10});
    std::uniform_real_distribution<float> time_dist(0.5f, 500.0f);

    for (std::size_t i = 0; i < num_logs; ++i) {
        logs.ids.push_back(static_cast<int>(i));
        logs.levels.push_back(level_dist(rng));
        logs.response_times.push_back(time_dist(rng));
    }

    return logs;
}
