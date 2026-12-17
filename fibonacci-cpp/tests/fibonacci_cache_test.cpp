#include <gtest/gtest.h>

#include "fibonacci/fibonacci_cache.hpp"

namespace fibonacci {
namespace {

TEST(FibonacciCacheTest, StartsEmptyWithZeroedCounters) {
    FibonacciCache cache;

    EXPECT_EQ(cache.size(), 0U);
    EXPECT_EQ(cache.stats(), (CacheStats{0, 0}));
}

TEST(FibonacciCacheTest, AbsentKeyIsAMiss) {
    FibonacciCache cache;

    EXPECT_EQ(cache.find(7), nullptr);
    EXPECT_EQ(cache.stats(), (CacheStats{0, 1}));
}

TEST(FibonacciCacheTest, PresentKeyIsAHitAndReturnsTheStoredValue) {
    FibonacciCache cache;
    cache.put(7, BigInt{13});

    const BigInt* found = cache.find(7);

    ASSERT_NE(found, nullptr);
    EXPECT_EQ(*found, 13);
    EXPECT_EQ(cache.stats(), (CacheStats{1, 0}));
}

TEST(FibonacciCacheTest, PutDoesNotTouchTheCounters) {
    FibonacciCache cache;

    cache.put(1, BigInt{1});
    cache.put(2, BigInt{1});

    EXPECT_EQ(cache.size(), 2U);
    EXPECT_EQ(cache.stats(), (CacheStats{0, 0}));
}

TEST(FibonacciCacheTest, PutOverwritesAnExistingEntry) {
    FibonacciCache cache;
    cache.put(5, BigInt{1});
    cache.put(5, BigInt{5});

    EXPECT_EQ(cache.size(), 1U);
    EXPECT_EQ(*cache.find(5), 5);
}

TEST(FibonacciCacheTest, ClearRemovesEntriesAndZeroesCounters) {
    FibonacciCache cache;
    cache.put(3, BigInt{2});
    (void)cache.find(3);
    (void)cache.find(4);

    cache.clear();

    EXPECT_EQ(cache.size(), 0U);
    EXPECT_EQ(cache.stats(), (CacheStats{0, 0}));
    EXPECT_EQ(cache.find(3), nullptr);
}

TEST(FibonacciCacheTest, ReturnedPointerSurvivesLaterInsertions) {
    FibonacciCache cache;
    cache.put(0, BigInt{0});
    cache.put(1, BigInt{1});
    const BigInt* first = cache.find(1);

    // Enough insertions to force several rehashes of the underlying table.
    for (int n = 2; n < 5'000; ++n) {
        cache.put(n, BigInt{n});
    }

    EXPECT_EQ(*first, 1);
}

}  // namespace
}  // namespace fibonacci
