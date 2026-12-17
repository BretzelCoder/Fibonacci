#include <sstream>
#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "fibonacci/report.hpp"

namespace fibonacci {
namespace {

using ::testing::HasSubstr;
using ::testing::Not;

AlgorithmResult executed(std::string label, int value, double seconds) {
    AlgorithmResult entry;
    entry.name = label;
    entry.label = std::move(label);
    entry.n = 30;
    entry.result = BigInt{value};
    entry.time_seconds = seconds;
    return entry;
}

ComputeResponse sample_response() {
    ComputeResponse response;
    response.n = 30;
    response.results.push_back(executed("Slow", 832040, 1.0));
    response.results.push_back(executed("Quick", 832040, 0.001));
    response.results.back().cache_stats = CacheStats{28, 31};
    response.all_match = true;
    response.best_label = "Quick";
    response.best_time_seconds = 0.001;
    return response;
}

struct Output {
    std::string out;
    std::string err;
};

Output render(const ComputeResponse& response) {
    std::ostringstream out;
    std::ostringstream err;
    print_report(out, err, response);
    return {out.str(), err.str()};
}

TEST(FormatRatioTest, ReportsHowManyTimesFasterWithThousandsSeparators) {
    EXPECT_EQ(format_ratio(1.0, 0.001), "~1,000x faster");
    EXPECT_EQ(format_ratio(1234.567, 0.001), "~1,234,567x faster");
    EXPECT_EQ(format_ratio(1.0, 0.5), "~2x faster");
}

TEST(FormatRatioTest, ReportsHowManyTimesSlowerWhenTheComparedIsSlower) {
    EXPECT_EQ(format_ratio(0.001, 1.0), "~1,000x slower");
    EXPECT_EQ(format_ratio(1.0, 7.0), "~7x slower");
}

TEST(FormatRatioTest, EqualTimesCountAsFaster) {
    EXPECT_EQ(format_ratio(2.0, 2.0), "~1x faster");
}

TEST(FormatRatioTest, DoesNotAddASeparatorToThreeDigitNumbers) {
    EXPECT_EQ(format_ratio(1.0, 0.002), "~500x faster");
    EXPECT_EQ(format_ratio(1.0, 0.01), "~100x faster");
}

TEST(PrintReportTest, ShowsTheHeaderResultTimeAndCacheStatistics) {
    const Output output = render(sample_response());

    EXPECT_THAT(output.out, HasSubstr("# Evaluation for n = 30"));
    EXPECT_THAT(output.out, HasSubstr("--- Slow ---"));
    EXPECT_THAT(output.out, HasSubstr("Result : 832040"));
    EXPECT_THAT(output.out, HasSubstr("Time   : 1.000000000 seconds"));
    EXPECT_THAT(output.out, HasSubstr("Cache  : Hits=28, Misses=31"));
}

TEST(PrintReportTest, OnlyAlgorithmsWithAStatisticsEntryShowTheCacheLine) {
    ComputeResponse response = sample_response();
    response.results.back().cache_stats.reset();

    EXPECT_THAT(render(response).out, Not(HasSubstr("Cache  :")));
}

TEST(PrintReportTest, ConfirmsIntegrityWhenAllResultsMatch) {
    const Output output = render(sample_response());

    EXPECT_THAT(output.out, HasSubstr("OK  All 2 implementations return the same result."));
    EXPECT_TRUE(output.err.empty());
}

TEST(PrintReportTest, WritesInconsistenciesToTheErrorStream) {
    ComputeResponse response = sample_response();
    response.all_match = false;

    const Output output = render(response);

    EXPECT_THAT(output.err, HasSubstr("ERROR  Inconsistency detected between results!"));
    EXPECT_THAT(output.out, Not(HasSubstr("OK  All")));
}

TEST(PrintReportTest, ComparesEachLaterAlgorithmWithEachEarlierOne) {
    const Output output = render(sample_response());

    EXPECT_THAT(output.out, HasSubstr("Quick vs Slow : 0.100000% of the time (~1,000x faster)"));
}

TEST(PrintReportTest, ThreeExecutedAlgorithmsGiveThreePairwiseComparisons) {
    ComputeResponse response = sample_response();
    response.results.push_back(executed("Third", 832040, 0.5));

    const std::string out = render(response).out;

    EXPECT_THAT(out, HasSubstr("Quick vs Slow"));
    EXPECT_THAT(out, HasSubstr("Third vs Slow"));
    EXPECT_THAT(out, HasSubstr("Third vs Quick"));
    EXPECT_THAT(out, HasSubstr("(~500x slower)"));
}

TEST(PrintReportTest, SkippedAlgorithmsShowTheirReasonAndAreLeftOutOfTheComparison) {
    ComputeResponse response = sample_response();
    AlgorithmResult skipped;
    skipped.name = skipped.label = "Skipped";
    skipped.skipped = true;
    skipped.skip_reason = "Excluded by user.";
    response.results.insert(response.results.begin(), skipped);

    const std::string out = render(response).out;

    EXPECT_THAT(out, HasSubstr("--- Skipped ---\nWarning: skipped (Excluded by user.)"));
    EXPECT_THAT(out, HasSubstr("OK  All 2 implementations"));
    EXPECT_THAT(out, Not(HasSubstr("vs Skipped")));
    EXPECT_THAT(out, Not(HasSubstr("Skipped vs")));
}

TEST(PrintReportTest, NoComparisonIsPrintedWhenATimeIsNotPositive) {
    ComputeResponse response = sample_response();
    response.results.front().time_seconds = 0.0;

    EXPECT_THAT(render(response).out, Not(HasSubstr(" vs ")));
}

TEST(PrintReportTest, SummaryNamesTheFastestAlgorithm) {
    const Output output = render(sample_response());

    EXPECT_THAT(output.out, HasSubstr("Fastest for n=30: Quick (0.001000000 s)"));
}

}  // namespace
}  // namespace fibonacci
