//! O(n) iteration with big integers.

use num_bigint::BigUint;

use crate::algorithm::Algorithm;
use crate::constants::MAX_N;

/// Bottom-up iteration: two `BigUint` accumulators, no recursion.
pub struct IterativeAlgorithm;

impl IterativeAlgorithm {
    pub fn new() -> Self {
        Self
    }
}

impl Default for IterativeAlgorithm {
    fn default() -> Self {
        Self::new()
    }
}

impl Algorithm for IterativeAlgorithm {
    fn name(&self) -> &'static str {
        "iterative"
    }

    fn label(&self) -> &'static str {
        "Iterative"
    }

    fn time_complexity(&self) -> &'static str {
        "O(n)"
    }

    fn space_complexity(&self) -> &'static str {
        "O(1)"
    }

    fn max_n(&self) -> i32 {
        MAX_N
    }

    fn do_compute(&mut self, n: i32) -> BigUint {
        let (mut a, mut b) = (BigUint::ZERO, BigUint::ONE);
        for _ in 0..n {
            let next = &a + &b;
            a = b;
            b = next;
        }
        a
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn known_values() {
        let mut algorithm = IterativeAlgorithm;
        assert_eq!(algorithm.compute(0).unwrap().to_string(), "0");
        assert_eq!(algorithm.compute(1).unwrap().to_string(), "1");
        assert_eq!(algorithm.compute(10).unwrap().to_string(), "55");
    }

    #[test]
    fn last_u64_term_is_exact() {
        let mut algorithm = IterativeAlgorithm;
        assert_eq!(
            algorithm.compute(93).unwrap().to_string(),
            "12200160415121876738"
        );
    }

    #[test]
    fn f1000_has_209_digits() {
        let mut algorithm = IterativeAlgorithm;
        assert_eq!(algorithm.compute(1000).unwrap().to_string().len(), 209);
    }

    #[test]
    fn f5000_has_1045_digits() {
        let mut algorithm = IterativeAlgorithm;
        let digits = algorithm.compute(5000).unwrap().to_string();
        assert_eq!(digits.len(), 1045);
        assert_eq!(&digits[..20], "38789684543883256337");
        assert_eq!(&digits[digits.len() - 20..], "85178408674382863125");
    }

    #[test]
    fn declared_metadata() {
        let algorithm = IterativeAlgorithm;
        assert_eq!(algorithm.name(), "iterative");
        assert_eq!(algorithm.label(), "Iterative");
        assert_eq!(algorithm.time_complexity(), "O(n)");
        assert_eq!(algorithm.space_complexity(), "O(1)");
        assert_eq!(algorithm.max_n(), 5000);
        assert!(!algorithm.requires_explicit_inclusion());
    }
}
