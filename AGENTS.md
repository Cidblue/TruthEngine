# TruthEngine — Standalone Project (DOX)

## DOX Framework

- DOX is a highly performant AGENTS.md hierarchy installed here
- Agent must follow DOX instructions across any edits

### Core Contract

- AGENTS.md files are binding work contracts for their subtrees
- Work products, source materials, instructions, records, assets, and durable docs must stay understandable from the nearest applicable AGENTS.md plus every parent AGENTS.md above it

### Read Before Editing

1. Read the root AGENTS.md
2. Identify every file or folder you expect to touch
3. Walk from the repository root to each target path
4. Read every AGENTS.md found along each route
5. If a parent AGENTS.md lists a child AGENTS.md whose scope contains the path, read that child and continue from there
6. Use the nearest AGENTS.md as the local contract and parent docs for repo-wide rules
7. If docs conflict, the closer doc controls local work details, but no child doc may weaken DOX

Do not rely on memory. Re-read the applicable DOX chain in the current session before editing.

### Update After Editing

Every meaningful change requires a DOX pass before the task is done.

Update the closest owning AGENTS.md when a change affects:
- purpose, scope, ownership, or responsibilities
- durable structure, contracts, workflows, or operating rules
- required inputs, outputs, permissions, constraints, side effects, or artifacts
- user preferences about behavior, communication, process, organization, or quality
- AGENTS.md creation, deletion, move, rename, or index contents

Update parent docs when parent-level structure, ownership, workflow, or child index changes. Update child docs when parent changes alter local rules. Remove stale or contradictory text immediately. Small edits that do not change behavior or contracts may leave docs unchanged, but the DOX pass still must happen.

### Hierarchy

- Root AGENTS.md is the DOX rail: project-wide instructions, global preferences, durable workflow rules, and the top-level Child DOX Index
- Child AGENTS.md files own domain-specific instructions and their own Child DOX Index
- Each parent explains what its direct children cover and what stays owned by the parent
- The closer a doc is to the work, the more specific and practical it must be

### Child Doc Shape

- Create a child AGENTS.md when a folder becomes a durable boundary with its own purpose, rules, responsibilities, workflow, materials, or quality standards
- Work Guidance must reflect the current standards of the project or user instructions; if there are no specific standards or instructions yet, leave it empty
- Verification must reflect an existing check; if no verification framework exists yet, leave it empty and update it when one exists

Default section order:
- Purpose
- Ownership
- Local Contracts
- Work Guidance
- Verification
- Child DOX Index

### Style

- Keep docs concise, current, and operational
- Document stable contracts, not diary entries
- Put broad rules in parent docs and concrete details in child docs
- Prefer direct bullets with explicit names
- Do not duplicate rules across many files unless each scope needs a local version
- Delete stale notes instead of explaining history
- Trim obvious statements, repeated rules, misplaced detail, and warnings for risks that no longer exist

### Closeout

1. Re-check changed paths against the DOX chain
2. Update nearest owning docs and any affected parents or children
3. Refresh every affected Child DOX Index
4. Remove stale or contradictory text
5. Run existing verification when relevant
6. Report any docs intentionally left unchanged and why

### User Preferences

When the user requests a durable behavior change, record it here or in the relevant child AGENTS.md

**Date:** 2026-11-30  
**Created:** 2026-11-30 (standalone copy from D:\C++\Dev\HoloVecSumMem)  
**Revised:** 2026-12-05 (DOX framework installed)

The Truth Engine is a structural truth auditor built on the Tensor Logic (TL) framework. It applies Data Series outpoint detection over ingested knowledge bases (.tl files) to derive SUPPORTS/REFUTES/UNKNOWN verdicts per claim, entirely label-free.

This folder is the standalone, minimized copy of the Truth Engine from `d:\C++\Dev\HoloVecSumMem`. It contains only the files required by `docs/TruthEngine_Manifest.md`.

## Core Source Document

