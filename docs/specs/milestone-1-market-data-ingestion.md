# Feature Specification: Milestone 1 — Market-data ingestion & normalisation

- **Status:** Approved
- **Owner:** [Human maintainer]
- **Milestone:** 1
- **Related ADRs/issues:** ADR-0003 (event model, numeric & clock representation),
  ADR-0004 (ingestion trust boundary, malformed policy & gzip dependency)

> The authoritative reference is the official spec committed at
> `docs/specs/NQTVITCHSpecification.pdf`. The common header
> (`Type@0 · StockLocate@1(2) · Tracking@3(2) · Timestamp@5(6) · body@11`), the 6-byte
> ns-since-midnight timestamp, `Price(4)` (4 implied decimals), and the `S`/`H`/`I` layouts
> are verified against it. Each remaining per-message body is verified against that PDF as it
> is implemented, before its tests become a contract.

## 1. Problem and motivation

The engine needs a correct, deterministic way to turn raw NASDAQ market data into a clean,
normalised event stream that later milestones (order-book reconstruction, execution
simulation, research) can build on. M1 delivers exactly that for one feed format
(NASDAQ TotalView-ITCH 5.0) and one instrument, establishing the data model, numeric and
clock-domain conventions, and the trust-boundary discipline the rest of the project inherits.

## 2. Scope

### In scope

- Read a raw NASDAQ TotalView-ITCH 5.0 **BinaryFILE**, gzip-compressed, streamed (the sample
  is a full trading day, all symbols, ~5 GB compressed — it cannot be held in memory).
- Decode and **normalise** the in-scope message types into a typed event model.
- **Validate** every consumed field at the trust boundary.
- Filter to a **single configured symbol** for one trading day (resolve its `stock_locate`
  from Stock Directory messages; see §5).
- Expose a deterministic, chronologically-ordered, pull-based **in-memory event stream**.
- Report **ingestion diagnostics** (counts of skipped/malformed messages by reason, first
  offending offset).

### Out of scope

- Order-book reconstruction, order-reference resolution, fills, strategy — all M2+.
- MoldUDP64 framing and sequence-number gap detection (BinaryFILE has no sequence numbers).
- Multiple symbols, multiple days, instrument tick-size normalisation.
- Receive-time / latency modelling (absent from BinaryFILE).
- Python bindings.

## 3. Terminology and semantics

- **BinaryFILE**: NASDAQ's on-disk ITCH framing — each message preceded by a 2-byte
  big-endian length, followed by that many payload bytes; first payload byte is the message
  type. (To verify against the spec.)
- **Exchange time**: nanoseconds since midnight US/Eastern of the trading day, carried on the
  wire as a 6-byte (48-bit) big-endian value. This is a time-of-day offset, **not** an
  absolute instant; M1 does not fabricate a date/timezone.
- **`stock_locate`**: a per-day `uint16` id NASDAQ assigns to each symbol (announced in the
  Stock Directory `R` message). Present in every message header; used for symbol filtering.
- **Normalised event**: a validated, typed, self-contained value produced from one message.
- **Arrival order**: the order messages appear in the file; the ordering tie-break (see §4 of
  the non-functional requirements and ADR-0003).

## 4. Functional requirements

- FR-1: Given a gzip-compressed ITCH 5.0 BinaryFILE, the ingest produces normalised events in
  **arrival order**, streaming (bounded memory independent of file size).
- FR-2: The following message types are **normalised** (codes to be confirmed against the
  spec): System Event `S`, Stock Directory `R`, Add Order `A`, Add Order w/ MPID `F`, Order
  Executed `E`, Order Executed w/ Price `C`, Order Cancel `X`, Order Delete `D`, Order Replace
  `U`, Trade `P`, Cross Trade `Q`, Broken Trade `B`, Stock Trading Action `H`, NOII `I`.
  `H` and `I` are **fully normalised** (all fields): `H` → trading state (`H`/`P`/`Q`/`T`) +
  reason; `I` → paired/imbalance shares, imbalance direction, far/near/current-reference
  prices (with "no price" sentinel handling), cross type and price-variation indicator.
