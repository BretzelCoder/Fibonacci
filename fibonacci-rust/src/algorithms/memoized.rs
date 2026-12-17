//! Memoized recursion owning its cache.

use num_bigint::BigUint;

use crate::algorithm::Algorithm;
use crate::cache::FibonacciCache;
use crate::constants::MAX_N;
use crate::models::CacheStats;

/// Recursion with a hand-rolled cache, mirroring the C++ hash-map cache.
///
/// The cache is **owned** and the recursion walks through `&mut self`: no
/// interior mutability (`RefCell`, `Mutex`), no reference counting (`Rc`,
/// `Arc`), no `unsafe` — the borrow checker alone is enough.
pub struct MemoizedAlgorithm {
    cache: FibonacciCache,
}

impl MemoizedAlgorithm {
    pub fn new() -> Self {
        Self {
            cache: FibonacciCache::new(),
        }
    }

    fn memoized(&mut self, n: i32) -> BigUint {
        if let Some(cached) = self.cache.find(n) {
            return cached;
        }
        let mut result = BigUint::from(n as u64);
        if n > 1 {
            // Single-expression recursion: Rust evaluates `+` operands
            // left-to-right, so `n-1` is always computed before `n-2` and the
            // shape of the recursion is deterministic. The C++ stack had to
            // spell the two calls out in separate statements because C++ does
            // not sequence the operands of `+`.
            result = self.memoized(n - 1) + self.memoized(n - 2);
        }
        self.cache.put(n, result.clone());
        result
    }
}

impl Default for MemoizedAlgorithm {
    fn default() -> Self {
        Self::new()
    }
}

impl Algorithm for MemoizedAlgorithm {
    fn name(&self) -> &'static str {
        "memoized"
    }

    fn label(&self) -> &'static str {
        "Memoized (hash-map cache)"
    }

    fn time_complexity(&self) -> &'static str {
        "O(n)"
    }

    fn space_complexity(&self) -> &'static str {
        "O(n)"
    }

    fn max_n(&self) -> i32 {
        MAX_N
    }

    fn do_compute(&mut self, n: i32) -> BigUint {
        self.memoized(n)
    }

    fn reset_cache(&mut self) {
        self.cache.clear();
    }

    fn cache_stats(&self) -> Option<CacheStats> {
        Some(self.cache.stats())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn known_values() {
        let mut algorithm = MemoizedAlgorithm::new();
        assert_eq!(algorithm.compute(0).unwrap().to_string(), "0");
        assert_eq!(algorithm.compute(1).unwrap().to_string(), "1");
        assert_eq!(algorithm.compute(10).unwrap().to_string(), "55");
    }

    #[test]
    fn cold_cache_counts_match_the_other_stacks() {
        let mut algorithm = MemoizedAlgorithm::new();
        assert_eq!(algorithm.compute(30).unwrap().to_string(), "832040");
        let stats = algorithm.cache_stats().unwrap();
        assert_eq!(stats.hits, 28);
        assert_eq!(stats.misses, 31);
    }

    #[test]
    fn warm_cache_only_computes_the_missing_tail() {
        let mut algorithm = MemoizedAlgorithm::new();
        assert_eq!(algorithm.compute(10).unwrap().to_string(), "55");
        assert_eq!(algorithm.compute(12).unwrap().to_string(), "144");
        let stats = algorithm.cache_stats().unwrap();
        // Only F(11) and F(12) were computed on top of the warm F(0..=10).
        assert_eq!(stats.misses, 13);
    }

    #[test]
    fn reset_makes_the_next_run_cold() {
        let mut algorithm = MemoizedAlgorithm::new();
        assert_eq!(algorithm.compute(30).unwrap().to_string(), "832040");
        algorithm.reset_cache();
        assert_eq!(algorithm.compute(30).unwrap().to_string(), "832040");
        let stats = algorithm.cache_stats().unwrap();
        assert_eq!((stats.hits, stats.misses), (28, 31));
    }

    #[test]
    fn instances_do_not_share_a_cache() {
        let mut first = MemoizedAlgorithm::new();
        let mut second = MemoizedAlgorithm::new();
        assert_eq!(first.compute(10).unwrap().to_string(), "55");
        assert_eq!(second.compute(10).unwrap().to_string(), "55");
        let stats = second.cache_stats().unwrap();
        assert_eq!(stats.misses, 11);
    }

    #[test]
    fn last_u64_term_is_exact() {
        let mut algorithm = MemoizedAlgorithm::new();
        assert_eq!(
            algorithm.compute(93).unwrap().to_string(),
            "12200160415121876738"
        );
    }

    #[test]
    fn declared_metadata() {
        let algorithm = MemoizedAlgorithm::new();
        assert_eq!(algorithm.name(), "memoized");
        assert_eq!(algorithm.label(), "Memoized (hash-map cache)");
        assert_eq!(algorithm.time_complexity(), "O(n)");
        assert_eq!(algorithm.space_complexity(), "O(n)");
        assert_eq!(algorithm.max_n(), 5000);
        assert!(!algorithm.requires_explicit_inclusion());
        assert!(algorithm.cache_stats().is_some());
    }
}
