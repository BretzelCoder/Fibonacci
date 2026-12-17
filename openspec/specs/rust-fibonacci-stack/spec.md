# rust-fibonacci-stack Specification

## Purpose
A native Rust implementation of the Fibonacci caching-strategy comparator,
living in `fibonacci-rust/`. It mirrors the C++20 stack: the same four
algorithms behind a common `Algorithm` trait, a hand-rolled `HashMap` cache
whose hit/miss accounting matches `functools.lru_cache` on every other stack
(cold F(30) = Hits=28, Misses=31), an orchestration service measuring each
algorithm on a dedicated 16 MB worker thread, and a `std`-only streaming CLI.
The memoized recursion owns its cache and walks through `&mut self`, so the
borrow checker replaces the interior-mutability machinery other runtimes
need — and Rust's left-to-right `+` evaluation makes the recursion order
deterministic in a single expression.

## Requirements

### Requirement: Four Fibonacci algorithms are exposed behind a common contract
The Rust stack SHALL provide four implementations of an `Algorithm` trait —
naive recursive, memoized, iterative and fast doubling — each declaring a
name, a label, a time complexity, a space complexity, an upper bound on `n`,
and whether it requires explicit inclusion. The trait's `compute` SHALL
validate `0 <= n <= max_n` once before dispatching to the implementation,
returning a readable error for out-of-range input.

#### Scenario: Known values
- **WHEN** any of the four algorithms is called with n=0, n=1 and n=10
- **THEN** it returns 0, 1 and 55 respectively

#### Scenario: Cross-implementation agreement
- **WHEN** all four algorithms are called with the same n (0 <= n <= 35)
- **THEN** all four return the same value

#### Scenario: Negative n is rejected by the trait guard
- **WHEN** any of the four algorithms is called with n=-1
- **THEN** `compute` returns an out-of-range error without the
  implementation being reached

#### Scenario: Declared metadata
- **WHEN** the algorithm metadata is read
- **THEN** the naive recursive algorithm declares name `recursive`,
  complexity `O(2^n)` / `O(n)`, a maximum n of 35, and requires explicit
  inclusion
- **AND** the memoized algorithm declares name `memoized`, complexity
  `O(n)` / `O(n)`, a maximum n of 5000, and no explicit-inclusion
  requirement
- **AND** the iterative and fast-doubling algorithms declare names
  `iterative` and `fast-doubling`, complexities `O(n)` / `O(1)` and
  `O(log n)` / `O(1)`, and a maximum n of 5000

### Requirement: Values beyond 64-bit are computed exactly
The stack SHALL compute F(n) for n up to 5000 with arbitrary precision,
since F(93) is the last term that fits in a `u64` and F(5000) has 1045
digits.

#### Scenario: The last u64-representable term
- **WHEN** a scalable algorithm is called with n=93
- **THEN** it returns 12200160415121876738, the largest Fibonacci number
  fitting in an unsigned 64-bit integer

#### Scenario: Beyond 64-bit without overflow
- **WHEN** the iterative and fast-doubling algorithms are called with n=1000
- **THEN** both return the same 209-digit value, computed with
  arbitrary-precision integers

#### Scenario: Digit count at the upper bound
- **WHEN** a scalable algorithm is called with n=5000
- **THEN** the result has 1045 digits

#### Scenario: The naive recursion stays in 64-bit
- **WHEN** the naive recursive algorithm computes any supported n
- **THEN** it computes in `u64` only, like the C++ stack, because it
  measures the cost of the recursion itself rather than of big-integer
  arithmetic

### Requirement: The memoized recursion is deterministic and borrow-checker-clean
The memoized algorithm SHALL own its `HashMap` cache and walk the recursion
through `&mut self`, with no interior mutability (`RefCell`, `Mutex`), no
reference counting (`Rc`, `Arc`) and no `unsafe`. The recursion SHALL
evaluate `n-1` before `n-2`; in Rust this is guaranteed by the left-to-right
operand evaluation of `+`, so a single-expression recursion is
specification-deterministic — unlike C++, where the same shape required two
explicit statements.

#### Scenario: Cold-cache counts match the other stacks
- **WHEN** the memoized algorithm computes F(30) from an empty cache
- **THEN** the reported statistics are 28 hits and 31 misses, the same
  accounting as `functools.lru_cache` in the Python stack, `IMemoryCache`
  in the .NET stack, Caffeine in the Java stack and the hand-rolled cache
  in the C++ stack

#### Scenario: Warm cache only computes the missing tail
- **WHEN** F(30) is computed on an instance that already holds F(0..20)
- **THEN** only the sub-problems not yet cached are computed, and no value
  is computed twice

#### Scenario: Reset makes the next run cold
- **WHEN** the cache is reset between two computations
- **THEN** the second run recomputes from scratch and reports the cold-cache
  counts again

#### Scenario: Instances do not share a cache
- **WHEN** two memoized algorithm instances are created
- **THEN** computing on one never produces a hit on the other

