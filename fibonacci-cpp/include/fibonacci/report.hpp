#pragma once

#include <iosfwd>
#include <string>

#include "fibonacci/models.hpp"

namespace fibonacci {

/// "~19,294x faster" / "~2x slower": how `time_cmp` compares to `time_ref`.
/// Both times must be strictly positive.
[[nodiscard]] std::string format_ratio(double time_ref, double time_cmp);

/// Prints the full comparison (per-algorithm result, time and cache statistics, integrity
/// check, pairwise comparison, fastest). A detected inconsistency is written to `err`;
/// everything else goes to `out`.
void print_report(std::ostream& out, std::ostream& err, const ComputeResponse& response);

}  // namespace fibonacci
