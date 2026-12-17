#include "fibonacci/memoized_algorithm.hpp"

#include <utility>

#include "fibonacci/constants.hpp"

namespace fibonacci {

std::string_view MemoizedAlgorithm::name() const noexcept { return "memoized"; }
std::string_view MemoizedAlgorithm::label() const noexcept { return "Memoized (hash-map cache)"; }
std::string_view MemoizedAlgorithm::time_complexity() const noexcept { return "O(n)"; }
std::string_view MemoizedAlgorithm::space_complexity() const noexcept { return "O(n)"; }
int MemoizedAlgorithm::max_n() const noexcept { return kMaxN; }

void MemoizedAlgorithm::reset_cache() { cache_.clear(); }

CacheStats MemoizedAlgorithm::cache_stats() const { return cache_.stats(); }

BigInt MemoizedAlgorithm::do_compute(int n) { return memoized(n); }

BigInt MemoizedAlgorithm::memoized(int n) {
    if (const BigInt* cached = cache_.find(n)) {
        return *cached;
    }

    BigInt result{n};
    if (n > 1) {
        // Two statements on purpose: the operands of `+` are unsequenced in C++, and the
        // order decides which sub-problem is computed (and counted) first. Going n-1 first
        // makes the hit/miss counts deterministic and identical to the Python version.
        BigInt previous = memoized(n - 1);
        BigInt beforePrevious = memoized(n - 2);
        result = std::move(previous) + beforePrevious;
    }

    cache_.put(n, result);
    return result;
}

}  // namespace fibonacci
