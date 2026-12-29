# backtesting-engine (Microstructure Lab)

A C++23 market-data replay and execution-simulation engine for studying short-horizon
market-microstructure signals, with a planned Python research interface. The project values
correct, deterministic, reproducible software and honest quantitative methodology equally.

## Status

**Milestone 0 (build & tooling scaffold) — in progress.** No engine components exist yet;
the build system and first component land in upcoming steps. See
[`docs/specs/milestone-0-scaffolding.md`](docs/specs/milestone-0-scaffolding.md).

## Layout

- `include/bt/` — public headers (C++ namespace `bt`)
- `src/` — engine library (`backtesting_engine`)
- `apps/` — executables
- `tests/` — unit/integration tests (GoogleTest)
- `benchmarks/` — Release-only benchmarks (added when there is something to measure)
- `cmake/` — build helpers
- `docs/` — architecture, decisions (ADRs), specs, engineering journal

## Toolchain

C++23, built with CMake + presets. Primary compiler: Homebrew LLVM Clang (keg-only, pinned
by absolute path); kept portable to GCC ≥ 12 for Linux CI. See
[`docs/decisions/ADR-0001-build-and-tooling-scaffold.md`](docs/decisions/ADR-0001-build-and-tooling-scaffold.md).

> Build/test commands will be documented here once the CMake presets land.

## Working agreement

Development is incremental and spec-driven: see [`CLAUDE.md`](CLAUDE.md) for the engineering
rules, agent roles and governance. Architecture is recorded in
[`docs/architecture.md`](docs/architecture.md) (approved designs only).
