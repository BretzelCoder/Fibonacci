#include <algorithm>
#include <initializer_list>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "fibonacci/constants.hpp"
#include "fibonacci/fibonacci_service.hpp"
#include "fibonacci/naive_recursive_algorithm.hpp"

namespace fibonacci {
namespace {

using namespace std::chrono_literals;

/// Returns a fixed value whatever n is, so tests can build disagreeing algorithms.
class StubAlgorithm final : public Algorithm {
public:
    StubAlgorithm(std::string name, BigInt value)
        : name_(std::move(name)), value_(std::move(value)) {}

    [[nodiscard]] std::string_view name() const noexcept override { return name_; }
    [[nodiscard]] std::string_view label() const noexcept override { return name_; }
    [[nodiscard]] std::string_view time_complexity() const noexcept override { return "O(1)"; }
    [[nodiscard]] std::string_view space_complexity() const noexcept override { return "O(1)"; }
    [[nodiscard]] int max_n() const noexcept override { return kMaxN; }

private:
    [[nodiscard]] BigInt do_compute(int) override { return value_; }

    std::string name_;
    BigInt value_;
};

/// Scripted time source: the service reads the clock twice per executed algorithm (before and
/// after), and the nth pair is made to span exactly `elapsed[n]`.
class ScriptedClock {
public:
    explicit ScriptedClock(std::vector<std::chrono::nanoseconds> elapsed)
        : elapsed_(std::move(elapsed)) {}

