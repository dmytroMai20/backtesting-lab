# M1 — Market-data ingestion & normalisation

**Status:** Approved · **C++23** (ADR-0002) · Wire formats are authoritative in
`docs/specs/NQTVITCHSpecification.pdf`.

## Goal

Turn raw NASDAQ market data into a clean, deterministic, normalised event stream that later
milestones (order book, execution simulation, research) build on. M1 covers one feed —
NASDAQ TotalView-ITCH 5.0 — and one instrument.

## Scope

**In:** read a gzip-compressed ITCH 5.0 BinaryFILE (one trading day, all symbols, ~5 GB
compressed, streamed); decode, validate and normalise the in-scope messages; filter to one
configured symbol; expose a chronologically-ordered in-memory event stream plus diagnostics.

**Out (later milestones):** order-book reconstruction, order-reference resolution, fills,
strategy; MoldUDP framing and gap detection; multiple symbols or days; tick-size
normalisation; receive-time / latency; Python bindings.

## Approach

The file is far larger than memory, so everything **streams** through five stages with clean
seams:

```
ByteSource → Framer → Decoder → Normaliser/Validator (+ symbol filter) → EventStream
```

1. **ByteSource** — streams and inflates the gzip incrementally (zlib), yielding raw bytes in
   bounded memory. Swappable: real file vs. in-memory for tests.
2. **Framer** — splits the byte stream into messages using ITCH's 2-byte big-endian length
   prefix (BinaryFILE framing); detects truncation.
3. **Decoder** — reads big-endian fields at fixed offsets into typed structs, including the
   6-byte (48-bit) timestamp. Never `reinterpret_cast`s the buffer.
4. **Normaliser/Validator** — validates message well-formedness and maps to the normalised
   `Event` model, applying the malformed-data policy.
5. **EventStream** — the pull API `next()`; preserves arrival order, verifies timestamp
   monotonicity, filters to the configured symbol, and carries diagnostics.

Output: a deterministic, chronologically-ordered stream of validated, self-contained `Event`
values. Same bytes in → identical events and diagnostics out.

## Key decisions

- **Event model.** `Event = { EventHeader header; std::variant<…14 message structs…> body; }`.
  The header (timestamp, stock_locate, tracking_number) lives *outside* the variant so
  ordering/filtering never inspect the body. Chosen over a flat tagged struct (fields valid
  only by convention) and over polymorphism (heap per event). Events are copyable,
  self-contained values — no views into the byte buffer — so they outlive it (M2 may retain
  them).
- **Numbers.** Fixed-width integer strong types in raw exchange units: `Price` = int64 in
  1/10000 dollar with an explicit "no price" state; `Shares` (4-byte) vs `CrossShares`
  (8-byte, for Q/I); `OrderRef`, `MatchNumber`, `StockLocate`, `TrackingNumber`. No floating
  point; no tick-size conversion (needs the stock directory → M2).
- **Clock.** One `ExchangeTimestamp` (ns since midnight) — a time-of-day offset, not an
  absolute instant (no fabricated date/timezone). Receive time is omitted (absent in
  BinaryFILE); no replay time in M1.
- **Ordering.** Preserve arrival order and *verify* monotonicity rather than re-sort
  (re-sorting would mask corruption). Equal timestamps keep arrival order → a total order
  that is a function of the bytes alone. No gap detection (BinaryFILE has no sequence
  numbers).
- **Validation & malformed data.** Validate message well-formedness only (length-vs-type,
  known type, enum/range, monotonicity); cross-message state is M2. Policy is configurable,
  **Strict (fail-fast) by default**, Lenient skips-and-counts — neither ever reinterprets.
  Diagnostics are part of the result, not log-only.
- **Enums.** Scoped, char-backed, each enumerator = the wire ASCII code, plus `Unknown = 0`
  (an engine sentinel, not a wire code) so default construction is valid and the decoder has a
  target for unmapped codes, which the validator then rejects/counts.
- **Errors.** `next()` returns `std::expected<std::optional<Event>, IngestError>`: a value, a
  clean end (`nullopt`), or a typed error.
- **Dependency.** zlib for streaming gunzip, isolated behind `ByteSource` (system
  `find_package(ZLIB)` vs. pinned FetchContent decided when wiring that stage).

## In-scope messages

`S` system event · `R` stock directory · `A`/`F` add · `E`/`C` executed · `X` cancel ·
`D` delete · `U` replace · `P`/`Q`/`B` trades · `H` trading action · `I` NOII. `H` and `I` are
fully normalised. Everything else is skipped by declared length and counted. Field layouts are
per the spec PDF.

## Things worth knowing

- The 48-bit timestamp has no native type — assembling it is a classic defect source; it gets
  dedicated tests.
- `C` keeps its printable flag and a price distinct from the add; `U` introduces a new order
  reference and retires the old one. M1 normalises both faithfully but does **not** resolve
  the relationships (that is M2 order-book state).
- NOII far/near/reference prices can be absent → `Price::none()`, never a magic 0.
- Symbol filter is single-pass: the target's `stock_locate` comes from its `R` (Stock
  Directory) message, which precedes its trading messages; keep `S` plus matching-locate
  messages and skip+count the rest.
- Honest limitation: replaying historical data does not model how the market would have
  reacted to our own orders (relevant to later milestones, stated here for clarity).

## Testing & acceptance

Done when, with recorded evidence:

- golden byte-vectors decode to the expected events (incl. min/mid/max 48-bit timestamps);
- each malformed category behaves per policy (Strict errors, Lenient counts), nothing
  reinterpreted;
- symbol filtering yields only the target's events plus `S`;
- identical bytes produce identical events and diagnostics (determinism);
- fuzz / random bytes never crash or trip ASan/UBSan;
- a smoke run over the real gzip sample reports plausible per-type counts, monotonic
  timestamps, and zero unexpected malformed under Strict (slow; a separate integration
  target).

## Plan (small, reviewed steps — tests before code)

1. ✅ Event model + strong types + unit tests.
2. `ByteSource` + in-memory source; big-endian/48-bit field readers; golden vectors.
3. Framer (length prefix) + truncation handling.
4. Decoder + Normaliser/Validator for the in-scope types; malformed policy + diagnostics.
5. Symbol filter + ordering/monotonicity checks.
6. Streaming gzip `ByteSource` (zlib); integration smoke over the real sample.
7. Determinism + fuzz/sanitizer tests; completion notes.
