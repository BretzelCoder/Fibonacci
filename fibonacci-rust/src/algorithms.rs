//! The four implementations behind the `Algorithm` trait.

pub mod fast_doubling;
pub mod iterative;
pub mod memoized;
pub mod naive_recursive;

pub use fast_doubling::FastDoublingAlgorithm;
pub use iterative::IterativeAlgorithm;
pub use memoized::MemoizedAlgorithm;
pub use naive_recursive::NaiveRecursiveAlgorithm;
