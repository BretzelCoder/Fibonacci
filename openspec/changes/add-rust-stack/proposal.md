## Why

The repository hosts four independent stacks solving the same problem
(comparing caching strategies for F(n)): Python (CLI/Flet), .NET 9 + Vue 3,
Java 21 + Spring Boot 3 and native C++20. Each exists so the same,
well-understood domain can be used to practice a new ecosystem.

A fifth implementation in Rust extends that pattern to the one ecosystem that
changes the terms of the exercise:

- **The borrow checker meets the hand-rolled cache.** The C++ stack already
  owns its cache explicitly (no `lru_cache`, no Caffeine, no `IMemoryCache`).
  Rust adds a second constraint on top: the recursive memoized method wants
  to read *and* write the same `HashMap` it is holding a borrow of. Getting
  the cold-cache accounting (Hits=28, Misses=31 at F(30), identical to the
  four other stacks) while satisfying the borrow checker — without
  `RefCell`, `Rc` or `unsafe` — is precisely the kind of lesson this
  repository exists for.
- **Evaluation order is guaranteed, unlike C++.** Rust evaluates the
  operands of `+` left to right, so the C++ stack's two-statement workaround
  (`memoized(n-1)` then `memoized(n-2)` in separate bindings to pin the
  recursion shape) becomes a one-expression recursion that is *provably*
  deterministic. The comparison documents what the C++ workaround was
  defending against.
- **Stack depth has an idiomatic answer.** A cold memoized run at n=5000 is
  5000 frames deep, past the 1 MB default Windows stack. Rust's answer is
  `std::thread::Builder::stack_size` — a dedicated worker thread, the same
  shape the Java stack chose (32 MB thread), with the size configurable.

## What Changes

- Add a self-contained `fibonacci-rust/` sub-project (Cargo, edition 2024)
  containing:
  - Four algorithm implementations behind an `Algorithm` trait — naive
    recursive, memoized (hand-rolled `HashMap` cache), iterative, fast
    doubling (iterative, bits of `n` strongest first) — with the bounds used
    by every other stack (`n <= 35` for the naive recursion, `n <= 5000` for
    the rest), each enforcing `0 <= n <= max_n` once, in the trait's
    template method.
  - A `FibonacciService` orchestration layer that measures each algorithm,
    resets the cache before each measurement, applies skip rules, verifies
    that all implementations agree, and selects the fastest.
  - A streaming CLI printing the same report structure as the C++ stack:
    per-algorithm rows (result, nanosecond time, cache statistics, skip
    reason), integrity check, pairwise comparisons, winner.
  - A test suite (`cargo test`, standard `#[test]` + `#[should_panic]` /
    `Result` assertions) covering the algorithms, the cache accounting, the
    service orchestration and the CLI parsing.
- Update `TECH_README.md` with a Rust section (prerequisites, installation,
  run, test, algorithms, troubleshooting) alongside the other four.
- Update the root `.gitignore` for Rust build output (`target/`).

No change to the Python, .NET, Java or C++ stacks, or their behavior — this
change is entirely additive.

## Capabilities

### New Capabilities
- `rust-fibonacci-stack`: a Rust implementation of the Fibonacci comparator,
  exposing the four algorithms and the same comparison report through a
  streaming CLI, with hand-rolled cache accounting that satisfies the borrow
  checker without interior mutability or `unsafe`.

### Modified Capabilities
(none — no existing spec-level behavior changes)

## Impact

- New directory `fibonacci-rust/` (sources, tests, `Cargo.toml`, committed
  `Cargo.lock`).
- Affected existing files: `TECH_README.md` (new section + updated stack
  table), `.gitignore` (add `target/`).
- New toolchain prerequisite: a Rust stable toolchain (`rustup`).
  `Cargo.lock` is committed, so dependency versions are pinned exactly like
  the C++ stack's FetchContent hashes.
- No network surface and no port: the CLI is the only surface, so no port
  coordination with the .NET (5000), Vite (5173) or Java (8080) stacks.
- No impact on the other four stacks; each remains independently buildable.
