//! The common contract every implementation is exposed behind.

use num_bigint::BigUint;

use crate::error::OutOfRange;
use crate::models::CacheStats;

/// A Fibonacci implementation.
///
/// `compute` is the template method: it validates the input **once** against
/// `max_n()` and then dispatches to `do_compute`, so implementations never
/// repeat the guard — the same contract as the C++ `Algorithm::compute`
/// non-virtual wrapper.
///
/// A default `reset_cache`/`cache_stats` pair (no-op / `None`) replaces the
/// C++ stack's separate `CacheAwareAlgorithm` interface: the service can call
/// them on every algorithm and only `MemoizedAlgorithm` overrides them.
pub trait Algorithm {
    /// Stable identifier, e.g. `"recursive"`.
    fn name(&self) -> &'static str;

    /// Human-readable label used in the report, e.g. `"Naive Recursive"`.
    fn label(&self) -> &'static str;

    /// Big-O time, e.g. `"O(2^n)"`.
    fn time_complexity(&self) -> &'static str;

    /// Big-O space, e.g. `"O(n)"`.
    fn space_complexity(&self) -> &'static str;

    /// Largest supported `n`.
    fn max_n(&self) -> i32;

    /// True for algorithms the service must be asked to include explicitly
    /// (the naive recursion is too costly to run by default).
    fn requires_explicit_inclusion(&self) -> bool {
        false
    }

    /// Validate `0 <= n <= max_n()` once, then dispatch.
    ///
    /// A negative `n` is rejected here, before the implementation is reached,
    /// because `i32` is already signed and the guard is centralized.
    fn compute(&mut self, n: i32) -> Result<BigUint, OutOfRange> {
        if n < 0 || n > self.max_n() {
            return Err(OutOfRange::new(n as i64, self.max_n() as i64));
        }
        Ok(self.do_compute(n))
    }

    /// The actual computation; `0 <= n <= max_n()` holds on entry.
    fn do_compute(&mut self, n: i32) -> BigUint;

    /// Clear the cache, if any, so the next run starts cold.
    fn reset_cache(&mut self) {}

    /// Current hit/miss accounting, if the algorithm is cache-aware.
    fn cache_stats(&self) -> Option<CacheStats> {
        None
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::algorithms::{IterativeAlgorithm, NaiveRecursiveAlgorithm};

    #[test]
    fn guard_rejects_negative_n_before_the_implementation() {
        let mut algorithm = IterativeAlgorithm::new();
        let error = algorithm.compute(-1).unwrap_err();
        assert_eq!(error.n, -1);
        assert_eq!(error.max, 5000);
    }

    #[test]
    fn guard_rejects_n_above_the_declared_bound() {
        let mut algorithm = NaiveRecursiveAlgorithm::new();
        let error = algorithm.compute(36).unwrap_err();
        assert_eq!(error.max, 35);
    }

    #[test]
    fn guard_accepts_the_whole_declared_range() {
        let mut algorithm = IterativeAlgorithm::new();
        assert!(algorithm.compute(0).is_ok());
        assert!(algorithm.compute(5000).is_ok());
    }
}
