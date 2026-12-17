#pragma once

#include <string_view>

#include "fibonacci/big_int.hpp"
#include "fibonacci/cache_stats.hpp"

namespace fibonacci {

/// A way of computing the nth Fibonacci number.
///
/// `compute` is a non-virtual entry point (template method): it enforces the contract every
/// algorithm shares, 0 <= n <= max_n(), then delegates to `do_compute`. Implementations can
/// therefore assume a valid n and never repeat the guard.
class Algorithm {
public:
    Algorithm() = default;
    Algorithm(const Algorithm&) = delete;
    Algorithm& operator=(const Algorithm&) = delete;
    virtual ~Algorithm() = default;

    /// Stable machine-readable identifier, e.g. "memoized".
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
    /// Human-readable name used in reports.
    [[nodiscard]] virtual std::string_view label() const noexcept = 0;
    [[nodiscard]] virtual std::string_view time_complexity() const noexcept = 0;
    [[nodiscard]] virtual std::string_view space_complexity() const noexcept = 0;

    /// Largest n this algorithm accepts.
    [[nodiscard]] virtual int max_n() const noexcept = 0;

    /// True when the algorithm only runs if the caller opts in (naive recursion).
    [[nodiscard]] virtual bool requires_explicit_inclusion() const noexcept { return false; }

    /// Returns F(n).
    /// @throws std::out_of_range if n < 0 or n > max_n().
    [[nodiscard]] BigInt compute(int n);

protected:
    /// Called with a validated n.
    [[nodiscard]] virtual BigInt do_compute(int n) = 0;
};

/// An algorithm that memoizes intermediate results and can report how its cache behaved.
class CacheAwareAlgorithm : public Algorithm {
public:
    /// Drops every cached value and zeroes the counters, so that the next measurement
    /// starts cold and its statistics describe that run alone.
    virtual void reset_cache() = 0;

    [[nodiscard]] virtual CacheStats cache_stats() const = 0;
};

}  // namespace fibonacci