- FR-3: All other known-but-unsupported and unknown message types are **decoded only enough to
  skip** (by declared length), **counted** in diagnostics, and never reinterpreted.
- FR-4: Prices, shares, order references, locates and match numbers are represented as
  fixed-width integer strong types in **raw exchange units** (no floating point; no tick-size
  conversion). See ADR-0003.
- FR-5: Each event carries exchange time as an `ExchangeTimestamp` (ns since midnight). No
  receive time and no replay time are present. See ADR-0003.
- FR-6: Given a configured target symbol, the stream yields only that symbol's events plus
  day-level System Event (`S`) messages; all other symbols' messages are skipped (counted).
  The target's `stock_locate` is resolved from its Stock Directory `R` message (§5).
- FR-7: Every consumed field is validated at the trust boundary (declared length vs type,
  known type, truncation, enum/range, timestamp monotonicity). See ADR-0004.
- FR-8: Malformed/unsupported handling follows a configurable policy defaulting to **Strict**
  (fail-fast). Lenient (skip-and-count) is opt-in. A skipped message is never reinterpreted.
  See ADR-0004.
- FR-9: The event source exposes a pull API returning `std::expected<std::optional<Event>,
  IngestError>`: a value event, `std::nullopt` at clean end-of-stream, or an error. Cumulative
  `IngestDiagnostics` are queryable.
- FR-10: Ingestion is **deterministic**: identical input bytes yield an identical event
  sequence and identical diagnostics across supported platforms and compilers.

## 5. Interfaces and contracts

Pipeline with separable stages (see ADR-0003 for the full rationale):

`ByteSource → Framer → Decoder → Normaliser/Validator (+ symbol filter) → EventStream`

- **`ByteSource`** — non-owning byte provider. Implementations: a streaming gzip file source
  (production), and an in-memory source (tests / future synthetic generator). Owns its backing
  resource via RAII; `EventSource` borrows it with a documented lifetime.
- **`Event`** — a value type: a common header (`ExchangeTimestamp`, `stock_locate`,
  `tracking_number`) plus a `std::variant` body (one struct per normalised type). Copyable,
  self-contained (no views into the source buffer), so it safely outlives the buffer.
- **Symbol filter** — single-pass: Stock Directory `R` messages precede trading messages in a
  valid ITCH day, so the target symbol's `stock_locate` is resolved on the fly; subsequent
  messages are kept iff their `stock_locate` matches (plus `S`). An order/trade message whose
  `stock_locate` has no preceding `R` is a validation condition (ADR-0004).
- **`EventSource::next()`** → `std::expected<std::optional<Event>, IngestError>`.
- **`IngestDiagnostics`** — counts by skip/malformed reason, first offending byte offset,
  skipped-type tallies; part of the public result, not log-only.

Ownership/lifetime, exact type names and signatures are fixed in ADR-0003 and refined during
implementation.

## 6. Non-functional requirements

- Correctness & determinism: FR-10 is a tested invariant (byte-identical input → identical
  output + diagnostics).
- Memory: bounded, independent of input size (streaming); no whole-file load.
- Performance: no numeric target for M1 (correctness first). Record a throughput baseline on
  the real sample once it runs, with methodology, but draw no conclusions from it yet.
- Portability: builds under the project's current toolchains (see ADR-0002); no endianness or
  alignment assumptions (ITCH is big-endian; decode by explicit byte assembly, never
  `reinterpret_cast` over the buffer).
- Dependency: `zlib` (or equivalent) for gzip streaming — justified in ADR-0004.

## 7. Edge cases and failure behaviour

- Truncated final message / empty file / non-ITCH input → clear, early, typed error.
- Declared length ≠ expected length for the type → malformed (policy).
- Unknown message type → skip-and-count (never speculatively decoded).
- Out-of-range enum/side/shares/price → malformed (policy).
- Strictly decreasing exchange timestamp → validation finding (policy); order is preserved,
  never silently re-sorted.
