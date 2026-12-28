# Feature Specification: Milestone 0 — Build and tooling scaffold

- **Status:** Implemented
- **Owner:** [Human maintainer]
- **Milestone:** 0 (Foundation)
- **Related ADRs/issues:** docs/decisions/ADR-0001-build-and-tooling-scaffold.md

## 1. Problem and motivation

The repository has governance docs and agent definitions but no build system, toolchain,
formatter, static-analysis config, test framework or source/test layout. Agents and
`CLAUDE.md` already assume these exist. Milestone 0 creates a real, reproducible,
end-to-end-verifiable foundation so later feature work has a correct baseline to build,
test, format, lint, sanitize and benchmark against.

This milestone deliberately implements **no engine behaviour**. Its product is the
toolchain and project skeleton, proven by a trivial component that exercises every part of
the pipeline.

## 2. Scope

### In scope

- Top-level CMake build with `CMakePresets.json` (configure/build presets).
- Pinned dependency acquisition for the test framework.
- `.clang-format` and `.clang-tidy` configurations.
- Sanitizer build presets (ASan+UBSan; TSan).
- CMake presets structured as a common base plus platform-specific presets
  (`dev-macos` pinning the keg Homebrew LLVM; `ci-linux-clang`, `ci-linux-gcc` using
  system compilers).
- A GitHub Actions CI workflow building and testing on Linux with both GCC and Clang and
  running a `clang-format` check (committed now; runs once the repo is pushed).
- Directory layout for sources, public headers, tests, benchmarks, docs.
- A trivial placeholder library target and one trivial test that exercise the full
  pipeline (configure → build → test → format → tidy → sanitize).
- `docs/architecture.md` stub (clearly marked: approved architecture only; near-empty).
- `.gitignore` and `.editorconfig`.
- Testing/verification conventions (see §3): approved-test marking and
  benchmark/sanitizer ownership.

### Out of scope

- Any engine components (feed parsing, normalisation, replay, order book, execution,
  strategy interface). These come in later milestones with their own specs.
- Python / pybind11 bindings and any research-library code. A scoped research/Python
  engineer agent and heavy maintainer involvement are planned for a **future** milestone,
  not this one.
- Google Benchmark adoption (deferred until there is something to benchmark; the
  `benchmarks/` directory may be created empty with a placeholder).
- `git init` and remote setup — performed manually by the maintainer after basic
  scaffolding exists (account selection is a maintainer concern).

## 3. Terminology and semantics

- **Preset**: a named CMake configure/build configuration in `CMakePresets.json` pinning
  compiler, standard and flags for reproducibility.
