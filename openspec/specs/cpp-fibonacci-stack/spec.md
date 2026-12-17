# cpp-fibonacci-stack Specification

## Purpose
A native C++20 implementation of the Fibonacci caching-strategy comparator,
living in `fibonacci-cpp/`. It exposes the same four algorithms as the
Python, .NET and Java stacks through a streaming CLI: naive recursion,
memoized recursion over a hand-rolled hash-map cache, iterative, and
iterative fast doubling over arbitrary-precision integers. The cache hit/miss
accounting is written by hand — C++ ships no memoization facility — so a cold
F(30) reports the same Hits=28, Misses=31 as every other stack.

## Requirements

### Requirement: Four Fibonacci algorithms are exposed behind a common contract
The C++ stack SHALL provide four implementations of `Algorithm` — naive
recursive, memoized, iterative and fast doubling — each declaring a name, a
label, a time complexity, a space complexity, an upper bound on `n`, and
whether it requires explicit inclusion. The base class `compute()` SHALL
enforce `0 <= n <= max_n()` before dispatching to the implementation.

#### Scenario: Known values
- **WHEN** any of the four algorithms is called with n=0, n=1 and n=10
- **THEN** it returns 0, 1 and 55 respectively

#### Scenario: Cross-implementation agreement
- **WHEN** all four algorithms are called with the same n (0 <= n <= 35)
- **THEN** all four return the same value

#### Scenario: Negative n is rejected by the base-class guard
- **WHEN** any of the four algorithms is called with n=-1
- **THEN** a `std::out_of_range` is thrown without the implementation being
  reached

#### Scenario: Declared metadata
- **WHEN** the algorithm metadata is read
- **THEN** the naive recursive algorithm declares name `recursive`, complexity
  `O(2^n)` / `O(n)`, a maximum n of 35, and requires explicit inclusion
- **AND** the memoized algorithm declares name `memoized`, complexity `O(n)` /
  `O(n)`, a maximum n of 5000, and no explicit-inclusion requirement
- **AND** the iterative and fast-doubling algorithms declare names
  `iterative` and `fast-doubling`, complexities `O(n)` / `O(1)` and
  `O(log n)` / `O(1)`, and a maximum n of 5000

### Requirement: Values beyond 64-bit are computed exactly
The stack SHALL compute F(n) for n up to 5000 with arbitrary precision, since
F(93) is the last term that fits in a `uint64_t` and F(5000) has 1045 digits.

#### Scenario: The last uint64-representable term
- **WHEN** a scalable algorithm is called with n=93
- **THEN** it returns 12200160415121876738, the largest Fibonacci number
  fitting in an unsigned 64-bit integer

#### Scenario: Beyond 64-bit without overflow
- **WHEN** the iterative and fast-doubling algorithms are called with n=1000
- **THEN** both return the same 209-digit value, computed with
  `boost::multiprecision::cpp_int`

#### Scenario: Digit count at the upper bound
- **WHEN** a scalable algorithm is called with n=5000
- **THEN** the result has 1045 digits

### Requirement: The memoized recursion is deterministic
The memoized algorithm SHALL evaluate `n-1` before `n-2` in two explicit
statements, because the operands of `+` are unsequenced in C++ and a
single-expression recursion would leave the evaluation order — and therefore
the recursion shape and the hit/miss counts — to the compiler.

#### Scenario: Cold-cache counts match the other stacks
- **WHEN** the memoized algorithm computes F(30) from an empty cache
- **THEN** the reported statistics are 28 hits and 31 misses, the same
  accounting as `functools.lru_cache` in the Python stack, `IMemoryCache` in
  the .NET stack and Caffeine in the Java stack

#### Scenario: Warm cache only computes the missing tail
- **WHEN** F(30) is computed on an instance that already holds F(0..20)
- **THEN** only the sub-problems not yet cached are computed, and no value is
  computed twice

#### Scenario: Reset makes the next run cold
- **WHEN** `reset_cache` is called between two computations
- **THEN** the second run recomputes from scratch and reports the cold-cache
  counts again

#### Scenario: Instances do not share a cache
- **WHEN** two `MemoizedAlgorithm` instances are created
- **THEN** computing on one never produces a hit on the other

