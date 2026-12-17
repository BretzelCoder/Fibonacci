## Context

The `fibonacci-cpp/` stack was implemented and merged (PR #15) before an
OpenSpec change was drafted for it. This design records the decisions made
during that implementation, so the delta spec and future maintainers can rely
on the rationale rather than reverse-engineering it from the code. The
constraints inherited from the other three stacks are: four algorithms with
identical metadata and bounds, per-measurement cold-cache accounting, a
comparison report with integrity check and winner, and a self-contained
build.

## Goals / Non-Goals

**Goals:**

- Same four algorithms, same bounds, same report structure as the Python,
  .NET and Java stacks.
- Cache hit/miss accounting identical to `functools.lru_cache` (cold F(30)
  reports Hits=28, Misses=31 in every stack).
- Deterministic, compiler-independent behavior (recursion shape, counts).
- Testable without launching processes: streams instead of consoles.

**Non-Goals:**

- No network endpoint and no UI: the CLI is the only surface, matching the
  Python stack's CLI rather than the .NET/Java web surfaces.
- No benchmarking framework: timings are single wall-clock measurements,
  like every other stack.
- No thread-safety: the service is single-threaded by design.

## Decisions

### D1. `compute()` is a non-virtual template method

`Algorithm::compute(int)` validates `0 <= n <= max_n()` once, then delegates
to the protected pure-virtual `do_compute(int)`. Implementations never repeat
the guard, and adding an algorithm cannot forget it. Metadata accessors
(`name`, `label`, `time_complexity`, `space_complexity`, `max_n`) are pure
virtuals returning `std::string_view` to string literals: no per-instance
storage, no lifetime risk, and the service copies them into
`AlgorithmResult::std::string` members at report time.

### D2. Two statements for the memoized recursion

`memoized(n-1) + memoized(n-2)` would let the compiler pick the operand
evaluation order (the operands of `+` are unsequenced in C++), changing the
recursion shape and therefore the hit/miss counts. The code evaluates
`n-1` then `n-2` in two explicit statements and stores each result before
combining. The comment in `memoized_algorithm.cpp` documents this at length:
making the accounting deterministic is the point of the exercise, and the
tests assert the exact cold-cache counts.

### D3. Hand-rolled cache with library-grade semantics

`FibonacciCache` wraps an `std::unordered_map<int, BigInt>` and counts one
hit or miss per `find`. `find` returns a `const BigInt*` (nullptr on miss)
whose validity is documented: stable until `clear`, unaffected by other
inserts — the guarantee actually needed by the algorithm, no more. The cache
is not thread-safe; the owner (the service, single-threaded) serializes
access, as stated in the class comment.

### D4. A linker-forced 16 MB stack

At n=5000 a cold memoized run recurses 5000 frames deep, which the default
1 MB Windows stack cannot absorb in Debug. A CMake interface target
`fibonacci_deep_stack` propagates `/STACK:16777216` (MSVC) or
`--stack=16777216` (MinGW) to every executable linking `fibonacci_core`;
Linux and macOS give the main thread 8 MB, which suffices. The size is
tunable with `-DFIBONACCI_STACK_BYTES`. This replaces Python's
`sys.setrecursionlimit` and Java's dedicated 32 MB-stack thread.

### D5. Fast doubling is iterative here

The Java and .NET stacks recurse on n/2 for fast doubling; this stack walks
the bits of n from strongest to weakest in a loop. Rationale: the memoized
algorithm already exercises deep recursion, and `fibonacci_deep_stack` exists
for it — there is no reason to give a second algorithm the same dependency.
It is the C++ counterpart of Python's `sympy.fibonacci`.

### D6. Dependencies fetched with pinned hashes

Boost.Multiprecision and GoogleTest are downloaded at the first CMake
configuration via FetchContent, with versions and SHA-256 fingerprints fixed
in the `CMakeLists.txt`. Nothing is committed, nothing is vendored, and the
~150 MB Boost download happens once per `build/` directory.

### D7. Warnings break the build

`-Werror` / `/WX` (opt-out: `-DFIBONACCI_WARNINGS_AS_ERRORS=OFF`), mirroring
`TreatWarningsAsErrors` (.NET) and `-Xlint:all -Werror` (Java). This caught a
dangling-reference bug in the tests during MSVC validation that Clang had
silently tolerated (a reference into a destroyed `ComputeResponse` temporary,
reported as empty strings in Release and an access violation in Debug).

### D8. Console scripts instead of a documented environment dance

`build.cmd`, `test.cmd` and `run.cmd` live in `fibonacci-cpp/`, load the
MSVC environment (`vcvars64.bat`) only when `cl` is missing from `PATH`, and
forward their arguments to CMake, CTest and the CLI. They make the stack
buildable from any terminal (PowerShell, cmd, VS Code) without replicating
the Native Tools prompt instructions in every workflow.

## Risks / Trade-offs

- **Hand-rolled cache vs. a library** (e.g. `boost::lru_cache`-style
  utilities): intentional — writing the accounting is the learning goal, and
  the hit/miss parity with the other stacks is test-enforced.
- **`std::format` requirement narrows compiler support** (MSVC 2022+,
  GCC 13+, Clang 17+): accepted, it removes the `fmt` dependency.
- **MSVC tested, GCC/Clang not re-validated after the merge**: the initial
  Clang 22 validation predates the dangling-reference test fix; the fix is
  in test code only, but a GCC/Clang re-run is cheap and worth doing before
  the next release.
- **FetchContent downloads Boost at configure time** (~150 MB, once per
  build directory): accepted, it keeps the repository self-contained with
  pinned hashes.

## Migration Plan

Nothing to migrate: the stack is merged and validated. This change only adds
the documentation under `openspec/changes/add-cpp-native-stack/`, and a
follow-up syncs the delta spec into `openspec/specs/cpp-fibonacci-stack/`
(the pattern used by `add-java-spring-stack` then
`chore/sync-java-spec`).

## Open Questions

- Should `automated-testing` and `gui-usage-history` get their real Purpose
  sections (their scaffolding placeholders are still in place)? The synced
  `java-fibonacci-stack` spec already has one; the same is planned for
  `cpp-fibonacci-stack`.
