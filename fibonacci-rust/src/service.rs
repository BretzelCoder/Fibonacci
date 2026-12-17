//! Orchestration: registration order, cold caches, timing, agreement, winner.

use std::cell::Cell;
use std::thread;
use std::time::Instant;

use crate::algorithm::Algorithm;
use crate::algorithms::{
    FastDoublingAlgorithm, IterativeAlgorithm, MemoizedAlgorithm, NaiveRecursiveAlgorithm,
};
use crate::constants::{MAX_N, WORKER_STACK_BYTES};
use crate::error::OutOfRange;
use crate::models::{AlgorithmResult, ComputeResponse};

/// Time source, injectable so the winner selection can be tested with
/// scripted durations, independent of machine speed.
pub trait Clock: Send {
    fn now(&self) -> Instant;
}

/// The monotonic wall clock used in production.
pub struct RealClock;

impl Clock for RealClock {
    fn now(&self) -> Instant {
        Instant::now()
    }
}

/// Runs the algorithms in registration order and assembles the response.
pub struct FibonacciService {
    algorithms: Vec<Box<dyn Algorithm + Send>>,
    clock: Box<dyn Clock + Send>,
}

impl FibonacciService {
    /// The four algorithms in report order, with the real clock.
    pub fn with_default_algorithms() -> Self {
        Self {
            algorithms: vec![
                Box::new(NaiveRecursiveAlgorithm::new()),
                Box::new(MemoizedAlgorithm::new()),
                Box::new(IterativeAlgorithm::new()),
                Box::new(FastDoublingAlgorithm::new()),
            ],
            clock: Box::new(RealClock),
        }
    }

    /// Test seam: custom algorithms and a custom clock.
    pub fn new(algorithms: Vec<Box<dyn Algorithm + Send>>, clock: Box<dyn Clock + Send>) -> Self {
        Self { algorithms, clock }
    }

    /// Validate the global range, then run everything on a dedicated worker
    /// thread with a 16 MB stack.
    ///
    /// A cold memoized run at n=5000 descends 5000 frames; the default 1 MB
    /// Windows main-thread stack cannot hold that, and the JVM stack solves
    /// the same problem with a 32 MB thread. The main thread only waits for
    /// the worker.
    pub fn compute_all(
        &mut self,
        n: i32,
        include_naive: bool,
    ) -> Result<ComputeResponse, OutOfRange> {
        if n < 0 || n > MAX_N {
            return Err(OutOfRange::new(n as i64, MAX_N as i64));
        }
        thread::scope(|scope| {
            let worker = thread::Builder::new()
                .stack_size(WORKER_STACK_BYTES)
                .spawn_scoped(scope, || self.run_all(n, include_naive))
                .expect("worker thread with explicit stack size spawns");
            Ok(worker.join().expect("worker thread does not panic"))
        })
    }

    fn run_all(&mut self, n: i32, include_naive: bool) -> ComputeResponse {
        let mut response = ComputeResponse::new(n);
        for algorithm in self.algorithms.iter_mut() {
            let algorithm = algorithm.as_mut();
            let entry = if algorithm.requires_explicit_inclusion() && !include_naive {
                AlgorithmResult::skipped(algorithm, n, "Excluded by user.")
            } else if n > algorithm.max_n() {
                AlgorithmResult::skipped(
                    algorithm,
                    n,
                    format!("n > {} ({} cost).", algorithm.max_n(), algorithm.time_complexity()),
                )
            } else {
                Self::run_one(self.clock.as_ref(), algorithm, n)
            };
            response.results.push(entry);
        }
        response.all_match = Self::all_match(&response.results);
        if let Some((label, time)) = Self::fastest(&response.results) {
            response.best_label = label;
            response.best_time_seconds = time;
        }
        response
    }

