//! Hand-rolled memoization table with the `functools.lru_cache` accounting.

use std::collections::HashMap;

use num_bigint::BigUint;

use crate::models::CacheStats;

/// A `HashMap`-backed cache whose every `find` counts one hit or one miss —
/// the same accounting as `functools.lru_cache` in the Python stack,
/// `IMemoryCache` in the .NET stack, Caffeine in the Java stack and the C++
/// `FibonacciCache`. A cold computation of F(30) therefore reports
/// `Hits=28, Misses=31` on every stack.
#[derive(Debug, Default)]
pub struct FibonacciCache {
    table: HashMap<i32, BigUint>,
    hits: u64,
    misses: u64,
}

impl FibonacciCache {
    pub fn new() -> Self {
        Self::default()
    }

    /// Look `n` up, counting exactly one hit or one miss.
    pub fn find(&mut self, n: i32) -> Option<BigUint> {
        match self.table.get(&n) {
            Some(value) => {
                self.hits += 1;
                Some(value.clone())
            }
            None => {
                self.misses += 1;
                None
            }
        }
    }

    pub fn put(&mut self, n: i32, value: BigUint) {
        self.table.insert(n, value);
    }

    /// Drop every entry and zero the counters: the next run is cold again.
    pub fn clear(&mut self) {
        self.table.clear();
        self.hits = 0;
        self.misses = 0;
    }

    pub fn stats(&self) -> CacheStats {
        CacheStats {
            hits: self.hits,
            misses: self.misses,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn starts_empty_with_zeroed_counters() {
        let cache = FibonacciCache::new();
        let stats = cache.stats();
        assert_eq!(stats.hits, 0);
        assert_eq!(stats.misses, 0);
    }

    #[test]
    fn first_find_is_a_miss_then_a_hit() {
        let mut cache = FibonacciCache::new();
        assert!(cache.find(10).is_none());
        assert_eq!(cache.stats().misses, 1);
        cache.put(10, 55u64.into());
        assert_eq!(cache.find(10), Some(55u64.into()));
        assert_eq!(cache.stats().hits, 1);
        assert_eq!(cache.stats().misses, 1);
    }

    #[test]
    fn clear_drops_entries_and_counters() {
        let mut cache = FibonacciCache::new();
        cache.find(5);
        cache.put(5, 5u64.into());
        cache.find(5);
        cache.clear();
        assert!(cache.find(5).is_none());
        let stats = cache.stats();
        assert_eq!((stats.hits, stats.misses), (0, 1));
    }
}