    std::chrono::steady_clock::time_point operator()() {
        const std::size_t run = calls_ / 2;
        const bool is_start = calls_ % 2 == 0;
        ++calls_;
        if (is_start) {
            return origin_;
        }
        return origin_ + elapsed_.at(run);
    }

private:
    std::vector<std::chrono::nanoseconds> elapsed_;
    std::size_t calls_ = 0;
    std::chrono::steady_clock::time_point origin_{};
};

FibonacciService::Clock scripted(std::vector<std::chrono::nanoseconds> elapsed) {
    return [clock = std::make_shared<ScriptedClock>(std::move(elapsed))] { return (*clock)(); };
}

FibonacciService::Algorithms stubs(std::initializer_list<std::pair<const char*, int>> values) {
    FibonacciService::Algorithms algorithms;
    for (const auto& [name, value] : values) {
        algorithms.push_back(std::make_unique<StubAlgorithm>(name, BigInt{value}));
    }
    return algorithms;
}

const AlgorithmResult& entry(const ComputeResponse& response, const std::string& name) {
    const auto found = std::ranges::find(response.results, name, &AlgorithmResult::name);
    EXPECT_NE(found, response.results.end()) << "no result named " << name;
    return *found;
}

std::vector<std::string> names(const ComputeResponse& response) {
    std::vector<std::string> result;
    for (const AlgorithmResult& r : response.results) {
        result.push_back(r.name);
    }
    return result;
}

class ServiceTest : public testing::Test {
protected:
    FibonacciService service = FibonacciService::with_default_algorithms();
};

TEST_F(ServiceTest, EveryAlgorithmRunsAndTheyAllAgree) {
    const ComputeResponse response = service.compute_all(20);

    EXPECT_EQ(response.n, 20);
    ASSERT_EQ(response.results.size(), 4U);
    for (const AlgorithmResult& result : response.results) {
        EXPECT_FALSE(result.skipped) << result.name;
        ASSERT_TRUE(result.result.has_value()) << result.name;
        EXPECT_EQ(*result.result, 6765) << result.name;
        EXPECT_EQ(result.n, 20);
    }
    EXPECT_TRUE(response.all_match);
}

TEST_F(ServiceTest, ResultsKeepTheDeclaredAlgorithmOrder) {
    const ComputeResponse response = service.compute_all(20);

    EXPECT_EQ(names(response),
              (std::vector<std::string>{"recursive", "memoized", "iterative", "fast-doubling"}));
}

TEST_F(ServiceTest, ResultsCarryTheAlgorithmMetadata) {
    const ComputeResponse response = service.compute_all(20);
    const AlgorithmResult& memoized = entry(response, "memoized");

    EXPECT_EQ(memoized.label, "Memoized (hash-map cache)");
    EXPECT_EQ(memoized.time_complexity, "O(n)");
    EXPECT_EQ(memoized.space_complexity, "O(n)");
}

TEST_F(ServiceTest, NaiveRecursionIsSkippedWhenTheCallerOptsOut) {
    const ComputeResponse response = service.compute_all(20, /*include_naive=*/false);

    const AlgorithmResult& recursive = entry(response, "recursive");
    EXPECT_TRUE(recursive.skipped);
    EXPECT_EQ(recursive.skip_reason, "Excluded by user.");
    EXPECT_EQ(std::ranges::count_if(response.results, [](const auto& r) { return !r.skipped; }), 3);
    EXPECT_TRUE(response.all_match);
}

TEST_F(ServiceTest, NaiveRecursionIsSkippedAboveItsOwnBound) {
    const ComputeResponse response = service.compute_all(kMaxNNaive + 1);

    const AlgorithmResult& recursive = entry(response, "recursive");
    EXPECT_TRUE(recursive.skipped);
    EXPECT_EQ(recursive.skip_reason, "n > 35 (O(2^n) cost).");
    EXPECT_TRUE(response.all_match);
}

TEST_F(ServiceTest, NaiveRecursionStillRunsAtItsOwnBound) {
    const ComputeResponse response = service.compute_all(kMaxNNaive);

    EXPECT_FALSE(entry(response, "recursive").skipped);
    EXPECT_EQ(*entry(response, "recursive").result, 9227465);
}

TEST_F(ServiceTest, ASkippedEntryCarriesNoResultTimeOrCacheStatistics) {
    const ComputeResponse response = service.compute_all(20, false);
    const AlgorithmResult& recursive = entry(response, "recursive");

    EXPECT_FALSE(recursive.result.has_value());
    EXPECT_EQ(recursive.time_seconds, 0.0);
    EXPECT_FALSE(recursive.cache_stats.has_value());
}

TEST_F(ServiceTest, OnlyTheMemoizedEntryReportsCacheStatistics) {
    const ComputeResponse response = service.compute_all(30);

    for (const AlgorithmResult& result : response.results) {
        EXPECT_EQ(result.cache_stats.has_value(), result.name == "memoized") << result.name;
    }
    EXPECT_EQ(*entry(response, "memoized").cache_stats, (CacheStats{28, 31}));
}

TEST_F(ServiceTest, EveryRunStartsFromAColdCache) {
    const ComputeResponse first = service.compute_all(30);
    const ComputeResponse second = service.compute_all(30);

    // Without the reset before measuring, the second run would find F(30) cached.
    EXPECT_EQ(*entry(first, "memoized").cache_stats, (CacheStats{28, 31}));
    EXPECT_EQ(*entry(second, "memoized").cache_stats, (CacheStats{28, 31}));
}

TEST_F(ServiceTest, TheLargestSupportedNIsComputedByEveryScalableAlgorithm) {
    const ComputeResponse response = service.compute_all(kMaxN);

    EXPECT_TRUE(entry(response, "recursive").skipped);
    EXPECT_TRUE(response.all_match);
    EXPECT_EQ(entry(response, "iterative").result->str().size(), 1045U);
}

TEST_F(ServiceTest, ZeroIsAValidInput) {
    const ComputeResponse response = service.compute_all(0);

    EXPECT_TRUE(response.all_match);
    EXPECT_EQ(*entry(response, "iterative").result, 0);
}

TEST_F(ServiceTest, RejectsNOutsideTheSupportedRange) {
    EXPECT_THROW((void)service.compute_all(-1), std::out_of_range);
    EXPECT_THROW((void)service.compute_all(kMaxN + 1), std::out_of_range);
}

TEST_F(ServiceTest, MeasuredTimesAreNonNegativeWithTheRealClock) {
    const ComputeResponse response = service.compute_all(25);

    for (const AlgorithmResult& result : response.results) {
        EXPECT_GE(result.time_seconds, 0.0) << result.name;
    }
    EXPECT_GE(response.best_time_seconds, 0.0);
}

TEST(ServiceBestSelectionTest, PicksTheAlgorithmWithTheSmallestElapsedTime) {
    FibonacciService service{stubs({{"slow", 5}, {"fastest", 5}, {"medium", 5}}),
                             scripted({300ms, 100ms, 200ms})};

    const ComputeResponse response = service.compute_all(5);

    EXPECT_EQ(response.best_label, "fastest");
    EXPECT_DOUBLE_EQ(response.best_time_seconds, 0.1);
    EXPECT_DOUBLE_EQ(entry(response, "slow").time_seconds, 0.3);
    EXPECT_DOUBLE_EQ(entry(response, "medium").time_seconds, 0.2);
}

TEST(ServiceBestSelectionTest, ATieGoesToTheEarlierAlgorithm) {
    FibonacciService service{stubs({{"first", 5}, {"second", 5}}), scripted({50ms, 50ms})};

    EXPECT_EQ(service.compute_all(5).best_label, "first");
}

TEST(ServiceBestSelectionTest, SkippedAlgorithmsNeverWinDespiteTheirZeroTime) {
    FibonacciService::Algorithms algorithms;
    algorithms.push_back(std::make_unique<NaiveRecursiveAlgorithm>());
    algorithms.push_back(std::make_unique<StubAlgorithm>("stub", BigInt{5}));
    FibonacciService service{std::move(algorithms), scripted({10ms})};

    const ComputeResponse response = service.compute_all(5, /*include_naive=*/false);

    EXPECT_EQ(response.best_label, "stub");
    EXPECT_DOUBLE_EQ(response.best_time_seconds, 0.01);
}

TEST(ServiceAgreementTest, DisagreeingResultsAreDetected) {
    FibonacciService service{stubs({{"a", 5}, {"b", 5}, {"c", 6}})};

    EXPECT_FALSE(service.compute_all(5).all_match);
}

TEST(ServiceAgreementTest, ASingleExecutedAlgorithmTriviallyAgrees) {
    FibonacciService service{stubs({{"only", 5}})};

    EXPECT_TRUE(service.compute_all(5).all_match);
}

TEST(ServiceFailureTest, ThrowsWhenEveryAlgorithmIsSkipped) {
    FibonacciService::Algorithms algorithms;
    algorithms.push_back(std::make_unique<NaiveRecursiveAlgorithm>());
    FibonacciService service{std::move(algorithms)};

    EXPECT_THROW((void)service.compute_all(5, /*include_naive=*/false), std::logic_error);
}

TEST(ServiceConstructionTest, RejectsAnEmptyAlgorithmList) {
    EXPECT_THROW(FibonacciService{FibonacciService::Algorithms{}}, std::invalid_argument);
}

TEST(ServiceConstructionTest, RejectsANullAlgorithm) {
    FibonacciService::Algorithms algorithms;
    algorithms.push_back(nullptr);

    EXPECT_THROW(FibonacciService{std::move(algorithms)}, std::invalid_argument);
}

TEST(ServiceConstructionTest, RejectsAnEmptyClock) {
    EXPECT_THROW((FibonacciService{stubs({{"a", 1}}), FibonacciService::Clock{}}),
                 std::invalid_argument);
}

}  // namespace
}  // namespace fibonacci
