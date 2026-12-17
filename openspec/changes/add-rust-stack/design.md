## Context

The Rust stack mirrors the native C++20 stack (PR #15) and its formalized
capability `cpp-fibonacci-stack`: four algorithms, identical bounds and
metadata, hand-rolled cache accounting, a streaming CLI report with
integrity check and winner, and a self-contained build with pinned
dependencies. The constraints fixed by the other four stacks are
non-negotiable: a cold F(30) must report Hits=28, Misses=31, and the report
structure must stay comparable across stacks.

This change is drafted **before** implementation, applying the lesson from
the C++ stack (which was specified after the fact).

## Goals / Non-Goals

**Goals:**

- Byte-for-byte comparable report structure with the C++ CLI.
- Cold-cache accounting identical to the four other stacks, without interior
  mutability (`RefCell`/`Mutex`), reference counting (`Rc`/`Arc`) or
  `unsafe`.
- Deterministic recursion shape, guaranteed by the language this time.
- Deep recursion handled without overflowing the default stack.

**Non-Goals:**

- No async runtime, no network endpoint, no UI: a plain CLI.
- No `rayon`/parallelism: the service is single-threaded by design.
- No benchmarking framework: single wall-clock measurements, like every
  other stack.

## Decisions

### D1. `Algorithm` trait with a template method via a provided method

The trait declares `name`, `label`, `time_complexity`, `space_complexity`,
`max_n` and the algorithm entry point `compute`. `compute` is a provided
method on the trait that validates `0 <= n <= max_n` once (returning
`Result<BigInt, OutOfRange>`) and delegates to a required `do_compute`.
Implementations never repeat the guard — the Rust translation of the C++
non-virtual template method.

### D2. `num-bigint` for arbitrary precision

`u64` overflows at F(94), so the scalable algorithms return
`num_bigint::BigUint`. It is the de-facto standard, `no_std`-capable, and
`Cargo.lock` pins its exact version, mirroring the C++ stack's pinned
FetchContent hashes. The naive recursion stays in `u64`: like in C++, it
measures the cost of the recursion itself, not of big-integer arithmetic.

### D3. The cache lives in the algorithm, guarded by `&mut self`

`MemoizedAlgorithm::do_compute(&mut self, n)` walks the recursion with
`&mut self`, so the `HashMap<i32, BigUint>` borrow is exclusive and no
interior mutability is needed. This works because the service serializes
algorithms; the class documentation states the single-thread assumption
explicitly, as the C++ stack does.

### D4. One-expression recursion is enough — and that is the lesson

Rust evaluates the operands of `+` left to right, by specification. The
C++ stack needed two statements to pin the recursion shape; here
`self.memoized(n - 1)? + self.memoized(n - 2)?` is provably
`n-1`-first, so the hit/miss counts are deterministic without a workaround.
The code comment points back to the C++ decision (D2 there) to make the
contrast explicit.

### D5. A dedicated 16 MB worker thread for the deep recursion

The default Windows main-thread stack (1 MB) cannot absorb 5000 frames.
`FibonacciService::compute_all` runs the algorithms on a thread spawned with
`std::thread::Builder::stack_size`, 16 MB by default and configurable
(`FIBONACCI_STACK_BYTES` at build time is not possible in Rust — the
configuration is a constant in `constants.rs`, changed like any code
constant, documented in the README). This is the Java stack's dedicated
thread (32 MB), right-sized to the C++ stack's 16 MB. The main thread only
waits on `join`.

### D6. Fast doubling is iterative, bits of `n` strongest first

Same rationale as the C++ stack (D5 there): the memoized algorithm already
owns the deep-recursion dependency; fast doubling stays a loop.

### D7. Pinned dependencies and warnings as errors

`Cargo.lock` is committed (exact dependency versions), and the build treats
warnings as errors: `RUSTFLAGS="-D warnings"` documented for builds plus
`#![deny(warnings)]` at the crate root — the Rust counterparts of
`-Werror` / `/WX` (.NET `TreatWarningsAsErrors`, Java `-Xlint:all -Werror`).

### D8. CLI in `std` only

Prompt on stdin (default n=30), `n` accepted as `std::env::args` first
argument, result abbreviation (leading/trailing digits + digit count) at
n=5000, readable out-of-range error. No `clap`: the argument surface is one
positional value, and zero dependencies beyond `num-bigint` keeps the
supply chain as small as the C++ stack's.

## Risks / Trade-offs

- **`&mut self` recursion couples the algorithm to ownership of its state**:
  intentional — it *is* the borrow-checker lesson, and it costs nothing at
  runtime.
- **5000 frames in Debug on Windows still need the big thread even with a
  small frame**: verified in the task list before any other work depends on
  it; if 16 MB proved tight, the constant goes up (32 MB, as Java), never
  down.
- **`num-bigint` performance is below dedicated crates** (`rug`/GMP):
  irrelevant at n <= 5000 and one less native dependency.
- **No web surface makes this stack less comparable to .NET/Java**:
  intentional — it mirrors the C++ stack, which already covers "native CLI";
  a Rust API/UI would be a separate capability.

## Migration Plan

1. Merge this change.
2. Implement `fibonacci-rust/` task by task (unchecked tasks in `tasks.md`),
   with `TECH_README.md` and `.gitignore` updates in the same PR series.
3. Sync the delta spec into `openspec/specs/rust-fibonacci-stack/` with a
   real Purpose (the `chore/sync-java-spec` / `chore/sync-cpp-spec`
   pattern).

## Open Questions

(none — both raised during review were resolved)

- ~~Stack size as a code constant or a CLI flag?~~ **Resolved: code
  constant** (D5 stands), keeping the CLI surface minimal and aligned with
  the C++ stack's build-time option.
- ~~Give `automated-testing` and `gui-usage-history` their real Purpose
  sections while this stack lands?~~ **Resolved: yes, in a dedicated
  PR** — kept out of this change, which stays focused on the new
  capability.
