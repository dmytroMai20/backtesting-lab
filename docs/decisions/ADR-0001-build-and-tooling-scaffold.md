# ADR-0001: Build system and development tooling scaffold

- **Status:** Accepted
- **Date:** 2026-12-27
- **Decision owner:** [Human maintainer]
- **Related specs/issues:** docs/specs/milestone-0-scaffolding.md
- **Superseded in part:** the C++20 language-standard choice is superseded by ADR-0002 (adopt C++23); all other decisions here stand.

## Context

The repository currently contains governance documents, agent definitions and templates
but no build system, compiler configuration, formatter, static-analysis config, test
framework or source/test layout. Almost every agent definition and `CLAUDE.md` already
assume these exist ("the configured C++20 toolchain", "the repository's formatter",
"benchmark Release builds", "run sanitizers where configured").

Milestone 0 establishes that foundation. The goal is **not** to implement engine
components, but to make the toolchain real, reproducible and verifiable end-to-end, so
that later feature work has a correct baseline to build, test, format, lint, sanitize and
benchmark against.

Constraints and requirements that shape this decision:

- Target C++20 (per `CLAUDE.md`); do not silently raise the standard.
- Primary development is on macOS (Apple Silicon, Darwin). Determinism and reproducibility
  are first-class requirements, which favours pinned dependencies and explicit toolchains.
- Keep the C++ core independent of Python; Python/pybind11 is a deferred, deliberate
  boundary (not part of milestone 0).
- Minimise dependencies and their maintenance/build cost; each must be justified.
- Keep the first increment small and reviewable.

## Decision drivers

- Reproducibility and determinism (pinned toolchain and dependencies).
- Simplicity and low maintenance cost; minimal dependency surface.
- Correctness tooling available from day one (sanitizers, static analysis).
- Interview-defensibility and wide familiarity of the chosen tools.
- Good future fit for a pybind11 Python boundary without committing to it now.
- Cross-platform CI feasibility (macOS primary, Linux in CI) even though CI is deferred.

## Options considered

### D1. Build system

#### Option A — CMake (>= 3.24) with CMakePresets.json  **(chosen)**
- Description: Standard CMake with a committed `CMakePresets.json` defining configure/build
  presets (debug, release, asan+ubsan, tsan). Compiler and flags pinned per preset.
- Presets are structured as a common hidden base plus **platform-specific** presets so the
  macOS dev environment (keg-only Homebrew LLVM, pinned by absolute path) and Linux CI
  (system GCC/Clang) are both reproducible from the same file. Expected preset names:
  `dev-macos` (Homebrew LLVM), `ci-linux-clang`, `ci-linux-gcc`, plus `asan-ubsan`, `tsan`
  and `release` variants.
- Advantages: De facto C++ standard; best IDE/editor and clang-tidy integration; pybind11
  is first-class via CMake; presets give reproducible, named configurations.
- Disadvantages/risks: CMake syntax verbosity; easy to write non-reproducible CMake if
  undisciplined (mitigated by presets and review).

#### Option B — Meson
- Advantages: Cleaner syntax, fast, good defaults.
- Disadvantages/risks: Smaller ecosystem; pybind11 integration less idiomatic; fewer
  engineers familiar with it; another toolchain (Python/ninja) to pin.

#### Option C — Bazel
- Advantages: Hermetic, highly reproducible builds — attractive for determinism.
- Disadvantages/risks: Heavy; steep learning curve; overkill for a single-repo engine;
  high maintenance cost. Not justified at this stage.

**Recommendation: Option A (CMake + presets).**

### D2. Dependency management

#### Option A — CMake FetchContent with pinned git tags/hashes  **(chosen)**
- Description: Fetch the few needed dependencies (test framework now; benchmark lib and
  pybind11 later) via FetchContent, pinned to exact tags/commit hashes.
- Advantages: No extra tooling; dependencies pinned for reproducibility; trivial for a
  small dependency set.
- Disadvantages/risks: Rebuilds dependencies from source; no binary caching; scales poorly
  if the dependency count grows large.

#### Option B — vcpkg (manifest mode)
- Advantages: Manifest + lockfile reproducibility; binary caching; large catalogue.
- Disadvantages/risks: Extra toolchain to install/pin; heavier onboarding; more than the
  current ~1–3 dependencies justify.

#### Option C — Conan
- Advantages: Powerful, good for larger dependency graphs and binary reuse.
- Disadvantages/risks: Most operational overhead of the three; not warranted yet.

**Recommendation: Option A (FetchContent, pinned).** Revisit vcpkg if the dependency count
grows beyond a handful.

### D3. Test framework

#### Option A — GoogleTest + GoogleMock  **(chosen)**
- Advantages: Mature, widely known (interview-defensible), death tests for abort/assert
  paths, good tooling and output; integrates cleanly with CTest.
- Disadvantages/risks: Heavier compile times than header-only alternatives.