`resources/data/DataSeries(mostly cleaned).txt` — The Data Series source text (HCO Policy Letter of 26 April 1970R, revised 15 March 1975). This is the comprehensive foundational document describing outpoints, pluspoints, sanity as the ability to recognize differences/similarities/identities, and the anatomy of thought. **It can never be altered.** Reference it when designing or reviewing outpoint detectors.

## Folder Layout
```
include/    Layer 1 + Layer 2 headers (tensor_logic.h, tl_lang.h, truth_engine.h, sem_synonymy.h)
src/        Layer 2 C sources (truth_engine.c, truth_verify.c, truth_engine_test.c, truth_bench.c, sem_synonymy.c, sem_synonymy_test.c, tl_lang_test.c)
tools/      Layer 3 Python tooling (truth_ingest.py, truth_extract_*.py, truth_fever.py, truth_hallumix.py, truth_grade_check.py, etc.)
docs/       Design docs (TruthEngine_Design.md, Truth_Algorithm_Feasibility.md, TruthEngine_Pipelines.md, TruthEngine_Outpoint_Pluspoint_Nuance.md, TruthEngine_Manifest.md)
evals/truth/ Program record + sem_synonymy_data.tsv training data
skills/     Project-only skills (ask-advisor.md); shared skills live in the Freebuff global skills list
resources/data/ Runtime assets — DataSeries(mostly cleaned).txt (canonical source document, never altered), lexicon.tl (word-level lexicon)
build.bat   Direct gcc build script (no premake needed)
```

## Build
Run `build.bat` from this folder:
```
d:\C\Dev\TruthEngine> build.bat
```
Produces: `bin_truth_bench.exe`, `bin_truth_engine_test.exe`, `bin_truth_verify.exe`, `bin_sem_synonymy_test.exe`

Or compile individually:
```
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src\truth_verify.c src\truth_engine.c src\sem_synonymy.c -lm
```
All four compile commands are in `build.bat`.
```bat
```

## Dependency Contract
- Layer 2 (`truth_engine.h`, `truth_*.c`, `sem_synonymy.h/c`) includes ONLY: `tl_lang.h`, `tensor_logic.h`, C stdlib.
- `sem_synonymy.h` includes ONLY C stdlib.
- Layer 3 (Python tools) communicates with Layer 2 ONLY via `.tl` / CSV / JSON files.
- Layer 1 includes nothing from Layers 2–3.

## Verification
- `bin_truth_engine_test.exe` — engine acceptance tests (target: 372/372; current run 2027-01-01; see `evals/current/TruthEngine_Program.md` for authoritative stats)
- `bin_truth_verify.exe` — claim verification runner (Target D); FEVER accuracy authoritative source: `evals/current/TruthEngine_Program.md` (single authoritative stats source; current receipt: FEVER 23/60 (38.33%), blind extraction, run 2026-12-31; 58/60 was the superseded label-aware baseline)
- `bin_sem_synonymy_test.exe` — semantic-synonymy service tests
- `python tools/doc_check.py` — doc-stat drift check: prints only current-state doc lines whose numbers disagree with the real sources; exit 0 = clean (use `--no-engine` to skip the slow engine test run)
- `python tools/test_atom_inputs.py` — persistent atom-input and Target 4 template regression tests

## Session Start Requirements

Before starting any work in a new session, the agent MUST:

1. **Activate Skill 9** — Read and apply the global skill `09-self-audit-and-known-unknowns` as a continuous background process during all work.

2. **Activate Skill 14** — Read and apply the global skill `14-token-saver` as a continuous background process during all work.

3. **Activate Skill 19 (adversarial re-derivation)** — Before building on the previous session’s conclusions, re-derive the 1-2 most load-bearing claims from their artifacts in fresh context.

4. **Activate Skill 20 (outpoint case capture)** — Sweep the session’s work for outpoints not yet captured as labeled cases and append them to `docs/memory/outpoint_exemplars.md`.

## TruthEngine Standing Rules

