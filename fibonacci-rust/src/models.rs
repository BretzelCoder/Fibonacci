//! Data carried between the service and the report.

use num_bigint::BigUint;

use crate::algorithm::Algorithm;

/// One cache's hit/miss accounting — the same numbers `functools.lru_cache`,
/// `IMemoryCache`, Caffeine and the C++ `FibonacciCache` report.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CacheStats {
    pub hits: u64,
    pub misses: u64,
}

/// One algorithm's outcome for a given n.
#[derive(Debug, Clone)]
pub struct AlgorithmResult {
    pub name: String,
    pub label: String,
    pub time_complexity: String,
    pub space_complexity: String,
    pub n: i32,
    /// Empty when the algorithm was skipped.
    pub result: Option<BigUint>,
    pub time_seconds: f64,
    /// Present only for cache-aware algorithms.
    pub cache_stats: Option<CacheStats>,
    pub skipped: bool,
    pub skip_reason: Option<String>,
}

impl AlgorithmResult {
    /// Metadata only: no result, no timing, no cache statistics.
    pub fn describe(algorithm: &dyn Algorithm, n: i32) -> Self {
        Self {
            name: algorithm.name().to_owned(),
            label: algorithm.label().to_owned(),
            time_complexity: algorithm.time_complexity().to_owned(),
            space_complexity: algorithm.space_complexity().to_owned(),
            n,
            result: None,
            time_seconds: 0.0,
            cache_stats: None,
            skipped: false,
            skip_reason: None,
        }
    }

    /// A skipped entry: metadata plus the reason, nothing else.
    pub fn skipped(algorithm: &dyn Algorithm, n: i32, reason: impl Into<String>) -> Self {
        let mut entry = Self::describe(algorithm, n);
        entry.skipped = true;
        entry.skip_reason = Some(reason.into());
        entry
    }
}

/// What `FibonacciService::compute_all` returns.
#[derive(Debug, Clone)]
pub struct ComputeResponse {
    pub n: i32,
    /// In registration order, skipped entries included.
    pub results: Vec<AlgorithmResult>,
    /// True when every executed algorithm returned the same value.
    pub all_match: bool,
    pub best_label: String,
    pub best_time_seconds: f64,
}

impl ComputeResponse {
    pub fn new(n: i32) -> Self {
        Self {
            n,
            results: Vec::new(),
            all_match: false,
            best_label: String::new(),
            best_time_seconds: 0.0,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::algorithms::IterativeAlgorithm;

    #[test]
    fn describe_copies_metadata_only() {
        let algorithm = IterativeAlgorithm::new();
        let entry = AlgorithmResult::describe(&algorithm, 30);
        assert_eq!(entry.name, "iterative");
        assert_eq!(entry.label, "Iterative");
        assert_eq!(entry.time_complexity, "O(n)");
        assert_eq!(entry.space_complexity, "O(1)");
        assert_eq!(entry.n, 30);
        assert!(entry.result.is_none());
        assert_eq!(entry.time_seconds, 0.0);
        assert!(entry.cache_stats.is_none());
        assert!(!entry.skipped);
        assert!(entry.skip_reason.is_none());
    }

    #[test]
    fn skipped_carries_the_reason() {
        let algorithm = IterativeAlgorithm::new();
        let entry = AlgorithmResult::skipped(&algorithm, 50, "Excluded by user.");
        assert!(entry.skipped);
        assert_eq!(entry.skip_reason.as_deref(), Some("Excluded by user."));
        assert!(entry.result.is_none());
    }
}
