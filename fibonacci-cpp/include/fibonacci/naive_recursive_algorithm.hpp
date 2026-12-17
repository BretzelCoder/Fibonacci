#pragma once

#include "fibonacci/algorithm.hpp"

namespace fibonacci {

/// Naive recursion: O(2^n) time, O(n) stack.
///
/// Kept for its educational value: it recomputes the same sub-problems over and over, which
/// is exactly what MemoizedAlgorithm exists to avoid. Bounded at kMaxNNaive because the cost
/// past that is prohibitive, and opt-in because it is by far the slowest.
class NaiveRecursiveAlgorithm final : public Algorithm {
public:
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::string_view label() const noexcept override;
    [[nodiscard]] std::string_view time_complexity() const noexcept override;
    [[nodiscard]] std::string_view space_complexity() const noexcept override;
    [[nodiscard]] int max_n() const noexcept override;
    [[nodiscard]] bool requires_explicit_inclusion() const noexcept override;

private:
    [[nodiscard]] BigInt do_compute(int n) override;
};

}  // namespace fibonacci