    /// Reset the cache, then measure one cold run. The range has already been
    /// checked (globally and against `max_n`), so `compute` cannot fail here.
    fn run_one(clock: &dyn Clock, algorithm: &mut dyn Algorithm, n: i32) -> AlgorithmResult {
        algorithm.reset_cache();
        let start = clock.now();
        let result = algorithm
            .compute(n)
            .expect("bounds already checked before the measurement");
        let end = clock.now();
        let mut entry = AlgorithmResult::describe(algorithm, n);
        entry.result = Some(result);
        entry.time_seconds = end.duration_since(start).as_secs_f64();
        entry.cache_stats = algorithm.cache_stats();
        entry
    }

    fn all_match(results: &[AlgorithmResult]) -> bool {
        let executed: Vec<_> = results.iter().filter_map(|r| r.result.as_ref()).collect();
        match executed.split_first() {
            None => true,
            Some((first, rest)) => rest.iter().all(|value| value == first),
        }
    }

    /// First strictly fastest: ties go to the earlier algorithm, matching the
    /// C++ `min_element` scan.
    fn fastest(results: &[AlgorithmResult]) -> Option<(String, f64)> {
        let mut best: Option<(String, f64)> = None;
        for result in results {
            if result.skipped {
                continue;
            }
            if best.as_ref().is_none_or(|(_, t)| result.time_seconds < *t) {
                best = Some((result.label.clone(), result.time_seconds));
            }
        }
        best
    }
}

/// Scripted clock for deterministic winner tests: the i-th duration of the
/// list becomes the measured time of the i-th executed algorithm, whatever
/// the machine speed.
pub struct ScriptedClock {
    durations: Vec<std::time::Duration>,
    calls: Cell<usize>,
    elapsed: Cell<std::time::Duration>,
    base: Instant,
}

impl ScriptedClock {
    pub fn new(durations: Vec<std::time::Duration>) -> Self {
        Self {
            durations,
            calls: Cell::new(0),
            elapsed: Cell::new(std::time::Duration::ZERO),
            base: Instant::now(),
        }
    }
}

