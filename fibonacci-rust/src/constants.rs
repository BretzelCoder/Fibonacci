//! Shared bounds and configuration.
//!
//! `MAX_N` and `MAX_N_NAIVE` match every other stack. `WORKER_STACK_BYTES`
//! sizes the dedicated thread the service runs the algorithms on: a cold
//! memoized run at n=5000 recurses 5000 frames deep, which the 1 MB default
//! Windows main thread cannot absorb. 16 MB, the same value the C++ stack
//! asks the linker for through `/STACK`.

/// Largest n the scalable algorithms accept.
pub const MAX_N: i32 = 5000;

/// Largest n the naive recursion accepts.
pub const MAX_N_NAIVE: i32 = 35;

/// n used when the CLI prompt receives an empty line.
pub const DEFAULT_N: i64 = 30;

/// Stack size requested for the service's worker thread.
pub const WORKER_STACK_BYTES: usize = 16 * 1024 * 1024;

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn bounds_match_every_other_stack() {
        assert_eq!(MAX_N, 5000);
        assert_eq!(MAX_N_NAIVE, 35);
        assert_eq!(DEFAULT_N, 30);
    }

    #[test]
    fn worker_stack_is_16_mib() {
        assert_eq!(WORKER_STACK_BYTES, 16 * 1024 * 1024);
    }
}