### Requirement: The service orchestrates the comparison with per-measurement cold caches
The `FibonacciService` SHALL run the algorithms in registration order,
resetting the cache of cache-aware algorithms before each measurement,
measuring each executed algorithm, verifying that all executed algorithms
agree, and selecting the fastest with ties going to the earlier algorithm.

#### Scenario: Every run starts from a cold cache
- **WHEN** the service computes the same n twice
- **THEN** the second result still reports the cold-cache statistics, because
  the cache was reset before the measurement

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
- **THEN** a `std::out_of_range` is thrown

#### Scenario: Times are non-negative with the real clock
- **WHEN** the service measures with `std::chrono::steady_clock`
- **THEN** every executed algorithm reports a non-negative duration and the
  reported winner is consistent with the measured times

### Requirement: The CLI renders the full comparison report
The stack SHALL provide a `fibonacci_cli` executable that prompts for n
(default 30) when run without arguments, accepts n as its first argument
otherwise, and prints a report with one row per algorithm — result, elapsed
time at nanosecond resolution, cache statistics for the memoized algorithm,
and the skip reason when skipped — followed by an integrity check, pairwise
performance comparisons and the fastest algorithm.

#### Scenario: Interactive prompt with a default
- **WHEN** the CLI is run with no argument and the user presses enter
- **THEN** n defaults to 30 and the report is printed

#### Scenario: Non-interactive run
- **WHEN** the CLI is run with `fibonacci_cli 5000`
- **THEN** no prompt is displayed and the report for n=5000 is printed,
  with the result abbreviated to its leading and trailing digits together
  with its digit count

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
- **THEN** the run fails with a readable error mentioning the supported range

### Requirement: Deep recursion fits the thread stack on every platform
The build SHALL propagate a configurable large stack size (16 MB by default)
to every executable linking the core library, via `/STACK` on MSVC and
`--stack` on MinGW, so that a cold memoized run at n=5000 — 5000 frames deep —
does not overflow the default 1 MB Windows stack.

#### Scenario: Full-depth recursion on a cold cache does not overflow
- **WHEN** the memoized algorithm computes F(5000) from an empty cache in a
  Debug build on Windows
- **THEN** the recursion completes without a stack overflow

#### Scenario: The stack size is tunable
- **WHEN** the project is configured with
  `-DFIBONACCI_STACK_BYTES=<bytes>`
- **THEN** the executables request that stack size instead of the default

### Requirement: The stack builds, tests and runs independently
The C++ stack SHALL live in `fibonacci-cpp/` and SHALL be buildable and
testable without the other stacks, requiring only CMake >= 3.28 and a C++20
compiler with `std::format` (MSVC, GCC 13+, or Clang 17+). Compiling with
warnings SHALL break the build unless explicitly opted out, and console
scripts SHALL make build, test and run available from any terminal.

#### Scenario: Build from a clean clone
- **WHEN** `cmake -S . -B build && cmake --build build --config Release` is
  run in `fibonacci-cpp/`
- **THEN** the project compiles and the whole test suite passes with
  `ctest --test-dir build -C Release`

#### Scenario: Dependencies are pinned and fetched automatically
- **WHEN** the project is configured for the first time in an empty build
  directory
- **THEN** Boost.Multiprecision and GoogleTest are downloaded via
  FetchContent with versions and SHA-256 fingerprints fixed in the
  `CMakeLists.txt`, and no dependency is vendored in the repository

#### Scenario: Warnings break the build
- **WHEN** the project is compiled with default options
- **THEN** warnings are treated as errors (`-Werror` / `/WX`)
- **AND** configuring with `-DFIBONACCI_WARNINGS_AS_ERRORS=OFF` disables
  that behavior

#### Scenario: Console scripts work without a prepared environment
- **WHEN** `build.cmd`, `test.cmd` or `run.cmd` is run from a terminal where
  the MSVC environment is not loaded
- **THEN** the script loads `vcvars64.bat` when needed, runs its tool, and
  forwards its extra arguments (e.g. `--clean-first`, `-R ServiceTest`)

#### Scenario: Build output is not versioned
- **WHEN** the project has been built
- **THEN** `build/` is ignored by Git

#### Scenario: Release is required for meaningful timings
- **WHEN** timings from a Debug build are compared with the Release report
- **THEN** they are not comparable, because unoptimized code dominates the
  measurement — the documentation states that comparisons require Release
