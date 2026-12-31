# Microstructure Lab — Project Instructions

## Project goal

Build a high-quality C++23 market-data replay and execution-simulation engine, with a Python research interface. Use it to study short-horizon market-microstructure signals and whether their predictive value survives realistic execution assumptions.

The project has two equally important goals:

1. Produce technically sound, maintainable and measurable software.
2. Produce credible quantitative research with careful data handling and honest limitations.

The human maintainer is the technical lead. Claude and subagents are collaborators, not autonomous decision-makers.

## Working agreement

- Work incrementally. Do not generate or refactor large parts of the project in one pass.
- Before implementing a non-trivial feature, inspect the repository and identify the relevant specification, interfaces, tests and ADRs.
- If a specification is missing or ambiguous, stop and propose a concise set of questions or options. Do not silently fill important gaps.
- Present material design choices with alternatives, trade-offs and a recommendation. Wait for explicit approval before adopting choices that change component boundaries, public APIs, data semantics, concurrency, persistence or execution assumptions.
- For non-trivial work, follow this order: (1) propose the approach and agree it with the maintainer; (2) write the tests and get them reviewed and approved; (3) only then write production code to satisfy the approved tests.
- Keep changes small, focused and reviewable. Avoid unrelated cleanup.
- Do not commit, push, merge, delete branches, rewrite history or change repository settings unless explicitly asked.
- Do not claim a command, test, benchmark or review passed unless it was actually run and its result inspected.
- Do not invent benchmark results, research findings, data provenance, citations or project status.
- Report assumptions, limitations, failures and incomplete work plainly.

## Engineering principles

1. Correctness before performance; simplicity before cleverness.
2. Prefer explicit contracts, narrow interfaces and composition over unnecessary abstraction or inheritance.
3. Use RAII and make ownership, lifetime and error handling clear.
4. Avoid premature lock-free programming, custom allocators, SIMD and hand-written memory management. Establish a correct baseline, profile it, then optimise measured bottlenecks.
5. Keep the core C++ engine independent of Python and research-library concerns. Python bindings are an adapter at a deliberate boundary.
6. Keep market-data parsing, event normalisation, replay, order-book state, execution simulation, strategy interfaces and research analysis separate responsibilities.
7. Treat determinism and reproducibility as first-class requirements.
8. Record cross-cutting architectural choices in an ADR under `docs/decisions/`; capture per-feature design in a single lean doc under `docs/design/`.
9. Use names and comments to explain intent. A comment is justified only to flag non-obvious reasoning, an invariant or constraint, or a spec/external reference a reviewer should know—never to narrate code or restate a name.
10. Do not add a dependency without explaining why it is needed and what maintenance or build cost it introduces.

## C++ and data conventions

- Target C++23 (adopted in ADR-0002). Use the repository's configured compiler and build presets; do not silently raise the language standard further.
- Follow `.clang-format` and the project's `.clang-tidy` configuration when present. Do not invent conflicting local styles.
- Prefer standard-library facilities and value semantics where appropriate.
- Avoid owning raw pointers. Make ownership and borrowing visible in APIs.
- Use fixed-width integer types where representation matters.
- Represent prices and quantities in integer ticks/lots when the feed and instrument definitions permit it. Document conversions and rounding; do not use binary floating point for exact order-book price/quantity identity.
- Distinguish exchange timestamps, receive timestamps and local replay/decision time. Never conflate clock domains.
- Validate input lengths, message types, sequence numbers and numeric ranges at trust boundaries.
- Handle malformed or unsupported data deliberately; do not silently reinterpret it.
- Do not assume exchange messages are well-formed merely because a sample dataset is.

## Market simulation and quantitative-research rules

- The simulator must not expose future events or future-derived features to a strategy decision.
- Define the event ordering and decision-time semantics explicitly, including equal timestamps and sequence numbers.
- Keep data ingestion, feature computation, signal generation, order decisions and fill simulation distinguishable.
- Clearly separate observed market events from simulated strategy orders and fills.
- State every execution assumption: queue priority, hidden liquidity, partial fills, fees/rebates, latency, market impact and order-cancellation behaviour.
- Do not imply that replaying historical market data perfectly reproduces the counterfactual market after our hypothetical order is submitted. Discuss market impact and other participants' reactions as model limitations.
- Use chronological train/validation/test splits. Guard against look-ahead bias, leakage, survivorship bias and parameter-selection leakage.
- Compare against simple, meaningful baselines. Include transaction costs and sensitivity analysis before making profitability claims.
- Report uncertainty and failure cases, not only the best-performing result.
- Keep research experiments reproducible: record dataset identity/version, instrument, date range, configuration, code revision, random seed and evaluation methodology.

