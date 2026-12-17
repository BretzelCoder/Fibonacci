## 1. Toolchain and project skeleton

- [x] 1.1 Verify CMake >= 3.28 and a C++20 compiler with `std::format`
      (MSVC 19.52 / Build Tools 18 on the validation machine)
- [x] 1.2 Create `fibonacci-cpp/` with the root `CMakeLists.txt`
      (`fibonacci_core` library + `fibonacci_cli` executable, C++20,
      warnings-as-errors)
- [x] 1.3 Add FetchContent pinning for Boost.Multiprecision and GoogleTest
      (versions + SHA-256 in the `CMakeLists.txt`)
- [x] 1.4 Add `fibonacci-cpp/.gitignore` for `build/` and IDE files

## 2. Constants and domain model

- [x] 2.1 Add `constants.hpp` with `kMaxN = 5000` and `kMaxNNaive = 35`
- [x] 2.2 Add `big_int.hpp` aliasing `BigInt` to
      `boost::multiprecision::cpp_int`
- [x] 2.3 Add `cache_stats.hpp` with the `CacheStats` aggregate (`hits`,
      `misses`)
- [x] 2.4 Add `models.hpp` with `AlgorithmResult` (optional result, optional
      cache stats, skip flag + reason) and `ComputeResponse`

## 3. Algorithms

- [x] 3.1 Add `algorithm.hpp`: `Algorithm` base class with a non-virtual
      `compute()` enforcing `0 <= n <= max_n()` and a protected pure-virtual
      `do_compute()`
- [x] 3.2 Add `CacheAwareAlgorithm` sub-interface (`reset_cache`,
      `cache_stats`)
- [x] 3.3 Implement `NaiveRecursiveAlgorithm` (bound 35, explicit inclusion,
      computed in `uint64_t`)
- [x] 3.4 Implement `MemoizedAlgorithm` (bound 5000, `n-1` then `n-2` in two
      explicit statements)
- [x] 3.5 Implement `IterativeAlgorithm` (bound 5000, O(1) space)
- [x] 3.6 Implement `FastDoublingAlgorithm` (bound 5000, iterative bit walk)

## 4. Cache

- [x] 4.1 Add `FibonacciCache`: `unordered_map` counting one hit or miss per
      `find`, `find` returning a `const BigInt*` valid until `clear`
- [x] 4.2 Verify cold-cache counts for F(30) are Hits=28, Misses=31 — the
      same accounting as `functools.lru_cache`, `IMemoryCache` and Caffeine
- [x] 4.3 Verify warm-cache, reset and per-instance isolation behaviors

## 5. Service and report

- [x] 5.1 Implement `FibonacciService`: registration-order execution,
      per-measurement cache reset, skip rules, agreement check, fastest
      selection with ties to the earlier algorithm
- [x] 5.2 Add `report.cpp`: per-algorithm rows, nanosecond times, integrity
      check, pairwise comparisons, winner — all through `std::ostream`
- [x] 5.3 Add `cli.cpp`: interactive prompt (default 30), non-interactive
      first-argument mode, result abbreviation at n=5000, readable
      out-of-range error

## 6. Stack depth

- [x] 6.1 Add the `fibonacci_deep_stack` CMake target propagating 16 MB
      (`/STACK` MSVC, `--stack` MinGW) to executables linking
      `fibonacci_core`
- [x] 6.2 Make the size tunable with `-DFIBONACCI_STACK_BYTES`
- [x] 6.3 Verify a cold F(5000) memoized run completes in a Debug build on
      Windows

## 7. Tests

- [x] 7.1 Add the GoogleTest suite: reference values, four-algorithm
      agreement, bounds, cache counts, service behavior (including a scripted
      clock for deterministic timing tests), report formatting, CLI parsing
- [x] 7.2 Fix the dangling-reference tests found during MSVC validation
      (`ResultsCarryTheAlgorithmMetadata`,
      `ASkippedEntryCarriesNoResultTimeOrCacheStatistics`): bind the response
      to a named local instead of a destroyed temporary
- [x] 7.3 Reach 99/99 tests passing in Debug and Release with `-Werror` /
      `/WX` active

## 8. Validation and documentation

- [x] 8.1 Validate the MSVC path end to end (Build Tools 18, Windows SDK
      10.0.26100): build, 99/99 tests, CLI exercised by hand at n=30
- [x] 8.2 Document the stack in `TECH_README.md` section 6 (prerequisites,
      MSVC terminal setup, execution, algorithms, cache, recursion depth,
      tests, troubleshooting rows)
- [x] 8.3 Add `build.cmd`, `test.cmd`, `run.cmd` console scripts loading the
      MSVC environment on demand, documented in `TECH_README.md` 6.3
