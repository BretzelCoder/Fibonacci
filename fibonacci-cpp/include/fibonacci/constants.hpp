#pragma once

namespace fibonacci {

// Bounds shared with the Python, .NET and Java stacks. Keep the four in sync: the point of
// the repository is that the same n produces comparable results across implementations.

/// Exponential cost becomes unacceptable above this value for naive recursion.
inline constexpr int kMaxNNaive = 35;

/// Upper bound for every algorithm; keeps response times and recursion depth reasonable.
inline constexpr int kMaxN = 5'000;

}  // namespace fibonacci
