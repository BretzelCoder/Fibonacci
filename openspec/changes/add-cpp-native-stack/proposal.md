## Why

The repository hosts three independent stacks solving the same problem
(comparing caching strategies for F(n)): the original Python CLI/Flet stack at
the repo root, a .NET 9 + Vue 3 stack in `fibonacci-dotnet/`, and a Java 21 +
Spring Boot 3 stack in `fibonacci-java/`. Each exists so the same, well
-understood domain can be used to practice a new ecosystem.

A fourth implementation in native C++20 extends that pattern to the
closest-to-the-metal ecosystem of the four. It is worth the exercise for three
reasons:

- **Nothing abstracts the cache away.** Python has `lru_cache`, .NET has
  `IMemoryCache`, Java has Caffeine. C++ has nothing built in: the memoized
  algorithm must own an `unordered_map` and count hits and misses by hand.
  The cache accounting the other three stacks get from a library is written
  explicitly here, which is the clearest way to see what those libraries
  actually do.
- **C++ makes the recursion-shape trap visible.** The operands of `+` are
  unsequenced in C++, so a naive `memoized(n-1) + memoized(n-2)` leaves the
  evaluation order — and therefore the recursion shape and the hit/miss
  counts — to the compiler. Making the counts deterministic requires two
  explicit statements, a lesson none of the managed stacks can even express.
- **Big integers and stack depth are handled by hand.** `uint64_t` overflows
  at F(94), and a 5000-frame recursion overflows the default 1 MB Windows
  stack. Both limits must be met deliberately (`cpp_int`, a linker-forced
  16 MB stack) instead of being absorbed by a runtime.

The stack was implemented and validated (MSVC 19.52, 99/99 GoogleTest tests,
Debug and Release) before this change was drafted; this change formalizes the
capability after the fact, so the spec reflects the code that actually ships.

## What Changes

- Add the OpenSpec change `add-cpp-native-stack` documenting the already
  -merged `fibonacci-cpp/` sub-project (CMake, C++20):
  - Four algorithm implementations behind an `Algorithm` base class whose
    `compute()` is a non-virtual template method enforcing the
    `0 <= n <= max_n()` contract — naive recursive, memoized
    (hand-rolled hash-map cache), iterative, fast doubling (iterative,
    bits of `n` strongest first) — with the bounds used by every other
    stack (`n <= 35` for the naive recursion, `n <= 5000` for the rest).
  - A `FibonacciService` orchestration layer that measures each algorithm,
    resets the cache before each measurement, applies skip rules, verifies
    that all implementations agree, and selects the fastest.
  - A streaming CLI whose report shows, per algorithm: result, elapsed time
    at nanosecond resolution, cache statistics, an integrity check,
    pairwise performance comparisons and the winner.
  - A 99-test GoogleTest suite, downloaded via FetchContent with a pinned
    SHA-256, alongside Boost.Multiprecision fetched the same way.
- Update nothing else: the stack, its `TECH_README.md` section and its console
  scripts (`build.cmd`, `test.cmd`, `run.cmd`) are already in `main`.

No change to the Python, .NET or Java stacks, or their behavior — this change
is entirely additive and documentation-only.

## Capabilities

### New Capabilities
- `cpp-fibonacci-stack`: a native C++20 implementation of the Fibonacci
  comparator, exposing the four algorithms and the same comparison report
  through a streaming CLI, with hand-rolled cache accounting.

### Modified Capabilities
(none — no existing spec-level behavior changes)

## Impact

- New files under `openspec/changes/add-cpp-native-stack/` only.
- No source, build or documentation file is touched: `fibonacci-cpp/` and the
  `TECH_README.md` section 6 already describe and ship the behavior this
  change specifies.
- Contributors wanting to build the stack need CMake >= 3.28 and a C++20
  compiler with `std::format` (MSVC 2022/Build Tools 18, GCC 13+, or
  Clang 17+). Boost and GoogleTest are downloaded automatically at the first
  configuration.
- No impact on the other three stacks; each remains independently buildable.