- `C` (Executed w/ Price) printable flag and price distinct from the original add — preserved
  faithfully, not collapsed. `U` (Replace) retires one order ref and introduces another — both
  normalised; the relationship is **not** resolved (that is M2).
- 48-bit timestamp assembly (no native 48-bit type) — a dedicated test target.
- Order/trade message for a `stock_locate` with no preceding `R` → validation finding (policy).
- NOII (`I`) far/near/current-reference prices may carry a "no price" sentinel (per the spec's
  Data Types notes) — represented explicitly via the `Price` strong type, not as a magic 0.

## 8. Testing and acceptance criteria

- AC-1 (FR-1,2,4,5): golden byte-vector fixtures for each in-scope type decode to the expected
  normalised `Event` (round-trip), including min/mid/max 48-bit timestamps.
- AC-2 (FR-3,7,8): each malformed category (unknown type, short, overlong length, out-of-range
  enum, decreasing timestamp) is handled per policy — Strict errors, Lenient counts+skips —
  with correct diagnostics; nothing is reinterpreted.
- AC-3 (FR-6): symbol filtering yields only the target's events plus `S`; a second symbol's
  messages are excluded and counted.
- AC-4 (FR-10): two runs over identical bytes produce identical events and diagnostics.
- AC-5 (FR-9): the pull API contract holds — values, clean `nullopt` end, and typed errors.
- AC-6 (robustness): fuzz/random bytes never crash or trip ASan/UBSan (uses existing sanitizer
  presets).
- AC-7 (integration): a smoke run over the real gzip sample completes, reports plausible
  per-type counts, monotonic timestamps, and zero unexpected malformed under Strict. (Slow;
  run deliberately, not in the fast unit suite.)

Fixtures are small and independently reasoned; the real-sample test is a separate integration
target. Test ownership belongs to the test engineer; important test semantics need approval
before they become a contract.

## 9. Design constraints and decisions required

Material decisions are captured in ADR-0003 (event model, numeric & clock representation) and
ADR-0004 (trust boundary, malformed policy, gzip dependency), both **Proposed** pending
approval. Settled scope choices (maintainer-approved during scoping): ITCH 5.0 BinaryFILE;
ingest+normalise only; single symbol, single day; message set `S R A F E C X D U P Q B H I`
with `H` and `I` **fully normalised**; Strict default; `std::expected` error reporting
(C++23, ADR-0002); **`zlib`** for gzip streaming (ADR-0004).

To confirm during implementation:
- Each per-message body against `docs/specs/NQTVITCHSpecification.pdf` as it is built.
- `zlib` acquisition: system `find_package(ZLIB)` vs. pinned FetchContent (ADR-0004).

## 10. Risks and limitations

- Replaying historical data does not model how the market would have reacted to our orders;
  M1 only reproduces the observed feed. (Relevant to later milestones; stated for honesty.)
- No gap detection is possible from BinaryFILE (no sequence numbers); documented limitation.
- Single symbol / single day / single venue — no generality claims.
- ITCH field facts are provisional until verified against the official spec.

## 11. Implementation plan

Small, independently verifiable steps, each reviewed before the next (one implementation agent
at a time; tests designed with the test engineer):

1. Approve this spec, ADR-0003 and ADR-0004 (no code).
2. Event model + strong types + `ExchangeTimestamp` (header-only value types) + unit tests.
3. `ByteSource` abstraction + in-memory source; big-endian field readers + 48-bit timestamp,
   with golden-vector tests.
4. Framer (BinaryFILE length-prefix) + truncation/length validation.
5. Decoder + Normaliser/Validator for the in-scope types; malformed policy + diagnostics.
6. Symbol filter (stock_locate resolution) + ordering/monotonicity checks.
7. Streaming gzip `ByteSource` (zlib); integration smoke over the real sample.
8. Determinism and fuzz/sanitizer tests; completion evidence.

This is a plan, not permission to implement it all at once.

## 12. Completion evidence

*To be filled on implementation* (kept concise): what was delivered, how to run it, and the
pointer to ADR-0003/0004 for rationale.
