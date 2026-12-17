#include "fibonacci/cli.hpp"

#include <charconv>
#include <climits>
#include <istream>
#include <ostream>
#include <string>
#include <system_error>

#include "fibonacci/constants.hpp"
#include "fibonacci/report.hpp"

namespace fibonacci::cli {

namespace {

constexpr std::string_view kWhitespace = " \t\r\n\v\f";

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(kWhitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(kWhitespace);
    return text.substr(first, last - first + 1);
}

}  // namespace

std::optional<long long> parse_integer(std::string_view text) {
    text = trim(text);
    const bool negative = !text.empty() && text.front() == '-';
    if (!text.empty() && (text.front() == '+' || text.front() == '-')) {
        text.remove_prefix(1);
    }
    // from_chars would accept a second sign after the first one was stripped: reject it.
    if (text.empty() || text.front() == '-' || text.front() == '+') {
        return std::nullopt;
    }

    long long value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (end != text.data() + text.size()) {
        return std::nullopt;
    }
    if (error == std::errc::result_out_of_range) {
        return negative ? LLONG_MIN : LLONG_MAX;
    }
    if (error != std::errc{}) {
        return std::nullopt;
    }
    return negative ? -value : value;
}

int run(std::istream& in, std::ostream& out, std::ostream& err,
        std::optional<std::string_view> n_argument, FibonacciService& service) {
    std::string input;
    if (n_argument) {
        input = *n_argument;
    } else {
        out << "Enter n (default: " << kDefaultN << "): " << std::flush;
        std::getline(in, input);
    }

    long long n = kDefaultN;
    if (!trim(input).empty()) {
        const auto parsed = parse_integer(input);
        if (!parsed) {
            err << "Error: please enter a valid integer.\n";
            return 1;
        }
        n = *parsed;
    }

    if (n < 0) {
        err << "Error: n must be >= 0.\n";
        return 1;
    }
    if (n > kMaxN) {
        err << "Error: n=" << n << " exceeds MAX_N=" << kMaxN << ". Please choose a smaller value.\n";
        return 1;
    }

    print_report(out, err, service.compute_all(static_cast<int>(n), /*include_naive=*/true));
    return 0;
}

}  // namespace fibonacci::cli
