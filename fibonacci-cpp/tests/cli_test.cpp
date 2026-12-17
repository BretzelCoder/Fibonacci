#include <climits>
#include <optional>
#include <sstream>
#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "fibonacci/cli.hpp"
#include "fibonacci/constants.hpp"

namespace fibonacci::cli {
namespace {

using ::testing::HasSubstr;
using ::testing::Not;

TEST(ParseIntegerTest, ParsesPlainAndSignedIntegers) {
    EXPECT_EQ(parse_integer("30"), 30);
    EXPECT_EQ(parse_integer("0"), 0);
    EXPECT_EQ(parse_integer("+7"), 7);
    EXPECT_EQ(parse_integer("-3"), -3);
}

TEST(ParseIntegerTest, IgnoresSurroundingWhitespace) {
    EXPECT_EQ(parse_integer("  42 \r\n"), 42);
    EXPECT_EQ(parse_integer("\t5"), 5);
}

TEST(ParseIntegerTest, RejectsAnythingThatIsNotAnInteger) {
    for (const char* text : {"", "   ", "abc", "12abc", "1.5", "1e3", "--5", "+-5", "-", "+", "4 2"}) {
        EXPECT_EQ(parse_integer(text), std::nullopt) << '"' << text << '"';
    }
}

TEST(ParseIntegerTest, SaturatesInsteadOfFailingOnHugeValues) {
    EXPECT_EQ(parse_integer("99999999999999999999"), LLONG_MAX);
    EXPECT_EQ(parse_integer("-99999999999999999999"), LLONG_MIN);
}

class CliTest : public testing::Test {
protected:
    int run_cli(const std::string& stdin_text, std::optional<std::string_view> argument = std::nullopt) {
        std::istringstream in{stdin_text};
        return run(in, out, err, argument, service);
    }

    FibonacciService service = FibonacciService::with_default_algorithms();
    std::ostringstream out;
    std::ostringstream err;
};

TEST_F(CliTest, PromptsForNAndPrintsTheReport) {
    EXPECT_EQ(run_cli("12\n"), 0);

    EXPECT_THAT(out.str(), HasSubstr("Enter n (default: 30): "));
    EXPECT_THAT(out.str(), HasSubstr("# Evaluation for n = 12"));
    EXPECT_THAT(out.str(), HasSubstr("Result : 144"));
    EXPECT_THAT(out.str(), HasSubstr("--- Summary ---"));
    EXPECT_TRUE(err.str().empty());
}

TEST_F(CliTest, AnEmptyAnswerSelectsTheDefault) {
    EXPECT_EQ(run_cli("\n"), 0);

    EXPECT_THAT(out.str(), HasSubstr("# Evaluation for n = 30"));
    EXPECT_THAT(out.str(), HasSubstr("Cache  : Hits=28, Misses=31"));
}

TEST_F(CliTest, EndOfInputSelectsTheDefaultToo) {
    EXPECT_EQ(run_cli(""), 0);

    EXPECT_THAT(out.str(), HasSubstr("# Evaluation for n = 30"));
}

TEST_F(CliTest, AnArgumentSkipsThePrompt) {
    EXPECT_EQ(run_cli("ignored\n", "10"), 0);

    EXPECT_THAT(out.str(), Not(HasSubstr("Enter n")));
    EXPECT_THAT(out.str(), HasSubstr("# Evaluation for n = 10"));
    EXPECT_THAT(out.str(), HasSubstr("Result : 55"));
}

TEST_F(CliTest, ValuesAboveTheNaiveBoundSkipTheRecursiveAlgorithm) {
    EXPECT_EQ(run_cli("", "40"), 0);

    EXPECT_THAT(out.str(), HasSubstr("Warning: skipped (n > 35 (O(2^n) cost).)"));
    EXPECT_THAT(out.str(), HasSubstr("OK  All 3 implementations return the same result."));
}

TEST_F(CliTest, TheLargestSupportedNWorks) {
    EXPECT_EQ(run_cli("", std::to_string(kMaxN)), 0);

    EXPECT_THAT(out.str(), HasSubstr("# Evaluation for n = 5000"));
    EXPECT_THAT(out.str(), HasSubstr("38789684543883256337"));
}

TEST_F(CliTest, RejectsANonInteger) {
    EXPECT_EQ(run_cli("abc\n"), 1);

    EXPECT_EQ(err.str(), "Error: please enter a valid integer.\n");
    EXPECT_THAT(out.str(), Not(HasSubstr("Evaluation")));
}

TEST_F(CliTest, RejectsANegativeN) {
    EXPECT_EQ(run_cli("-5\n"), 1);

    EXPECT_EQ(err.str(), "Error: n must be >= 0.\n");
}

TEST_F(CliTest, RejectsNAboveTheMaximum) {
    EXPECT_EQ(run_cli("5001\n"), 1);

    EXPECT_EQ(err.str(), "Error: n=5001 exceeds MAX_N=5000. Please choose a smaller value.\n");
}

TEST_F(CliTest, RejectsAHugeNWithoutOverflowing) {
    EXPECT_EQ(run_cli("", "99999999999999999999"), 1);

    EXPECT_THAT(err.str(), HasSubstr("exceeds MAX_N=5000"));
}

TEST_F(CliTest, AcceptsTheBoundaryValues) {
    EXPECT_EQ(run_cli("", "0"), 0);
    EXPECT_THAT(out.str(), HasSubstr("# Evaluation for n = 0"));
}

}  // namespace
}  // namespace fibonacci::cli
