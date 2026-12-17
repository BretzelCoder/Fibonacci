#include <algorithm>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "fibonacci/constants.hpp"
#include "fibonacci/fast_doubling_algorithm.hpp"
#include "fibonacci/iterative_algorithm.hpp"
#include "fibonacci/memoized_algorithm.hpp"
#include "fibonacci/naive_recursive_algorithm.hpp"

namespace fibonacci {
namespace {

using Factory = std::function<std::unique_ptr<Algorithm>()>;

struct Case {
    std::string name;
    Factory make;
    bool scalable;  // reaches kMaxN, as opposed to naive recursion
};

std::string case_name(const testing::TestParamInfo<Case>& info) {
    return info.param.name;
}

const std::vector<Case>& all_cases() {
    static const std::vector<Case> cases = {
        {"Recursive", [] { return std::make_unique<NaiveRecursiveAlgorithm>(); }, false},
        {"Memoized", [] { return std::make_unique<MemoizedAlgorithm>(); }, true},
        {"Iterative", [] { return std::make_unique<IterativeAlgorithm>(); }, true},
        {"FastDoubling", [] { return std::make_unique<FastDoublingAlgorithm>(); }, true},
    };
    return cases;
}

std::vector<Case> scalable_cases() {
    std::vector<Case> cases;
    for (const Case& c : all_cases()) {
        if (c.scalable) {
            cases.push_back(c);
        }
    }
    return cases;
}

// Reference values computed independently with the Python implementation of this repository.
struct Reference {
    int n;
    const char* value;
};

constexpr Reference kSmallReferences[] = {
    {0, "0"},
    {1, "1"},
    {2, "1"},
    {10, "55"},
    {20, "6765"},
    {30, "832040"},
    {35, "9227465"},
};

constexpr Reference kLargeReferences[] = {
    {50, "12586269025"},
    {90, "2880067194370816120"},
    {93, "12200160415121876738"},                 // last value that fits in uint64
    {94, "19740274219868223167"},                 // first one that does not
    {100, "354224848179261915075"},
    {200, "280571172992510140037611932413038677189525"},
};

class EveryAlgorithmTest : public testing::TestWithParam<Case> {
protected:
    std::unique_ptr<Algorithm> algorithm = GetParam().make();
};

class ScalableAlgorithmTest : public testing::TestWithParam<Case> {
protected:
    std::unique_ptr<Algorithm> algorithm = GetParam().make();
};

INSTANTIATE_TEST_SUITE_P(Algorithms, EveryAlgorithmTest, testing::ValuesIn(all_cases()), case_name);
INSTANTIATE_TEST_SUITE_P(Algorithms, ScalableAlgorithmTest, testing::ValuesIn(scalable_cases()),
                         case_name);

TEST_P(EveryAlgorithmTest, MatchesReferenceValues) {
    for (const auto& [n, expected] : kSmallReferences) {
        EXPECT_EQ(algorithm->compute(n).str(), expected) << "n=" << n;
    }
}

TEST_P(EveryAlgorithmTest, RejectsNegativeN) {
    EXPECT_THROW((void)algorithm->compute(-1), std::out_of_range);
}

TEST_P(EveryAlgorithmTest, RejectsNAboveItsOwnBound) {
    EXPECT_THROW((void)algorithm->compute(algorithm->max_n() + 1), std::out_of_range);
}

TEST_P(EveryAlgorithmTest, AcceptsItsOwnBound) {
    EXPECT_NO_THROW((void)algorithm->compute(algorithm->max_n()));
}

TEST_P(EveryAlgorithmTest, ExposesNonEmptyMetadata) {
    EXPECT_FALSE(algorithm->name().empty());
    EXPECT_FALSE(algorithm->label().empty());
    EXPECT_FALSE(algorithm->time_complexity().empty());
    EXPECT_FALSE(algorithm->space_complexity().empty());
}

TEST_P(ScalableAlgorithmTest, MatchesReferenceValuesBeyondSixtyFourBits) {
    for (const auto& [n, expected] : kLargeReferences) {
        EXPECT_EQ(algorithm->compute(n).str(), expected) << "n=" << n;
    }
}

TEST_P(ScalableAlgorithmTest, ReachesMaxNWithTheExpectedDigits) {
    const std::string digits = algorithm->compute(kMaxN).str();

    EXPECT_EQ(algorithm->max_n(), kMaxN);
    EXPECT_EQ(digits.size(), 1045U);
    EXPECT_EQ(digits.substr(0, 20), "38789684543883256337");
    EXPECT_EQ(digits.substr(digits.size() - 20), "85178408674382863125");
}

TEST_P(ScalableAlgorithmTest, SatisfiesTheRecurrenceNearPowersOfTwo) {
    // Powers of two and their neighbours are where fast doubling switches bit patterns.
    for (const int n : {1, 2, 3, 4, 7, 8, 9, 255, 256, 257, 1023, 1024, 1025, 4094, 4095}) {
        EXPECT_EQ(algorithm->compute(n + 2), algorithm->compute(n + 1) + algorithm->compute(n))
            << "n=" << n;
    }
}

TEST(AlgorithmAgreementTest, AllFourAgreeOnEveryNUpToTheNaiveBound) {
    std::vector<std::unique_ptr<Algorithm>> algorithms;
    for (const Case& c : all_cases()) {
        algorithms.push_back(c.make());
    }

    for (int n = 0; n <= kMaxNNaive; ++n) {
        const BigInt expected = algorithms.front()->compute(n);
        for (const auto& algorithm : algorithms) {
            EXPECT_EQ(algorithm->compute(n), expected) << algorithm->name() << " n=" << n;
        }
    }
}

TEST(AlgorithmAgreementTest, ScalableAlgorithmsAgreeOnLargeN) {
    IterativeAlgorithm iterative;
    MemoizedAlgorithm memoized;
    FastDoublingAlgorithm doubling;

    for (const int n : {36, 100, 499, 500, 1000, 2500, 4999, kMaxN}) {
        const BigInt expected = iterative.compute(n);
        EXPECT_EQ(memoized.compute(n), expected) << "memoized n=" << n;
        EXPECT_EQ(doubling.compute(n), expected) << "fast doubling n=" << n;
    }
}

TEST(AlgorithmMetadataTest, OnlyNaiveRecursionRequiresExplicitInclusion) {
    EXPECT_TRUE(NaiveRecursiveAlgorithm{}.requires_explicit_inclusion());
    EXPECT_FALSE(MemoizedAlgorithm{}.requires_explicit_inclusion());
    EXPECT_FALSE(IterativeAlgorithm{}.requires_explicit_inclusion());
    EXPECT_FALSE(FastDoublingAlgorithm{}.requires_explicit_inclusion());
}

TEST(AlgorithmMetadataTest, NaiveRecursionIsBoundedByTheSharedConstant) {
    EXPECT_EQ(NaiveRecursiveAlgorithm{}.max_n(), kMaxNNaive);
}

TEST(AlgorithmMetadataTest, NamesAreUnique) {
    std::vector<std::string> names;
    for (const Case& c : all_cases()) {
        names.emplace_back(c.make()->name());
    }
    std::ranges::sort(names);
    EXPECT_EQ(std::ranges::adjacent_find(names), names.end());
}

}  // namespace
}  // namespace fibonacci
