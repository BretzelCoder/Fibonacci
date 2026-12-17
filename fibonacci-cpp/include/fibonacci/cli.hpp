#pragma once

#include <iosfwd>
#include <optional>
#include <string_view>

#include "fibonacci/fibonacci_service.hpp"

namespace fibonacci::cli {

/// Default n when the user just presses Enter.
inline constexpr int kDefaultN = 30;

/// Parses a decimal integer, tolerating surrounding whitespace and a leading '+' or '-'.
/// Returns nullopt for anything else. A value too large for `long long` saturates to
/// LLONG_MAX / LLONG_MIN, so the caller can still report "too big" or "negative".
[[nodiscard]] std::optional<long long> parse_integer(std::string_view text);

/// Runs one CLI session: reads n (from `n_argument`, else by prompting on `in`), runs the
/// comparison and prints the report.
/// @return the process exit code: 0 on success, 1 on invalid input.
int run(std::istream& in, std::ostream& out, std::ostream& err,
        std::optional<std::string_view> n_argument, FibonacciService& service);

}  // namespace fibonacci::cli