#### Option B — Catch2 v3
- Advantages: Expressive assertions, BDD style, good diagnostics.
- Disadvantages/risks: Slower compiles than doctest; no built-in mocking.

#### Option C — doctest
- Advantages: Fastest compile, minimal footprint.
- Disadvantages/risks: Smaller feature set; no mocking; less common in production shops.

**Recommendation: Option A (GoogleTest).** doctest is a reasonable alternative if compile
time becomes a measured pain point.

### D4. Primary compiler / toolchain  **(chosen)**

- Decision: **Homebrew LLVM Clang** is the primary macOS compiler (not Apple Clang, which
  lags on some C++20 library features and is tied to Xcode). Confirmed installed:
  Homebrew Clang **23.1.8** at `/opt/homebrew/opt/llvm`. The installation is **keg-only**,
  so `clang`/`clang-format`/`clang-tidy` are not on `PATH`; the dev preset and tooling
  invocations pin absolute keg paths (`/opt/homebrew/opt/llvm/bin/...`).
- Portability floor: keep the code building under GCC >= 12 and upstream Clang >= 17 so
  Linux CI can build with both. Record exact compiler versions in build/benchmark reports.

### D5. Formatting and static analysis

- `.clang-format`: recommend an **LLVM base style** with a committed, explicit config
  (column limit, pointer alignment, include ordering). This also fixes naming/layout
  conventions the agents currently assume exist. Base style is yours to pick; LLVM or
  Google are both defensible.
- `.clang-tidy`: recommend enabling `bugprone-*`, selected `cppcoreguidelines-*`,
  `performance-*`, selected `modernize-*`, selected `readability-*`. Start with
  warnings (not build-breaking) until the baseline is clean, then tighten. Document which
  checks are intentionally disabled and why.

### D6. Sanitizers

- Provide dedicated presets: **ASan+UBSan** combined (Debug), and **TSan** separately
  (ASan and TSan are mutually incompatible and must be different build configs). Benchmarks
  are Release-only and never run under sanitizers.

### D7. Continuous integration

- Decision (maintainer, 2026-12-27): **include CI in milestone 0** rather than deferring.
  Add a GitHub Actions workflow that builds and tests on Linux with **both GCC and Clang**
  and runs a `clang-format` check, using the `ci-linux-*` presets. The workflow is
  committed now; it will only execute once the repository is pushed to a remote (git
  initialisation and remote setup remain a maintainer-owned manual step). Running the
  sanitizer presets in CI may be added in the same workflow or a follow-up.

## Decision

Accepted stack (maintainer, 2026-12-27):

- D1: CMake (>= 3.24) with `CMakePresets.json`, common base + platform-specific presets.
- D2: FetchContent with pinned tags/hashes.
- D3: GoogleTest.
- D4: Homebrew LLVM Clang 23.1.8 (keg-only, pinned by absolute path); portable to
  GCC >= 12 / upstream Clang >= 17.
- D5: `.clang-format` on an **LLVM base style**; scoped `.clang-tidy`, warnings-first.
- D6: ASan+UBSan preset and a separate TSan preset; release preset for benchmarks.
- D7: GitHub Actions CI on Linux (GCC + Clang) + format check, committed in milestone 0.
- Naming/layout: project `backtesting-engine`; library target `backtesting_engine`;
  C++ namespace and include root **`bt`** (`include/bt/...`, `namespace bt`); source layout
  is `src/` (engine library) + `apps/` (executables), with `include/bt/`, `tests/`,
  `benchmarks/`.

## Rationale

The recommended stack is the simplest, most widely understood option that satisfies
reproducibility and correctness-tooling requirements without adding toolchains the current
dependency count does not justify. It keeps a clean path to a future pybind11 boundary
(CMake) and to Linux CI, while letting us establish a correct, measurable baseline before
any optimisation or component implementation.

## Consequences

- Positive: Reproducible, named build configurations; sanitizers and static analysis from
  day one; low dependency/toolchain surface; familiar tools.
- Negative / trade-offs: FetchContent rebuilds dependencies from source (slower cold
  builds, no binary cache); CMake verbosity; GoogleTest compile cost.
- Follow-up work: Revisit dependency manager if dependency count grows; add Linux CI; add
  Google Benchmark when there is something to benchmark; introduce the pybind11 boundary
  under a separate ADR when Python work begins.

## Verification

Milestone 0 is verified by the acceptance criteria in
`docs/specs/milestone-0-scaffolding.md`: a trivial library + test must configure, build,
run green under CTest, format cleanly, pass clang-tidy at the agreed level, and build and
run clean under the ASan+UBSan and TSan presets — with exact commands and outputs recorded.

## Open questions

All milestone-0 open questions are resolved (see Decision, D1–D7 and naming/layout).
Remaining items are intentionally deferred to later milestones:

- Whether to add sanitizer presets to the CI matrix now or in a follow-up.
- Revisiting the dependency manager (vcpkg) if the dependency count grows.
- Introducing the pybind11 / Python boundary under a separate ADR when Python work begins.