**Standing rule (Sep 2, 2026):** Build a system that REASONS correctly to right answers — never tune detectors until benchmark labels come out right. No detector is "done" because a benchmark label matches; each needs a story about WHAT it measured and WHY the signal means that. Do not declare anything "structurally impossible" — say "not yet producible" and identify the path.

**Outpoint case corpus (Sep 2, 2026):** Outpoints discovered in the project’s own work are future training data for the outpoint detectors — including structurally computable ones. Capture per Skill 20 into `docs/memory/outpoint_exemplars.md` (append-only; sufficiency bar = re-derivable wrongness).

**Outpoint-first classification flow (Sep 6, 2026):** Ingested data goes through the outpoint detectors FIRST — all of them, on the data’s own content. Outpoint findings ARE the high-resolution classification. Benchmark labels are EVALUATION data only — they must never pre-organize data, feed detectors as inputs, or steer detection in production.

**Verdict derivation is findings-first (Sep 20–21, 2026):** `truth_engine_derive_verdict_ex()` derives every verdict from the audit’s findings. Claim-side Falsehood / Contrary Facts / Omitted Data decide REFUTES/UNKNOWN when they fire; when detectors decline, the verdict rests on evidence geometry with the decline NAMED.

**Generated KBs are never hand-edited (standing rule, 2027-01-01):** `.tl` KB files are build outputs, not source files. Change the Layer 3 source (`extracted_claims.json`, a filled template, or an input CSV/JSON) or the emitter, then regenerate through the pipeline (`truth_fever.py emit`, `truth_hallumix.py emit`, `truth_ingest.py`, or `truth_extract_validate.py`). Never patch a `.tl` KB file directly, and never post-process emitted `.tl` text.

Data Series Skill 9 is active during all sessions as a continuous background process.

## Skills
All shared skills live in the Freebuff global skills list: the Data Series evaluation skills (01–23) and the language-agnostic engineering skills from https://www.aihero.dev/skills, organized into six groups with group-prefixed names (each detects the project language and applies its idioms). The local `skills/` folder holds only project-only skills — currently `ask-advisor.md`. Any new skill added to `skills/` is project-only by default. See `skills/AGENTS.md`.

## Original Location
Source of this copy: `d:\C++\Dev\HoloVecSumMem` (files copied, not moved — originals remain in place).

---

## Child DOX Index

| Child AGENTS.md | Scope | Owns |
|-----------------|-------|------|
| `include/AGENTS.md` | Layer 1 + Layer 2 header files | Tensor Logic framework + Truth Engine rule library headers; Layer 1/2/3 dependency contract for headers |
| `src/AGENTS.md` | Layer 2 C source files | truth_engine.c, truth_verify.c, truth_bench.c, test files; build and compilation rules |
| `tools/AGENTS.md` | Layer 3 Python tooling | truth_ingest.py, truth_fever.py, truth_hallumix.py, and other .py tools; .tl/CSV/JSON communication contract |
| `docs/AGENTS.md` | Design documentation | TruthEngine_Design.md, pipelines, manifest, nuance docs; architectural decisions |
| `evals/AGENTS.md` | Evaluation data and program record | TruthEngine_Program.md, bench results, sem_synonymy_data.tsv, label CSVs |
| `resources/data/AGENTS.md` | Runtime assets | DataSeries(mostly cleaned).txt (canonical, never altered); Harness-Loop-Graph-Essay.md; lexicon.tl (word-level lexicon, Target 2) |
| `skills/AGENTS.md` | Project-only skills folder | `ask-advisor.md`; states which skills are global and the project-only rule for new skills |
| `docs/memory/AGENTS.md` | Project memory manager | CURRENT_STATUS.md, Ideal_Scene.md, outpoint_exemplars.md, TruthEngine_Meta_Evaluation.md |
| `docs/agents/data-series-evaluator-agent/AGENTS.md` | Data Series Evaluator Agent operational home | agent.md, trigger.md, connections.md, instructions/, memory/, output/, skills/ |
| `archive/AGENTS.md` | Receipt storage | build-artifacts/, programs/ — superseded generated files and completed program checklists |