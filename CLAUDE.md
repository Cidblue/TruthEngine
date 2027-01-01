# TruthEngine — Operator Quick-Start

**Purpose:** One-page reference for how to run the TruthEngine project. For full detail, see `docs/OPERATIONS.md`, `docs/TruthEngine_Manifest.md`, and `docs/TruthEngine_Design.md`.

## Build

```bat
d:\C\Dev\TruthEngine> build.bat
```

Produces: `bin_truth_bench.exe`, `bin_truth_engine_test.exe`, `bin_truth_verify.exe`, `bin_sem_synonymy_test.exe`

Or compile individually:
```bat
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_bench.exe src\truth_bench.c src\truth_engine.c -lm
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_engine_test.exe src\truth_engine_test.c src\truth_engine.c src\sem_synonymy.c -lm
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src\truth_verify.c src\truth_engine.c src\sem_synonymy.c -lm
gcc -O2 -Wall -Wextra -Iinclude -o bin_sem_synonymy_test.exe src\sem_synonymy_test.c src\sem_synonymy.c -lm
```

## Session Start (Loop A)

Before starting work:

1. **Activate Skill 9** — Read `skills/09_self_audit_and_known_unknowns.md` as continuous background process.
2. **Activate Skill 14** — Read `skills/14_token-saver-SKILL.md` as continuous background process.
3. **Activate Skill 19** — Re-derive 1-2 most load-bearing claims from their artifacts (not handoff summary).
4. **Activate Skill 20** — Sweep session work for uncaptured outpoints; append to `docs/memory/outpoint_exemplars.md`.
5. **Verify build** — `build.bat` produces all four binaries without errors.
6. **Verify engine tests** — `bin_truth_engine_test.exe` passes (target: 372/372).

## Which Pipeline When

| You have… | Use pipeline | Command |
|-----------|-------------|---------|
| Structured records (CSV/JSON) to audit | Direct Ingestion | `python tools/truth_ingest.py input.csv output.tl` |
| Free text to audit | Template Ingestion | `python tools/truth_extract_template.py text.txt template.txt` → fill → `python tools/truth_extract_validate.py template_filled.txt output.tl` |
| Test engine detection rates | Synthetic Benchmark | `bin_truth_bench.exe` |
| FEVER claims to verify | FEVER | `python tools/truth_fever.py download && ... && bin_truth_verify.exe manifest.tsv ...` |
| HalluMix claims to verify | HalluMix | `python tools/truth_hallumix.py download && ... && bin_truth_verify.exe --binary manifest.tsv ...` |
| Claims across 2+ documents | Cross-Document | See `docs/OPERATIONS.md` Quick Reference |

## Key Files

| File | Purpose |
|------|---------|
| `AGENTS.md` | Root manifest: purpose, folder layout, build, dependency contract, session start requirements |
| `docs/memory/Ideal_Scene.md` | 12-point Ideal Scene for the project (self-auditing structural truth auditor) |
| `docs/memory/outpoint_exemplars.md` | Append-only outpoint case corpus (Skill 20); re-derivable wrongness for each case |
| `docs/OPERATIONS.md` | Single operator map: all harnesses, loops, graphs, pipelines |
| `evals/current/TruthEngine_Program.md` | Canonical program record: targets, status, authoritative stats |
| `skills/AGENTS.md` | Data Series skills 01–23 index |
| `skills/23_checklist_program.md` | Skill 23: turn approved plans into updated checklists |
| `resources/data/DataSeries(mostly cleaned).txt` | Canonical Data Series source — never altered |
| `resources/data/lexicon.tl` | Word-level lexicon (lemmas, classes, frames, slots, prepositions, hypernyms) |

## Dependency Contract

- Layer 2 includes ONLY: `tl_lang.h`, `tensor_logic.h`, C stdlib.
- Layer 3 communicates with Layer 2 ONLY via `.tl`/CSV/JSON files.
- Layer 1 includes nothing from Layers 2–3.
- No violation — this rule makes the minimized standalone folder move mechanical.

## Outpoint-First Classification Flow

Ingested data goes through outpoint detectors FIRST — all of them, on the data's own content. Outpoint findings ARE the high-resolution classification. Benchmark labels are evaluation data only — never pre-organize data, feed detectors as inputs, or steer detection in production.

## Standing Rules

- Build a system that REASONS correctly to right answers — never tune detectors until benchmark labels come out right.
- Nothing is "structurally impossible" — say "not yet producible" and identify the path.
- Detectors decline honestly when prerequisite structures are absent; document the decline as data.

## Version

**Date:** 2026-12-03 | **Status:** Living document — update as the project evolves.
