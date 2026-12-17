//! O(2^n) recursion in plain `u64`.

use num_bigint::BigUint;

use crate::algorithm::Algorithm;
use crate::constants::MAX_N_NAIVE;

/// The naive double recursion, kept in `u64` like the C++ stack: with
/// `n <= 35` the value always fits, and the point is to measure the cost of
/// the recursion itself, not of big-integer arithmetic.
pub struct NaiveRecursiveAlgorithm;

impl NaiveRecursiveAlgorithm {
    pub fn new() -> Self {
        Self
    }

    fn recursive(n: u32) -> u64 {
        if n < 2 {
            n as u64
        } else {
            Self::recursive(n - 1) + Self::recursive(n - 2)
        }
    }
}

impl Default for NaiveRecursiveAlgorithm {
    fn default() -> Self {
        Self::new()
    }
}

impl Algorithm for NaiveRecursiveAlgorithm {
    fn name(&self) -> &'static str {
        "recursive"
    }

    fn label(&self) -> &'static str {
        "Naive Recursive"
    }

    fn time_complexity(&self) -> &'static str {
        "O(2^n)"
    }

    fn space_complexity(&self) -> &'static str {
        "O(n)"
    }

    fn max_n(&self) -> i32 {
        MAX_N_NAIVE
    }

    fn requires_explicit_inclusion(&self) -> bool {
        true
    }

    fn do_compute(&mut self, n: i32) -> BigUint {
        BigUint::from(Self::recursive(n as u32))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn known_values() {
        let mut algorithm = NaiveRecursiveAlgorithm;
        assert_eq!(algorithm.compute(0).unwrap().to_string(), "0");
        assert_eq!(algorithm.compute(1).unwrap().to_string(), "1");
        assert_eq!(algorithm.compute(10).unwrap().to_string(), "55");
    }

    #[test]
    fn reaches_its_own_bound() {
        let mut algorithm = NaiveRecursiveAlgorithm;
        assert_eq!(algorithm.compute(35).unwrap().to_string(), "9227465");
    }

    #[test]
    fn declared_metadata() {
        let algorithm = NaiveRecursiveAlgorithm;
        assert_eq!(algorithm.name(), "recursive");
        assert_eq!(algorithm.label(), "Naive Recursive");
        assert_eq!(algorithm.time_complexity(), "O(2^n)");
        assert_eq!(algorithm.space_complexity(), "O(n)");
        assert_eq!(algorithm.max_n(), 35);
        assert!(algorithm.requires_explicit_inclusion());
        assert!(algorithm.cache_stats().is_none());
    }
}