- **Approved test**: a test whose expected behaviour has been accepted as a contract.
  Convention (resolves review finding #3): a test file is "approved" when the governing
  spec is `Status: Approved` and names the test file or acceptance criteria it satisfies;
  the test carries a short header comment referencing that spec and AC id(s). Until then
  tests are "draft" and may be revised freely. Milestone 0's own trivial test is a
  toolchain smoke test, not a behavioural contract.
- **Sanitizer/benchmark ownership** (resolves review finding #4): the Bash-capable agents
  (`cpp-engineer`, `test-engineer`) produce sanitizer and benchmark *evidence* by running
  the relevant presets and recording exact commands/output. The read-only `cpp-reviewer`
  verifies the methodology and reported output; it does not re-run them. No check may be
  reported as passing unless it was actually run.

## 4. Functional requirements

- FR-1: `cmake --preset <debug>` configures the project with the pinned C++20 toolchain and
  no errors.
- FR-2: `cmake --build --preset <debug>` builds the placeholder library and its test with
  zero warnings at the agreed warning level.
- FR-3: `ctest --preset <debug>` discovers and runs the trivial test, which passes.
- FR-4: `clang-format` reports no diffs on all tracked C++ sources (format check is clean).
- FR-5: `clang-tidy` runs over the tracked sources and reports no findings above the agreed
  severity threshold.
- FR-6: An ASan+UBSan preset builds and runs the test with no sanitizer errors.
- FR-7: A TSan preset builds and runs the test with no sanitizer errors.
- FR-8: A release preset configures and builds cleanly (used later for benchmarks).

## 5. Interfaces and contracts

- The placeholder library exposes a single trivial, side-effect-free function (e.g. a
  version/identity function) used only to prove the toolchain. It defines no engine
  semantics and establishes no public API that later milestones must preserve.
- Public headers live under `include/bt/...` in C++ namespace `bt`. The project is
  `backtesting-engine`; the library target is `backtesting_engine`.

## 6. Non-functional requirements

- Correctness: the trivial test must genuinely execute (distinguish "compiled" from "ran").
- Determinism / reproducibility: builds are driven by committed presets with pinned
  compiler, standard, flags and pinned dependency tags/hashes. Build and test reports
  record exact tool versions.
- Performance target and workload: none in milestone 0. No numeric targets are invented.
- Memory/resource constraints: none beyond clean sanitizer runs.
- Portability: code should build under the primary Clang toolchain and remain portable to
  GCC >= 12 for future Linux CI (not verified here unless Linux CI is approved).
- Observability: not applicable at this stage.

## 7. Edge cases and failure behaviour

- Missing/incorrect compiler version: configure must fail loudly with a clear message, not
  silently fall back to a different standard or compiler.
- ASan and TSan must be separate presets (mutually incompatible); building both into one
  configuration is a defect.
- A test that compiles but does not execute does not satisfy FR-3.

## 8. Testing and acceptance criteria

- AC-1 (FR-1..3): From a clean tree, the debug preset configures, builds warning-free and
  `ctest` runs the trivial test green. Evidence: exact commands and output.
- AC-2 (FR-4,5): `clang-format` check is clean and `clang-tidy` reports nothing above the
  agreed threshold. Evidence: exact commands and output.
- AC-3 (FR-6,7): ASan+UBSan and TSan presets each build and run the test with no sanitizer
  diagnostics. Evidence: exact commands and output, including tool versions.
- AC-4 (FR-8): The release preset configures and builds cleanly.
- AC-5: `docs/architecture.md` stub, `.gitignore` and `.editorconfig` exist and are
  consistent with the chosen layout.
- AC-6: A GitHub Actions workflow exists that builds and tests on Linux with GCC and Clang
  and runs a `clang-format` check. (Execution is verified after the maintainer pushes the
  repo to a remote; milestone 0 requires the committed, well-formed workflow.)

Milestone 0 is complete only when AC-1..AC-6 are met with recorded evidence. Per
`CLAUDE.md`, no check is reported as passing unless it was actually run and inspected.

## 9. Design constraints and decisions required

All decisions are resolved and approved in ADR-0001 (Accepted, 2026-12-27):

- D1 CMake + presets; D2 FetchContent (pinned); D3 GoogleTest; D4 Homebrew LLVM Clang
  23.1.8 (keg-only, pinned by absolute path), portable to GCC >= 12; D5 LLVM-base
  clang-format + scoped warnings-first clang-tidy; D6 ASan+UBSan and TSan presets;
  D7 GitHub Actions CI (Linux, GCC + Clang, format check).
- Source layout: `src/` (engine library) + `apps/` (executables), `include/bt/`, `tests/`,
  `benchmarks/`.
- Project `backtesting-engine`; library target `backtesting_engine`; namespace/include
  root `bt`.

## 10. Risks and limitations

- This milestone guarantees only that the toolchain works; it establishes no engine
  behaviour, performance characteristics or research validity.
- Sanitizer and format/tidy cleanliness are verified only on the maintainer's primary
  platform unless Linux CI is added.
- FetchContent cold builds are slower and have no binary cache (accepted trade-off).

## 11. Implementation plan

Small, independently verifiable steps (each gated on the prior one and reviewable):

1. Agree ADR-0001 decisions and this spec (no code). — done.
2. Create directory layout + `.gitignore`, `.editorconfig`, `docs/architecture.md` stub.
3. Add top-level CMake + `CMakePresets.json` (`dev-macos` preset) + placeholder library.
4. Add test framework via pinned FetchContent + the trivial smoke test; verify AC-1.
5. Add `.clang-format` + `.clang-tidy`; verify AC-2.
6. Add ASan+UBSan and TSan presets + release preset + `ci-linux-*` presets;
   verify AC-3, AC-4.
7. Add the GitHub Actions CI workflow (`ci-linux-gcc`/`ci-linux-clang` + format check);
   verify AC-6 structurally.
8. Record completion evidence; maintainer performs `git init`, remote setup and initial
   commit, then confirms CI executes on the remote.

This section is a plan, not permission to implement all steps at once. Each step is a
separate, reviewable change owned by one implementation agent at a time.

## 12. Completion evidence

Done and on `main`. Decisions and rationale live in ADR-0001.

Build and test:

    cmake --preset dev-macos && cmake --build --preset dev-macos && ctest --preset dev-macos

Other presets: `asan-ubsan`, `tsan` (sanitizers), `release`, and `ci-linux-*` (used by CI).
