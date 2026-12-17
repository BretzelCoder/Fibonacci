#pragma once

#include <cstddef>
#include <unordered_map>

#include "fibonacci/big_int.hpp"
#include "fibonacci/cache_stats.hpp"

namespace fibonacci {

/// Memoization table F(n) -> value with hit/miss accounting.
///
/// Every `find` is one lookup: a present key counts as a hit, an absent key as a miss. That
/// is the same accounting as functools.lru_cache, so a cold computation of F(30) reports
/// Hits=28, Misses=31 in both languages.
///
/// Not thread-safe: the owner is expected to serialize access.
class FibonacciCache {
public:
    /// Returns the cached value, or nullptr on a miss. The pointer stays valid until the
    /// entry is removed by `clear`; inserting other keys never invalidates it.
    [[nodiscard]] const BigInt* find(int n);

    /// Stores a value. Does not touch the counters.
    void put(int n, BigInt value);

    /// Removes every entry and zeroes the counters.
    void clear();

    [[nodiscard]] CacheStats stats() const noexcept { return {hits_, misses_}; }
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }

private:
    std::unordered_map<int, BigInt> entries_;
    std::uint64_t hits_ = 0;
    std::uint64_t misses_ = 0;
};

}  // namespace fibonacci