impl Clock for ScriptedClock {
    fn now(&self) -> Instant {
        // Calls alternate start/end. A start call returns the elapsed time of
        // every measurement completed so far; an end call adds the duration
        // scripted for the measurement being closed.
        let index = self.calls.get();
        self.calls.set(index + 1);
        let mut offset = self.elapsed.get();
        if index % 2 == 1 {
            let duration = self
                .durations
                .get(index / 2)
                .copied()
                .unwrap_or(std::time::Duration::ZERO);
            offset += duration;
            self.elapsed.set(offset);
        }
        self.base
            .checked_add(offset)
            .expect("scripted duration is representable")
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::algorithms::IterativeAlgorithm;
    use std::time::Duration;

    fn scripted_service(
        algorithms: Vec<Box<dyn Algorithm + Send>>,
        durations: Vec<Duration>,
    ) -> FibonacciService {
        FibonacciService::new(algorithms, Box::new(ScriptedClock::new(durations)))
    }

    #[test]
    fn every_run_starts_from_a_cold_cache() {
        let algorithms: Vec<Box<dyn Algorithm + Send>> = vec![Box::new(MemoizedAlgorithm::new())];
        let mut service = scripted_service(algorithms, Vec::new());
        for _ in 0..2 {
            let response = service.compute_all(30, true).unwrap();
            let memoized = &response.results[0];
            let stats = memoized.cache_stats.unwrap();
            assert_eq!((stats.hits, stats.misses), (28, 31));
        }
    }

    #[test]
    fn all_executed_results_agree() {
        let mut service = FibonacciService::with_default_algorithms();
        let response = service.compute_all(30, false).unwrap();
        assert!(response.all_match);
        let values: Vec<_> = response
            .results
            .iter()
            .filter_map(|entry| entry.result.as_ref().map(|r| r.to_string()))
            .collect();
        assert!(values.windows(2).all(|pair| pair[0] == pair[1]));
        assert_eq!(values.first().map(String::as_str), Some("832040"));
    }

    #[test]
    fn naive_is_skipped_when_excluded_by_the_user() {
        let mut service = FibonacciService::with_default_algorithms();
        let response = service.compute_all(10, false).unwrap();
        let naive = &response.results[0];
        assert_eq!(naive.name, "recursive");
        assert!(naive.skipped);
        assert_eq!(naive.skip_reason.as_deref(), Some("Excluded by user."));
        assert_eq!(response.results.iter().filter(|e| !e.skipped).count(), 3);
    }

    #[test]
    fn naive_is_skipped_above_its_own_bound() {
        let mut service = FibonacciService::with_default_algorithms();
        let response = service.compute_all(50, true).unwrap();
        let naive = &response.results[0];
        assert!(naive.skipped);
        assert_eq!(
            naive.skip_reason.as_deref(),
            Some("n > 35 (O(2^n) cost).")
        );
        assert_eq!(response.results.iter().filter(|e| !e.skipped).count(), 3);
    }

    #[test]
    fn out_of_range_n_is_rejected() {
        let mut service = FibonacciService::with_default_algorithms();
        let error = service.compute_all(-1, true).unwrap_err();
        assert_eq!(error.to_string(), "n must be between 0 and 5000, was -1.");
        let error = service.compute_all(5001, true).unwrap_err();
        assert_eq!(
            error.to_string(),
            "n must be between 0 and 5000, was 5001."
        );
    }

    #[test]
    fn times_are_non_negative_with_the_real_clock() {
        let mut service = FibonacciService::with_default_algorithms();
        let response = service.compute_all(10, true).unwrap();
        for entry in &response.results {
            if !entry.skipped {
                assert!(entry.time_seconds >= 0.0);
            }
        }
    }

    #[test]
    fn scripted_clock_decides_the_winner() {
        let algorithms: Vec<Box<dyn Algorithm + Send>> = vec![
            Box::new(IterativeAlgorithm),
            Box::new(FastDoublingAlgorithm),
        ];
        let mut service = scripted_service(algorithms, vec![
            Duration::from_micros(400),
            Duration::from_micros(100),
        ]);
        let response = service.compute_all(1000, true).unwrap();
        assert_eq!(response.best_label, "Fast Doubling");
        assert_eq!(response.results[0].time_seconds, 0.0004);
        assert_eq!(response.results[1].time_seconds, 0.0001);
    }

    #[test]
    fn ties_go_to_the_earlier_algorithm() {
        let algorithms: Vec<Box<dyn Algorithm + Send>> = vec![
            Box::new(IterativeAlgorithm),
            Box::new(FastDoublingAlgorithm),
        ];
        let mut service = scripted_service(algorithms, vec![
            Duration::from_micros(100),
            Duration::from_micros(100),
        ]);
        let response = service.compute_all(100, true).unwrap();
        assert_eq!(response.best_label, "Iterative");
    }

    #[test]
    fn results_come_in_registration_order() {
        let mut service = FibonacciService::with_default_algorithms();
        let response = service.compute_all(10, true).unwrap();
        let names: Vec<_> = response.results.iter().map(|e| e.name.as_str()).collect();
        assert_eq!(names, ["recursive", "memoized", "iterative", "fast-doubling"]);
    }

    #[test]
    fn full_depth_cold_recursion_does_not_overflow_the_worker_stack() {
        // Cold memoized F(5000): 5000 frames on the 16 MB worker thread,
        // which the 1 MB Windows main-thread stack could not hold.
        let mut service = FibonacciService::with_default_algorithms();
        let response = service.compute_all(5000, false).unwrap();
        assert!(response.all_match);
        let memoized = response
            .results
            .iter()
            .find(|entry| entry.name == "memoized")
            .unwrap();
        let digits = memoized.result.as_ref().unwrap().to_string().len();
        assert_eq!(digits, 1045);
        let stats = memoized.cache_stats.unwrap();
        assert_eq!((stats.hits, stats.misses), (4998, 5001));
    }
}