#### Scenario: No interior mutability, no unsafe
- **WHEN** the memoized algorithm's source is reviewed
- **THEN** it contains no `RefCell`, `Mutex`, `Rc`, `Arc` or `unsafe` block

### Requirement: The service orchestrates the comparison with per-measurement cold caches
The `FibonacciService` SHALL run the algorithms in registration order,
resetting the cache of cache-aware algorithms before each measurement,
measuring each executed algorithm, verifying that all executed algorithms
agree, and selecting the fastest with ties going to the earlier algorithm.

#### Scenario: Every run starts from a cold cache
- **WHEN** the service computes the same n twice
- **THEN** the second result still reports the cold-cache statistics,
  because the cache was reset before the measurement

#### Scenario: All results agree
- **WHEN** the service computes any supported n
- **THEN** `all_match` is true and every executed algorithm returns the same
  value

#### Scenario: The naive recursion is skipped on demand
- **WHEN** the service is called with `include_naive = false`
- **THEN** the naive recursive entry is marked skipped with reason
  "Excluded by user." and the other three algorithms execute

#### Scenario: The naive recursion is skipped above its own bound
- **WHEN** the service computes n=50 with the naive recursion included
- **THEN** the naive recursive entry is marked skipped with a reason stating
  its bound, and the other three algorithms execute

#### Scenario: Out-of-range n is rejected
- **WHEN** the service is called with n=-1 or n=5001
- **THEN** it returns an out-of-range error naming the supported range

#### Scenario: Times are non-negative with the real clock
- **WHEN** the service measures with a monotonic clock
- **THEN** every executed algorithm reports a non-negative duration and the
  reported winner is consistent with the measured times

#### Scenario: A scripted clock makes the winner selection testable
- **WHEN** the service is constructed with a scripted time source
- **THEN** the reported winner follows the scripted durations, independent
  of machine speed

### Requirement: The CLI renders the full comparison report
The stack SHALL provide a CLI that prompts for n (default 30) when run
without arguments, accepts n as its first argument otherwise, and prints a
report with one row per algorithm — result, elapsed time at nanosecond
resolution, cache statistics for the memoized algorithm, and the skip reason
when skipped — followed by an integrity check, pairwise performance
comparisons and the fastest algorithm.

#### Scenario: Interactive prompt with a default
- **WHEN** the CLI is run with no argument and the user presses enter
- **THEN** n defaults to 30 and the report is printed

#### Scenario: Non-interactive run
- **WHEN** the CLI is run with n=5000 as its argument
- **THEN** no prompt is displayed and the report for n=5000 is printed, with
  the result abbreviated to its leading and trailing digits together with
  its digit count

#### Scenario: Integrity check is displayed
- **WHEN** the CLI runs a comparison where all executed algorithms agree
- **THEN** the report contains an integrity check stating that all executed
  implementations returned the same result

#### Scenario: Skipped algorithms show their reason
- **WHEN** the CLI runs a comparison at n=50
- **THEN** the naive recursive row displays its skip reason instead of a
  result

#### Scenario: Invalid input is rejected
- **WHEN** the CLI is given n=-1 or n=5001
- **THEN** the run fails with a readable error mentioning the supported
  range

### Requirement: Deep recursion fits the thread stack on every platform
The service SHALL run the algorithms on a dedicated thread whose stack size
is 16 MB by default and configurable in code, so that a cold memoized run at
n=5000 — 5000 frames deep — does not overflow the default 1 MB Windows main
thread. The main thread SHALL only wait for the worker.

#### Scenario: Full-depth recursion on a cold cache does not overflow
- **WHEN** the memoized algorithm computes F(5000) from an empty cache in a
  debug build on Windows
- **THEN** the recursion completes without a stack overflow

#### Scenario: The stack size is configurable
- **WHEN** the stack-size constant is raised (for example to 32 MB, the Java
  stack's value)
- **THEN** the worker thread requests that stack size instead of the default

### Requirement: The stack builds, tests and runs independently
The Rust stack SHALL live in `fibonacci-rust/` and SHALL be buildable and
testable without the other stacks, requiring only a Rust stable toolchain.
Dependency versions SHALL be pinned by a committed `Cargo.lock`, compiling
with warnings SHALL fail the build, and build output SHALL NOT be versioned.

#### Scenario: Build and test from a clean clone
- **WHEN** `cargo build --release` and `cargo test --release` are run in
  `fibonacci-rust/`
- **THEN** the project compiles and the whole test suite passes

#### Scenario: Dependency versions are pinned
- **WHEN** the repository is cloned and the project is built on another
  machine
- **THEN** the dependencies resolve to the exact versions recorded in the
  committed `Cargo.lock`, the Rust counterpart of the C++ stack's pinned
  FetchContent hashes

#### Scenario: Warnings break the build
- **WHEN** the project is compiled with default options
- **THEN** warnings are denied (`-D warnings`)

#### Scenario: Build output is not versioned
- **WHEN** the project has been built
- **THEN** `target/` is ignored by Git
