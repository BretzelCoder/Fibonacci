#pragma once

#include "fibonacci/algorithm.hpp"

namespace fibonacci {

/// Fast doubling: O(log n) multiplications.
///
/// The native counterpart of Python's sympy.fibonacci(), built on the identities
///
///     F(2k)   = F(k) * (2*F(k+1) - F(k))
///     F(2k+1) = F(k)^2 + F(k+1)^2
///
/// The Java and .NET stacks recurse on n/2. This one walks the bits of n from the most
/// significant down, so it needs no recursion at all: constant extra space.
class FastDoublingAlgorithm final : public Algorithm {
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
