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
- Portability floor: `std::expected` is available in libstdc++ since **GCC 12** and libc++
  since **LLVM 16** (CI pins Clang 17), so the existing floor holds. GCC 12 spells C++23 as
  `-std=c++2b`; CMake's `cxx_std_23` handles the mapping.
- Build: `cxx_std_23` / `CMAKE_CXX_STANDARD 23` across the library, tests and presets.
- Risk: C++23 feature support is uneven across compilers; we currently rely only on
  `std::expected`. If gaps surface, revisit raising the floor to GCC 13.
- CI tests two self-consistent standard-library stacks: **GCC + libstdc++** and
  **Clang + libc++** (`-stdlib=libc++`). The Clang-with-libstdc++ combination is avoided in
  C++23 mode because a recent runner libstdc++ (GCC 15) fails to compile under Clang 17;
  libc++ matches our macOS dev toolchain, which already builds clean.

## Verification

Build and tests green under C++23 locally (`dev-macos`) and in CI (`ci-linux-gcc`,
`ci-linux-clang` at the g++-12 / clang++-17 floor), plus a check that `std::expected`
compiles with the pinned toolchain.

## Open questions

None blocking. Revisit the GCC floor only if C++23 gaps appear in CI.
