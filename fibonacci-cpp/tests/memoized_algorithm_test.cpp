#include <gtest/gtest.h>

#include "fibonacci/constants.hpp"
#include "fibonacci/memoized_algorithm.hpp"

namespace fibonacci {
namespace {

// The numbers below are the point of the exercise: they match functools.lru_cache, e.g.
// F(30) on a cold cache gives Hits=28, Misses=31 in Python and in C++.

TEST(MemoizedAlgorithmTest, ColdRunOfThirtyReportsTwentyEightHitsAndThirtyOneMisses) {
    MemoizedAlgorithm algorithm;

    EXPECT_EQ(algorithm.compute(30), 832040);

    EXPECT_EQ(algorithm.cache_stats(), (CacheStats{28, 31}));
}

TEST(MemoizedAlgorithmTest, BaseCasesAreSingleMisses) {
    for (const int n : {0, 1}) {
        MemoizedAlgorithm algorithm;
        (void)algorithm.compute(n);
        EXPECT_EQ(algorithm.cache_stats(), (CacheStats{0, 1})) << "n=" << n;
    }
}

TEST(MemoizedAlgorithmTest, ColdRunComputesEachValueOnceAndReusesTheRest) {
    // n + 1 distinct keys (0..n) are each a miss exactly once; the n - 2 remaining lookups
    // of F(k-2) while unwinding are hits.
    for (int n = 2; n <= 200; ++n) {
        MemoizedAlgorithm algorithm;
        (void)algorithm.compute(n);

        const auto hits = static_cast<std::uint64_t>(n - 2);
        const auto misses = static_cast<std::uint64_t>(n + 1);
        EXPECT_EQ(algorithm.cache_stats(), (CacheStats{hits, misses})) << "n=" << n;
    }
}

TEST(MemoizedAlgorithmTest, WarmCacheServesTheSameQueryFromMemory) {
    MemoizedAlgorithm algorithm;
    (void)algorithm.compute(30);

    EXPECT_EQ(algorithm.compute(30), 832040);

    // One extra lookup, found: a single new hit and no new miss.
    EXPECT_EQ(algorithm.cache_stats(), (CacheStats{29, 31}));
}

TEST(MemoizedAlgorithmTest, WarmCacheOnlyComputesTheMissingTail) {
    MemoizedAlgorithm algorithm;
    (void)algorithm.compute(30);

    EXPECT_EQ(algorithm.compute(31), 1346269);

    // F(31) is the only new key; its two operands F(30) and F(29) are both cached.
    EXPECT_EQ(algorithm.cache_stats(), (CacheStats{30, 32}));
}

TEST(MemoizedAlgorithmTest, ResetMakesTheNextRunCold) {
    MemoizedAlgorithm algorithm;
    (void)algorithm.compute(30);

    algorithm.reset_cache();
    EXPECT_EQ(algorithm.cache_stats(), (CacheStats{0, 0}));

    (void)algorithm.compute(30);
    EXPECT_EQ(algorithm.cache_stats(), (CacheStats{28, 31}));
}

TEST(MemoizedAlgorithmTest, InstancesDoNotShareACache) {
    MemoizedAlgorithm first;
    MemoizedAlgorithm second;

    (void)first.compute(30);

    EXPECT_EQ(second.cache_stats(), (CacheStats{0, 0}));
}

TEST(MemoizedAlgorithmTest, FullDepthRecursionOnAColdCacheDoesNotOverflowTheStack) {
    MemoizedAlgorithm algorithm;

    const BigInt result = algorithm.compute(kMaxN);

    EXPECT_EQ(result.str().size(), 1045U);
    EXPECT_EQ(algorithm.cache_stats(), (CacheStats{kMaxN - 2, kMaxN + 1}));
}

}  // namespace
}  // namespace fibonacci
