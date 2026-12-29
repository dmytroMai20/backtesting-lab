# Microstructure Lab — Architecture

> **Scope of this document.** This records only **approved** architecture, not speculative
> plans. Per `CLAUDE.md`, do not add components, interfaces or data models here until they
> have been agreed and captured in an ADR. Proposed designs live in ADRs under
> `docs/decisions/` and feature specs under `docs/specs/` until approved.

## Status

Milestone 0 (build and tooling scaffold) is in progress. **No engine components exist
yet.** This section will be populated as components are designed and approved.

## Approved foundations

- Language/standard: C++23 (ADR-0002; raised from C++20 for `std::expected`).
- Build/tooling: see [ADR-0001](decisions/ADR-0001-build-and-tooling-scaffold.md) and
  [milestone-0 spec](specs/milestone-0-scaffolding.md).
- Naming: project `backtesting-engine`; library target `backtesting_engine`; C++ namespace
  and public-header root `bt` (`include/bt/...`).
- Source layout: `src/` (engine library), `apps/` (executables), `include/bt/` (public
  headers), `tests/`, `benchmarks/`, `cmake/` (build helpers).

## Intended component boundaries (not yet designed or approved)

The project plans to keep these responsibilities separate, each to be specified and
approved individually before implementation (listed here only to orient the layout; this
is **not** an approved design):

- market-data parsing
- event normalisation
- replay
- order-book state
- execution simulation
- strategy interface
- Python research bindings (deferred; separate ADR when Python work begins)

Clock domains (exchange time, receive time, replay/decision time) and price/quantity
representation (integer ticks/lots) will be fixed per component in their specs/ADRs.
