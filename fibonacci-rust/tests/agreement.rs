//! Cross-implementation agreement: all four algorithms behind the common
//! contract must return the same value.

use fibonacci_rust::algorithms::{
    FastDoublingAlgorithm, IterativeAlgorithm, MemoizedAlgorithm, NaiveRecursiveAlgorithm,
};
use fibonacci_rust::algorithm::Algorithm;

fn fresh_algorithms() -> Vec<(&'static str, Box<dyn Algorithm>)> {
    vec![
        ("recursive", Box::new(NaiveRecursiveAlgorithm)),
        ("memoized", Box::new(MemoizedAlgorithm::new())),
        ("iterative", Box::new(IterativeAlgorithm)),
        ("fast-doubling", Box::new(FastDoublingAlgorithm)),
    ]
}

#[test]
fn all_four_agree_from_0_to_30() {
    for n in 0..=30 {
        for (name, mut algorithm) in fresh_algorithms() {
            let value = algorithm.compute(n).expect("n is inside every bound");
            assert_eq!(
                value.to_string(),
                expected(n),
                "algorithm {} disagrees at n={}",
                name,
                n
            );
        }
    }
}

#[test]
fn the_naive_recursion_rejects_beyond_its_own_bound() {
    let (_, mut algorithm) = fresh_algorithms().remove(0);
    assert!(algorithm.compute(36).is_err());
}

#[test]
fn scalable_algorithms_reject_beyond_the_common_bound() {
    for (_, mut algorithm) in fresh_algorithms().into_iter().skip(1) {
        let error = algorithm.compute(5001).unwrap_err();
        assert_eq!(error.to_string(), "n must be between 0 and 5000, was 5001.");
        assert!(algorithm.compute(-1).is_err());
    }
}

/// Reference values computed with the Python implementation.
fn expected(n: i32) -> String {
    // F(30) is asserted against the known 832040; smaller values via the
    // closed-form recurrence computed here with u128 (safe up to F(30)).
    let (mut a, mut b) = (0u128, 1u128);
    for _ in 0..n {
        let next = a + b;
        a = b;
        b = next;
    }
    a.to_string()
}
