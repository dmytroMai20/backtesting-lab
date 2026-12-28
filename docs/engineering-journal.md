# Microstructure Lab — Personal Engineering Journal

This is a human-owned record of the engineering and research work. Use it to capture decisions, evidence, mistakes and lessons while they are fresh. The goal is not to create a polished project diary; it is to preserve the reasoning you will want to remember and be able to explain in a technical interview.

Claude may draft an entry from completed work, but entries must be marked **Draft — needs my review** until personally checked. Do not let an agent invent personal reflections, claim that you understand something, or turn an unverified suggestion into a decision.

## How to use this journal

- Add an entry after a meaningful design decision, implementation milestone, debugging session, benchmark or research experiment—not necessarily every day.
- Write in your own words. Be specific about what you chose and why.
- Record rejected alternatives and what evidence changed your mind.
- Separate measured results from estimates and hypotheses.
- Note mistakes and failed approaches. These are often the most useful lessons.
- Link to the relevant commit, issue, spec, ADR, benchmark or experiment.
- At the end of each milestone, write a short retrospective and identify what you could comfortably explain on a whiteboard.

---

## Entry template

### YYYY-MM-DD — [Feature / decision / experiment]

**Status:** Draft — needs my review / Reviewed

**Context**  
What problem was I trying to solve? What was already in place?

**My decision**  
What did I choose? State the decision in one or two sentences.

**Alternatives considered**  
What other options did I consider? Why did I reject them?

**Reasoning and evidence**  
What requirements, measurements, tests, papers or debugging evidence informed the decision? Separate facts from assumptions.

**Implementation details**  
What did I actually build or change? Link relevant files, PRs or commits.

**What went wrong / what surprised me**  
Record bugs, failed approaches, incorrect assumptions, confusing behaviour or results that contradicted expectations.

**Trade-offs and limitations**  
What did this design make easier or harder? What does it not solve?

**Verification**  
Which tests, sanitizers, benchmarks or research checks did I run? Include exact commands/configuration and link results. Do not record a check as passed unless it was run.

**What I learned**  
What do I now understand better? Write this personally; do not copy an agent's explanation without checking it.

**Can I explain this in an interview?**  
- Problem and constraints:
- Alternatives:
- Why this design:
- Failure modes:
- Evidence that it works:
- What I would change next time:

**Follow-up**  
What remains to investigate or improve?

**References**  
Commits, issues, ADRs, specs, papers, datasets, benchmark output.

---

## Milestone retrospective template

### Milestone [N] — [Name] — YYYY-MM-DD

- What was the intended outcome?
- What was completed, and what was deferred?
- What were the most consequential design decisions?
- Which assumptions turned out to be wrong?
- What did tests and benchmarks actually establish?
- What technical debt was introduced, and why?
- What would I redesign with what I know now?
- What are the three most important things I can now explain without AI assistance?
- What is the next smallest verifiable milestone?

---

## Journal index

Add newest entries below this index, or maintain links here as the journal grows.

- 2026-12-28 — Milestone 0: build and tooling scaffold (Draft — needs my review)

---

### 2026-12-28 — Milestone 0: build and tooling scaffold

**Status:** Draft — needs my review

**What & why:** Built the project foundation — CMake + presets, GoogleTest, clang-format/tidy,
ASan+UBSan and TSan presets, Linux CI. Key picks: CMake (ecosystem + pybind11 fit),
FetchContent (one dependency, no extra tooling), Homebrew LLVM Clang (Apple Clang lags on
C++20). Full rationale in ADR-0001.

**Gotchas worth remembering:** Homebrew LLVM is keg-only (tools off PATH → presets pin
absolute paths); clangd needs a `.clangd` pointing at the build dir; GoogleTest's CMake
declares `C`, so a C compiler is detected even in a CXX-only project; clang-format output is
version-sensitive, so CI pins the exact version.

**What I learned / would do differently:** _(to complete personally)_

