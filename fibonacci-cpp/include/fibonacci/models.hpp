#pragma once

#include <optional>
#include <string>
#include <vector>

#include "fibonacci/big_int.hpp"
#include "fibonacci/cache_stats.hpp"

namespace fibonacci {

/// One algorithm's outcome for a given n.
struct AlgorithmResult {
    std::string name;
    std::string label;
    std::string time_complexity;
    std::string space_complexity;
    int n = 0;

    /// Empty when the algorithm was skipped.
    std::optional<BigInt> result;
    double time_seconds = 0.0;

    /// Present only for cache-aware algorithms.
    std::optional<CacheStats> cache_stats;

    bool skipped = false;
    std::string skip_reason;
};

/// What `FibonacciService::compute_all` returns.
struct ComputeResponse {
    int n = 0;
    /// In registration order, skipped entries included.
    std::vector<AlgorithmResult> results;
    /// True when every executed algorithm returned the same value.
    bool all_match = false;
    std::string best_label;
    double best_time_seconds = 0.0;
};

}  // namespace fibonacci
