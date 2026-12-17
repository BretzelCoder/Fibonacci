//! O(log n) fast doubling, iterated over the bits of `n`.

use num_bigint::BigUint;

use crate::algorithm::Algorithm;
use crate::constants::MAX_N;

/// Fast doubling without recursion — the same identities as the C++ stack
/// (itself the equivalent of `sympy.fibonacci` on the Python side), walking
/// the bits of `n` from the most significant down:
///
/// - `F(2k)   = F(k) * (2*F(k+1) - F(k))`
/// - `F(2k+1) = F(k)^2 + F(k+1)^2`
pub struct FastDoublingAlgorithm;

impl FastDoublingAlgorithm {
    pub fn new() -> Self {
        Self
    }

    fn doubling(n: u32) -> BigUint {
        let (mut a, mut b) = (BigUint::ZERO, BigUint::ONE); // (F(0), F(1))
        if n == 0 {
            return a;
        }
        for i in (0..u32::BITS - n.leading_zeros()).rev() {
            // (a, b) = (F(k), F(k+1)) for the top bits of n seen so far.
            let two_b_minus_a = (&b << 1) - &a;
            let c = &a * &two_b_minus_a; // F(2k)
            let d = &a * &a + &b * &b; // F(2k+1)
            if (n >> i) & 1 == 1 {
                b = &c + &d; // F(2k+2)
                a = d; // F(2k+1)
            } else {
                a = c; // F(2k)
                b = d; // F(2k+1)
            }
        }
        a
    }
}

impl Default for FastDoublingAlgorithm {
    fn default() -> Self {
        Self::new()
    }
}

impl Algorithm for FastDoublingAlgorithm {
    fn name(&self) -> &'static str {
        "fast-doubling"
    }

    fn label(&self) -> &'static str {
        "Fast Doubling"
    }

    fn time_complexity(&self) -> &'static str {
        "O(log n)"
    }

    fn space_complexity(&self) -> &'static str {
        "O(1)"
    }

    fn max_n(&self) -> i32 {
        MAX_N
    }

    fn do_compute(&mut self, n: i32) -> BigUint {
        Self::doubling(n as u32)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn known_values() {
        let mut algorithm = FastDoublingAlgorithm;
        assert_eq!(algorithm.compute(0).unwrap().to_string(), "0");
        assert_eq!(algorithm.compute(1).unwrap().to_string(), "1");
        assert_eq!(algorithm.compute(10).unwrap().to_string(), "55");
    }

    #[test]
    fn last_u64_term_is_exact() {
        let mut algorithm = FastDoublingAlgorithm;
        assert_eq!(
            algorithm.compute(93).unwrap().to_string(),
            "12200160415121876738"
        );
    }

    #[test]
    fn f1000_has_209_digits() {
        let mut algorithm = FastDoublingAlgorithm;
        assert_eq!(algorithm.compute(1000).unwrap().to_string().len(), 209);
    }

    #[test]
    fn f5000_has_1045_digits() {
        let mut algorithm = FastDoublingAlgorithm;
        assert_eq!(algorithm.compute(5000).unwrap().to_string().len(), 1045);
    }

    #[test]
    fn declared_metadata() {
        let algorithm = FastDoublingAlgorithm;
        assert_eq!(algorithm.name(), "fast-doubling");
        assert_eq!(algorithm.label(), "Fast Doubling");
        assert_eq!(algorithm.time_complexity(), "O(log n)");
        assert_eq!(algorithm.space_complexity(), "O(1)");
        assert_eq!(algorithm.max_n(), 5000);
        assert!(!algorithm.requires_explicit_inclusion());
    }
}
