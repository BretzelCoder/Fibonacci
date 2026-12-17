## 1. Toolchain and project skeleton

- [ ] 1.1 Install a Rust stable toolchain (`rustup`) and verify
      `rustc --version` and `cargo --version` run
- [ ] 1.2 Create `fibonacci-rust/` with a `Cargo.toml` (edition 2024,
      `num-bigint` dependency), a committed `Cargo.lock`, and
      `#![deny(warnings)]` at the crate root
- [ ] 1.3 Add `fibonacci-rust/.gitignore` for `target/` and the root
      `.gitignore` entry
- [ ] 1.4 Confirm `cargo test` runs on an empty suite

## 2. Constants and domain model

- [ ] 2.1 Add `constants.rs` with `MAX_N = 5000`, `MAX_N_NAIVE = 35` and the
      worker-thread stack size (16 MB, configurable in code)
- [ ] 2.2 Add `models.rs` with `CacheStats` (`hits`, `misses`),
      `AlgorithmResult` (optional result, optional cache stats, skip flag +
      reason) and `ComputeResponse`
- [ ] 2.3 Add the `OutOfRange` error type with a message naming the supported
      range

## 3. Algorithms

- [ ] 3.1 Add the `Algorithm` trait: metadata accessors, `max_n`,
      explicit-inclusion flag, and the provided `compute` template method
      validating `0 <= n <= max_n` once
- [ ] 3.2 Implement `NaiveRecursiveAlgorithm` (bound 35, explicit inclusion,
      computed in `u64`)
- [ ] 3.3 Implement `MemoizedAlgorithm` (bound 5000, `&mut self` recursion
      over a hand-rolled `HashMap`, left-to-right single-expression
      recursion, with the C++-contrast comment)
- [ ] 3.4 Implement `IterativeAlgorithm` (bound 5000, O(1) space)
- [ ] 3.5 Implement `FastDoublingAlgorithm` (bound 5000, iterative bit walk)

## 4. Cache

- [ ] 4.1 Add the `FibonacciCache`: `HashMap<i32, BigUint>` counting one hit
      or miss per lookup, single-threaded by documented assumption
- [ ] 4.2 Verify cold-cache counts for F(30) are Hits=28, Misses=31 — the
      same accounting as the four other stacks
- [ ] 4.3 Verify warm-cache, reset and per-instance isolation behaviors

## 5. Service, report and CLI

- [ ] 5.1 Implement `FibonacciService`: registration-order execution on a
      16 MB worker thread, per-measurement cache reset, skip rules,
      agreement check, fastest selection with ties to the earlier algorithm
- [ ] 5.2 Add the report module: per-algorithm rows, nanosecond times,
      integrity check, pairwise comparisons, winner — all through
      `std::io::Write`, testable without a real console
- [ ] 5.3 Add the CLI: interactive prompt (default 30), non-interactive
      first-argument mode, result abbreviation at n=5000, readable
      out-of-range error, `std` only (no `clap`)

## 6. Tests

- [ ] 6.1 Add the test suite: reference values, four-algorithm agreement,
      bounds, cache counts, service behavior (including a scripted clock for
      deterministic timing tests), report formatting, CLI parsing
- [ ] 6.2 Verify the whole suite passes with `-D warnings` active

## 7. Validation and documentation

- [ ] 7.1 Validate end to end on Windows: `cargo build --release`,
      `cargo test --release` green, CLI exercised by hand at n=30 (Hits=28,
      Misses=31) and n=5000 (1045 digits)
- [ ] 7.2 Document the stack in `TECH_README.md` (prerequisites, install,
      run, test, algorithms, troubleshooting rows) and update the stack
      table
