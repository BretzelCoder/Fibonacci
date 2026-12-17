//! The one error type of the crate: input outside the declared bounds.

use std::fmt;

/// An input n outside `0..=max_n`. Raised by the `Algorithm::compute` guard,
/// never by the implementations themselves.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct OutOfRange {
    /// The rejected value.
    pub n: i64,
    /// Smallest accepted value, always 0.
    pub min: i64,
    /// Largest accepted value for the algorithm or service involved.
    pub max: i64,
}

impl OutOfRange {
    pub fn new(n: i64, max: i64) -> Self {
        Self { n, min: 0, max }
    }
}

impl fmt::Display for OutOfRange {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(
            f,
            "n must be between {} and {}, was {}.",
            self.min, self.max, self.n
        )
    }
}

impl std::error::Error for OutOfRange {}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn displays_the_range_and_the_offending_value() {
        let error = OutOfRange::new(5001, MAX_N_LIMIT);
        assert_eq!(
            error.to_string(),
            "n must be between 0 and 5000, was 5001."
        );
    }

    #[test]
    fn displays_negative_offenders_too() {
        let error = OutOfRange::new(-1, 35);
        assert_eq!(error.to_string(), "n must be between 0 and 35, was -1.");
    }

    const MAX_N_LIMIT: i64 = 5000;
}
