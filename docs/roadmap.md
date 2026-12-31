# Microstructure Lab — Roadmap & status

A C++23 market-data replay and execution-simulation engine (NASDAQ ITCH 5.0), with a planned
Python research interface. This file is the quick "where are we / what's next" overview.
Last updated: 2026-12-29.

## How we work

- **Test-first:** (1) agree the approach, (2) write and approve the tests, (3) then write code.
- Lean, human-readable docs: one design doc per feature in `docs/design/`; ADRs in
  `docs/decisions/` only for cross-cutting choices. Full rules in `CLAUDE.md`.
- Feature branch per milestone; small commits; commits authored by the maintainer only.
  Each step is verified (format + clang-tidy + build + tests) before committing.

## Milestones

- **M0 — Foundation** ✅ Done (merged). CMake + presets, GoogleTest, clang-format/tidy,
  sanitizers, GitHub CI. See `docs/decisions/ADR-0001`, `ADR-0002` (C++23).
- **M1 — Market-data ingestion & normalisation** 🚧 In progress.
  Design: `docs/design/milestone-1-market-data-ingestion.md`. Branch: `market-data-ingestion`.
- **M2 — Order-book reconstruction & deterministic replay** — Planned.
- **M3 — Execution simulation** (queue priority, fills, fees, latency) — Planned.
- **M4 — Strategy interface & signal computation** (no look-ahead) — Planned.
- **M5 — Python research bindings & evaluation harness** — Planned (deferred).

Only M0/M1 are specified; M2–M5 are a roadmap, each needs its own design doc before work.

## M1 steps

1. ✅ Event model + strong types + unit tests.
2. ✅ `ByteSource` + `ByteReader` (big-endian / 48-bit field readers) + tests.
3. ✅ Framer (BinaryFILE 2-byte length prefix) + truncation handling + tests.
4. Decoder + Normaliser/Validator for the in-scope messages; malformed policy + diagnostics.
5. Symbol filter (`stock_locate`) + ordering/monotonicity checks.
6. Streaming gzip `ByteSource` (zlib); integration smoke over the real ~5 GB sample.
7. Determinism + fuzz/sanitizer tests; completion notes.

## Resume here

On branch `market-data-ingestion`. Next: **M1 step 4 — Decoder + Normaliser/Validator**
(decode each in-scope ITCH message from a framed payload into the `Event` model, with
well-formedness validation and the Strict/Lenient malformed policy + diagnostics). Built on
`Framer` + `ByteReader`. Follow the test-first flow.
