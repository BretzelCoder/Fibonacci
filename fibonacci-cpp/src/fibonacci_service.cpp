#include "fibonacci/fibonacci_service.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>

#include "fibonacci/constants.hpp"
#include "fibonacci/fast_doubling_algorithm.hpp"
#include "fibonacci/iterative_algorithm.hpp"
#include "fibonacci/memoized_algorithm.hpp"
#include "fibonacci/naive_recursive_algorithm.hpp"

namespace fibonacci {

namespace {

AlgorithmResult describe(const Algorithm& algorithm, int n) {
    AlgorithmResult entry;
    entry.name = algorithm.name();
    entry.label = algorithm.label();
    entry.time_complexity = algorithm.time_complexity();
    entry.space_complexity = algorithm.space_complexity();
    entry.n = n;
    return entry;
}

AlgorithmResult skipped(const Algorithm& algorithm, int n, std::string reason) {
    AlgorithmResult entry = describe(algorithm, n);
    entry.skipped = true;
    entry.skip_reason = std::move(reason);
    return entry;
}

}  // namespace

FibonacciService::FibonacciService(Algorithms algorithms, Clock clock)
    : algorithms_(std::move(algorithms)), clock_(std::move(clock)) {
    if (algorithms_.empty()) {
        throw std::invalid_argument("At least one Fibonacci algorithm is required.");
    }
    if (std::ranges::any_of(algorithms_, [](const auto& algorithm) { return algorithm == nullptr; })) {
        throw std::invalid_argument("Fibonacci algorithms must not be null.");
    }
    if (!clock_) {
        throw std::invalid_argument("The clock must be callable.");
    }
}

FibonacciService FibonacciService::with_default_algorithms() {
    Algorithms algorithms;
    algorithms.push_back(std::make_unique<NaiveRecursiveAlgorithm>());
    algorithms.push_back(std::make_unique<MemoizedAlgorithm>());
    algorithms.push_back(std::make_unique<IterativeAlgorithm>());
    algorithms.push_back(std::make_unique<FastDoublingAlgorithm>());
    return FibonacciService{std::move(algorithms)};
}

ComputeResponse FibonacciService::compute_all(int n, bool include_naive) {
    if (n < 0 || n > kMaxN) {
        throw std::out_of_range(std::format("n must be between 0 and {}, was {}.", kMaxN, n));
    }

    ComputeResponse response;
    response.n = n;
    response.results.reserve(algorithms_.size());
    for (const auto& algorithm : algorithms_) {
        response.results.push_back(run(*algorithm, n, include_naive));
    }

    const auto executed = [](const AlgorithmResult& entry) { return !entry.skipped; };
    const auto first_executed = std::ranges::find_if(response.results, executed);
    if (first_executed == response.results.end()) {
        throw std::logic_error(std::format("Every algorithm was skipped for n={}.", n));
    }

    response.all_match = std::ranges::all_of(response.results, [&](const AlgorithmResult& entry) {
        return entry.skipped || entry.result == first_executed->result;
    });

    // min_element keeps the first of equal elements, so ties go to the earlier algorithm.
    const auto best = std::ranges::min_element(
        response.results, [&](const AlgorithmResult& lhs, const AlgorithmResult& rhs) {
            if (lhs.skipped || rhs.skipped) {
                return !lhs.skipped && rhs.skipped;
            }
            return lhs.time_seconds < rhs.time_seconds;
        });
    response.best_label = best->label;
    response.best_time_seconds = best->time_seconds;
    return response;
}

AlgorithmResult FibonacciService::run(Algorithm& algorithm, int n, bool include_naive) const {
    if (algorithm.requires_explicit_inclusion() && !include_naive) {
        return skipped(algorithm, n, "Excluded by user.");
    }
    if (n > algorithm.max_n()) {
        return skipped(algorithm, n,
                       std::format("n > {} ({} cost).", algorithm.max_n(), algorithm.time_complexity()));
    }

    // Reset before measuring so hit/miss counts describe this run alone, and so the timed
    // run is always a cold one.
    auto* const cache_aware = dynamic_cast<CacheAwareAlgorithm*>(&algorithm);
    if (cache_aware != nullptr) {
        cache_aware->reset_cache();
    }

    const auto started_at = clock_();
    BigInt value = algorithm.compute(n);
    const auto finished_at = clock_();

    AlgorithmResult entry = describe(algorithm, n);
    entry.result = std::move(value);
    entry.time_seconds = std::chrono::duration<double>(finished_at - started_at).count();
    if (cache_aware != nullptr) {
        entry.cache_stats = cache_aware->cache_stats();
    }
    return entry;
}

}  // namespace fibonacci
