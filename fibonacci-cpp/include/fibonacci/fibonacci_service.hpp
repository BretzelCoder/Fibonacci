#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <vector>

#include "fibonacci/algorithm.hpp"
#include "fibonacci/models.hpp"

namespace fibonacci {

/// Orchestrates the comparison: runs each algorithm, times it, checks that they agree and
/// reports the fastest.
class FibonacciService {
public:
    using Algorithms = std::vector<std::unique_ptr<Algorithm>>;
    using Clock = std::function<std::chrono::steady_clock::time_point()>;

    /// @param algorithms run in the given order; that order is the order of `results`.
    /// @param clock      time source, injectable so tests can script elapsed times.
    /// @throws std::invalid_argument if `algorithms` is empty or holds a null pointer.
    explicit FibonacciService(Algorithms algorithms,
                              Clock clock = &std::chrono::steady_clock::now);

    /// The four standard algorithms, in report order: naive recursive, memoized, iterative,
    /// fast doubling.
    [[nodiscard]] static FibonacciService with_default_algorithms();

    /// Runs every algorithm for n.
    /// @param include_naive when false, algorithms that require explicit inclusion are skipped.
    /// @throws std::out_of_range if n is outside [0, kMaxN].
    /// @throws std::logic_error  if every algorithm ended up skipped.
    [[nodiscard]] ComputeResponse compute_all(int n, bool include_naive = true);

private:
    [[nodiscard]] AlgorithmResult run(Algorithm& algorithm, int n, bool include_naive) const;

    Algorithms algorithms_;
    Clock clock_;
};

}  // namespace fibonacci
