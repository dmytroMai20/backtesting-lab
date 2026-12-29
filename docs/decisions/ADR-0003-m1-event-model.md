# ADR-0003: M1 normalised event model, numeric & clock representation

- **Status:** Accepted
- **Date:** 2026-12-29
- **Decision owner:** [Human maintainer]
- **Related:** docs/specs/milestone-1-market-data-ingestion.md, ADR-0004

## Context

M1 normalises NASDAQ ITCH 5.0 messages into an in-memory event model consumed by later
milestones (order book, execution sim, research). The representation, numeric units and
clock semantics are costly to change later, so they are decided here.

## Decisions

1. **Event model — `std::variant` envelope.** `struct Event { EventHeader header;
   std::variant<...> body; }`, with the header (`ExchangeTimestamp`, `stock_locate`,
   `tracking_number`) *outside* the variant and one struct per normalised message type.
   - Over a flat tagged struct (fields valid only by convention — the "silently reinterpret"
     hazard) and over polymorphism + `unique_ptr` (per-event heap, vtable, worse value
     semantics). The variant gives a type-enforced contract, value semantics, no heap, and
     exhaustive `std::visit`. Keeping the header outside the variant lets ordering/filtering
     read timestamp/locate without visiting the body.

2. **Numeric units — fixed-width integer strong types, raw exchange units.** `Price`
   (`int64`, in 1/10000 dollar as on the wire, widened for headroom/sentinels), `Shares`,
   `OrderRef` (`uint64`), `StockLocate` (`uint16`), `MatchNumber` (`uint64`). No floating
   point on the price/qty/identity path; **no tick-size normalisation in M1** (needs the stock
   directory and is an M2+ concern). Strong types prevent mixing (e.g. a locate where a ref is
   expected) at zero runtime cost. Human-readable dollars are a derived, lossy view only. The
   `Price` type encodes the NOII "no price" sentinel explicitly, not as a magic value.

3. **Clock — one `ExchangeTimestamp` per event.** Nanoseconds since midnight (wire: 6-byte
   big-endian), modelled as a strong type, explicitly **not** an absolute `time_point` (no
   fabricated date/timezone). Receive time is **omitted** (absent in BinaryFILE; adding it
   with a MoldUDP source later, not defaulted to 0 or to exchange time). No replay/decision
   time in M1.

4. **Events are self-contained copyable values** — no `span`/`string_view` into the source
   buffer (the 8-byte symbol is copied), so an `Event` safely outlives the byte buffer (M2 may
   retain events).

5. **Ordering** — preserve arrival order and *verify* exchange-timestamp monotonicity rather
   than re-sort (BinaryFILE is already ordered; re-sorting would mask corruption). Equal
   timestamps keep arrival order, giving a total order that is a deterministic function of the
   input bytes. An engine-internal monotonic stream index is assigned for identity/tests and
   is explicitly **not** an exchange sequence number.

## Consequences

- Strong contract and determinism; clean future pybind11 mapping (one binding per variant
  alternative).
- `sizeof(Event)` is the largest alternative plus tag — acceptable at M1; revisit only with
  profiling evidence.
- Decoding must assemble big-endian / 48-bit fields explicitly (never `reinterpret_cast` the
  buffer); this is a known defect source and gets dedicated tests.

## Resolved / notes

- H/I depth: **fully normalised** (maintainer decision; see spec FR-2).
- Each wire enum has an explicit `Unknown = 0` engine sentinel (not a wire code) so a
  default-constructed `Event` is valid and the decoder has a defined target for an unmapped
  code, which the validator then rejects/counts (ADR-0004).
- Per-message field sets/offsets are verified against the in-repo official spec
  (`docs/specs/NQTVITCHSpecification.pdf`) as each message is implemented. The common header
  (`Type@0 · StockLocate@1 · Tracking@3 · Timestamp@5(6) · body@11`) and `Price(4)` are
  already confirmed against it.