## Testing and verification

- Define expected behaviour and acceptance criteria before implementation.
- Test-first: for non-trivial behaviour, write the tests and get them reviewed and approved BEFORE writing the production code they cover. Do not implement first and back-fill tests.
- Test code is the exception to the minimal-comment rule: label each test with a short comment stating its intent (the behaviour/contract it checks), and structure bodies with `// arrange`, `// act`, `// assert` markers where they apply.
- Never weaken, delete or alter an approved test merely to make an implementation pass. Explain the issue and ask for review if a test appears incorrect.
- Every bug fix should include a regression test where practical.
- Test boundaries, invalid inputs, error paths, invariants and deterministic behaviour—not only happy paths.
- Use unit tests for local behaviour, integration tests for component contracts and end-to-end tests for representative workflows.
- Run the smallest relevant test set during development, then the required broader suite before declaring work complete.
- Use sanitizers and static analysis where configured. Do not claim ThreadSanitizer or other checks are clean unless they were run.
- Keep performance benchmarks separate from correctness tests. Benchmark Release builds, document the machine/compiler/build configuration and avoid drawing conclusions from noisy runs.

## Python and binding conventions

- Python is for research, orchestration, analysis and strategy experimentation; the core event-processing and book logic belongs in C++ unless an approved design says otherwise.
- Keep the Python API small, typed and documented.
- Be explicit about object lifetime, copying, ownership and GIL behaviour at the pybind11 boundary.
- Do not call into Python for every low-level market event by default. Prefer deliberate decision points, batches or callbacks whose overhead has been measured.
- Use NumPy/Polars/Pandas only where they add clear value; avoid unnecessary conversions and copies.

## Performance work

- Establish a correct baseline before optimisation.
- State the target workload and metric before benchmarking: throughput, P50/P99 latency, memory use, allocation count or another defined measure.
- Benchmark the component in isolation and in a representative end-to-end path where useful.
- Profile before optimising. Explain the evidence for the bottleneck.
- Preserve a correctness test for every optimisation-sensitive invariant.
- Report raw measurements and methodology. Never turn a single noisy run into a performance claim.

## Git and change management

- Use focused feature branches and small, logically grouped commits when asked to commit.
- Do not work directly on `main` unless explicitly instructed.
- Do not modify generated files or vendored dependencies without a clear reason.
- Before a change is considered complete, inspect the final diff for unrelated edits, debug code, secrets, temporary files and accidental API changes.

## Required completion report

At the end of each implementation task, report:

1. What changed and why.
2. Files changed.
3. Relevant design decisions and assumptions.
4. Tests added or changed.
5. Exact commands run and their outcomes.
6. Static-analysis, formatting and sanitizer results, if run.
7. Benchmark results and methodology, if applicable.
8. Known limitations, unresolved questions and recommended next step.

Do not mark work complete if required checks were not run or failed. State the remaining work instead.

## Documentation and personal engineering journal

- Prefer few, short, human-readable docs over exhaustive ones: lead with the general approach and mechanisms, add detail only where it earns its place. Do not accumulate large, low-signal documents.
- Capture each feature's design in a single lean doc under `docs/design/` (general approach first, then key decisions and the important details).
- Reserve `docs/decisions/` ADRs for cross-cutting / project-wide decisions (e.g. build system, language standard); feature-level decisions live in that feature's design doc.
- Keep `docs/architecture.md` aligned with approved architecture, not speculative plans.
- Maintain `docs/engineering-journal.md` as a human-owned learning record. Claude may draft a proposed entry from work completed, but must label it as a draft and must not invent personal reflections or claim the human learned something they have not confirmed.
- Journal entries should record the decision, alternatives, evidence, mistakes, trade-offs and what the maintainer can personally explain in an interview.

## Subagent usage

- Use the systems architect for read-only design exploration and trade-off analysis.
- Use the test engineer to design and implement tests first; it must not change production code. Tests are reviewed and approved before production code is written.
- Use the C++ engineer for scoped implementation against an approved design and approved tests; it must not begin before those tests exist and are approved.
- Use the reviewer for independent, read-only review of the diff against the spec and tests.
- Use the quant researcher for data/methodology review and research critique, not for unverified claims of profitability.
- One agent owns production implementation for a given feature at a time. Avoid parallel edits to the same files.
- Treat subagent output as advice that requires verification. The human maintainer approves important decisions and merges.

## First-session instruction

When starting in a new or empty repository, first inspect the repository and report what exists. Then help the maintainer refine the project vision, initial architecture and first milestone. Do not create the entire codebase or begin implementation until the maintainer approves the initial decisions.
