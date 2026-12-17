#pragma once

#include "fibonacci/algorithm.hpp"
#include "fibonacci/fibonacci_cache.hpp"

namespace fibonacci {

/// Memoized recursion backed by an explicit cache: O(n) time, O(n) space.
///
/// Each distinct n is computed once; every later reference to it is a cache hit. The cache
/// is held across calls, so a second `compute` on a warm cache is served from memory; call
/// `reset_cache` to measure a cold run.
///
/// Depth: on a cold cache the recursion goes n frames deep (5000 at most). A frame is small,
/// but a Debug build on Windows does not fit that in the default 1 MB stack, hence the larger
/// main-thread stack requested through the `fibonacci_deep_stack` CMake target.
///
/// Not thread-safe (the cache is a plain hash map).
class MemoizedAlgorithm final : public CacheAwareAlgorithm {
public:
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::string_view label() const noexcept override;
    [[nodiscard]] std::string_view time_complexity() const noexcept override;
    [[nodiscard]] std::string_view space_complexity() const noexcept override;
    [[nodiscard]] int max_n() const noexcept override;

    void reset_cache() override;
    [[nodiscard]] CacheStats cache_stats() const override;

private:
    [[nodiscard]] BigInt do_compute(int n) override;
    [[nodiscard]] BigInt memoized(int n);

    FibonacciCache cache_;
};

}  // namespace fibonacci
