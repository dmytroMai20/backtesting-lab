# ADR-0002: Adopt C++23

- **Status:** Accepted
- **Date:** 2026-12-28
- **Decision owner:** [Human maintainer]
- **Related:** ADR-0001 (build/tooling scaffold), CLAUDE.md, M1 market-data ingestion spec (forthcoming)

## Context

M1's ingestion API needs an explicit, type-level error-reporting convention (end-of-stream
vs. fatal error) rather than relying on exceptions alone. The clean tool for this is
`std::expected`, which is **C++23**; the project was originally C++20 (ADR-0001). The
maintainer chose to raise the standard to C++23 — primarily for `std::expected`, with other
C++23 library utilities available if useful later.

## Decision drivers

- Explicit, return-type-level error handling at API boundaries (`std::expected`).
- Avoid adding a third-party dependency solely for an `expected` type.
- Current toolchain already supports C++23's `std::expected`.

## Options considered

- **A — Stay C++20, use exceptions / `optional` + typed exception.** No standard change; but
  the error path is not visible in the type, and exceptions in a hot ingest loop are less
  explicit.
- **B — Stay C++20, add `tl::expected` (third-party).** Gets `expected` semantics without a
  standard bump, but adds a dependency to maintain/justify for something now standard.
- **C — Adopt C++23, use `std::expected` (chosen).** Explicit error types, no extra
  dependency, plus other C++23 utilities available later.

## Decision

Adopt **C++23** as the project language standard. Use `std::expected` for error reporting at
API boundaries (e.g. the M1 event source). This supersedes the C++20 language-standard choice
recorded in ADR-0001; all other ADR-0001 decisions stand.

## Consequences

- Positive: explicit error handling without a dependency; access to C++23 library facilities.
- Build: `cxx_std_23` / `CMAKE_CXX_STANDARD 23` across the library, tests and presets.
- CI toolchain: CI builds with the runner's **current default GCC and Clang** rather than
  fixed-pinned versions. The earlier pins (`g++-12` / `clang-17`) failed in C++23 mode
  against the runner's much newer libstdc++ (GCC 15) — a compiler/stdlib era mismatch, not a
  defect in our code. Matched-era toolchains avoid it, and this removed the need for a
  libc++/libunwind workaround. Consequence: we no longer CI-enforce a fixed minimum compiler;
  the minimum is documented, not gated. `std::expected` requires libstdc++ ≥ GCC 12 or
  libc++ ≥ LLVM 16, so that is the de facto floor. Local macOS dev uses Homebrew Clang + libc++.
- Risk: C++23 feature support is uneven across compilers; we currently rely only on
  `std::expected`. If an older compiler must be supported later, pin it explicitly and solve
  its stdlib pairing then.

## Verification

Build and tests green under C++23 locally (`dev-macos`) and in CI (`ci-linux-gcc`,
`ci-linux-clang` using the runner's default compilers), plus a check that `std::expected`
compiles with the toolchain.

## Open questions

None blocking. Revisit the GCC floor only if C++23 gaps appear in CI.
