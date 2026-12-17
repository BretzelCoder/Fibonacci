#pragma once

#include <cstdint>

namespace fibonacci {

/// Hit/miss counters of a cache, the C++ counterpart of functools' CacheInfo.
struct CacheStats {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;

    friend bool operator==(const CacheStats&, const CacheStats&) = default;
};

}  // namespace fibonacci
