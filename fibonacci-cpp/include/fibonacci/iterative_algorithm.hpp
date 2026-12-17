#pragma once

#include "fibonacci/algorithm.hpp"

namespace fibonacci {

/// Bottom-up iteration: O(n) time, O(1) space (not counting the numbers themselves).
///
/// Holds only the last two values: no recursion stack, no cache. Usually the fastest of the
/// four at moderate n.
class IterativeAlgorithm final : public Algorithm {
public:
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::string_view label() const noexcept override;
    [[nodiscard]] std::string_view time_complexity() const noexcept override;
    [[nodiscard]] std::string_view space_complexity() const noexcept override;
    [[nodiscard]] int max_n() const noexcept override;

private:
    [[nodiscard]] BigInt do_compute(int n) override;
};

}  // namespace fibonacci
