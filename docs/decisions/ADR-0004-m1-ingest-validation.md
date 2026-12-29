# ADR-0004: M1 ingestion trust boundary, malformed-data policy & gzip dependency

- **Status:** Accepted
- **Date:** 2026-12-29
- **Decision owner:** [Human maintainer]
- **Related:** docs/specs/milestone-1-market-data-ingestion.md, ADR-0003

## Context

ITCH input is an untrusted byte stream: "do not assume exchange messages are well-formed
merely because a sample dataset is" (CLAUDE.md). M1 must define exactly what is validated,
how malformed data is handled, and how the gzip-compressed input is read.

## Decisions

1. **Trust-boundary validation (message well-formedness only).** At ingest, validate:
   declared framing length vs. the expected length for the type; truncation; known vs. unknown
   type; enum/range (side, system-event code, printable flags, shares/price within
   representable range; symbol is valid padded ASCII); and exchange-timestamp monotonicity.
   M1 does **not** validate cross-message state (duplicate order refs, execute/cancel of an
   unknown ref) — that is order-book state and belongs to M2. This keeps the separation crisp.

2. **Malformed/unsupported policy — configurable, Strict by default.** A `MalformedPolicy`
   with `Strict` (default: fail fast with a typed error) and `Lenient` (skip the message,
   record it, continue). In **both** modes a message is only ever accepted or skipped-and-
   counted — **never reinterpreted**. Diagnostics (count by reason, first offending offset,
   skipped-type tallies) are part of the public result, not log-only.
   - Over hard-fail-only (one bad byte aborts a research run) and skip-only (risks silently
     dropping data). Strict-by-default satisfies "do not silently reinterpret" while leaving a
     robust opt-in mode.

3. **Error reporting — `std::expected`.** `next()` returns
   `std::expected<std::optional<Event>, IngestError>`: value, clean `nullopt` end, or typed
   error (C++23, per ADR-0002). Keeps the common loop clean without exceptions on the hot path.

4. **Gzip input — `zlib`.** The sample is a gzip-compressed BinaryFILE (~5 GB compressed, full
   day) and must be **streamed/inflated incrementally** (no whole-file load). `zlib` is the
   justified dependency: ubiquitous, stable, available on macOS and Linux, tiny API surface.
   It sits behind the `ByteSource` seam, so an uncompressed or in-memory source needs no zlib.
   - Over requiring the user to pre-`gunzip` (needs tens of GB of disk and a manual step) and
     over a heavier compression library (unjustified).

## Consequences

- Clear, honest failure behaviour; robustness is an explicit opt-in, not an accident.
- One new third-party dependency (`zlib`), isolated behind `ByteSource`; acquisition approach
  (system package vs. pinned FetchContent) decided at implementation.
- No gap detection is offered (BinaryFILE has no sequence numbers) — documented limitation.

## Open questions

- `zlib` acquisition: system `find_package(ZLIB)` vs. pinned FetchContent (reproducibility
  vs. build simplicity) — decide when wiring the streaming source.
- Default first-N diagnostic retention count under Lenient.
