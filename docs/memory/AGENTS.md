# docs/memory/ — TruthEngine Project Memory

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01  

## Purpose

This directory is the TruthEngine project's **memory manager**. It holds the living documents that track the project's self-audit state, outpoint case corpus, Ideal Scene, and historical meta-evaluation. Every session should start by reading `CURRENT_STATUS.md` to know exactly where the project stands.

## Folder Contents

| File | Purpose | When to Read |
|------|---------|--------------|
| `CURRENT_STATUS.md` | Single source of truth — what's complete, what's open, whether a new program can be started | **Every session start** |
| `outpoint_exemplars.md` | Append-only corpus of outpoint cases found in the project's own work (Skill 20) | When capturing or reviewing outpoints |
| `Ideal_Scene.md` | 13-point north star for the project as a self-auditing truth auditor | Before self-evaluations; when checking progress toward Ideal Scene |
| `archive/programs/program_predicate_calculus_claims_20270101.md` (archived) | CLOSED 8-target program: word-level predicate-calculus claim atoms (Ideal Scene point 13); Targets 1-8 complete; DS 31 result recorded (point 13 approached, not attained); holds the predicate-calculus/lexicon reference for a new session | When working on claim representation, lexicon, or extraction schema |
| `eval_words_sample_20270101.md` | Target 1 hand-annotated 12-claim word-level atom sample (gate); edge cases that disappear, 12 named KUs (KU-W1–W12) | Before Target 3 (schema) or Target 5 (verifier) |
| `eval_target14_words_20270101.md` | Target 6 re-baseline report: FEVER word manifest (12 converted / 48 not yet converted), before/after accuracy with Wilson CIs, complementary-eval result, claim-word counts | When reviewing word-level conversion or re-baseline numbers |
| `eval_target15_words_full_20270101.md` | Full word-level conversion report: remaining 48 FEVER claims via the Target 4 ATOMS template; all 60 rows atom rows, 0 fused / 0 multi-word; measured word manifest 20/60 with declines and limits | When reviewing point 13 attainment, word-level claim atoms, or word manifest accuracy |
| `eval_target16_evidence_atoms_20270101.md` | Atom evidence conversion report: 13 atom records for 9 of the remaining 48 FEVER claims, 39 with no atom fact in attached evidence; word manifest stays 20/60, atom target 20/63; blockers OC-ORG-57/58/59 | When reviewing atom evidence conversion, word manifest accuracy, or the open atom-verifier gaps |
| `plan_fever_evidence_atom_20270101.md` | IMPLEMENTED Phases 0–5 + HalluMix atom corpus + full 48 evidence conversion: atom evidence through ALL KB pipelines (FEVER, HalluMix, direct CSV/JSON, template ATOMS); pipeline rule, shared mapper/validator, matching contract, per-claim map, phases, open decisions, measured results; blockers OC-ORG-57/58/59 | Before converting evidence KBs or changing atom intake/validators |
| `eval_full_data_evaluation_20270101.md` | Loop C evaluation that produced the proposed program (13-point Ideal Scene) | Reference for the point-13 departure and OC-ORG-38–43 |
| `eval_full_data_evaluation_20261206.md`, `eval_full_data_evaluation_20261211.md` | Earlier Loop C reports kept as historical records (referenced by outpoint cases and the archived Ideal Scene Advancement program) | Reference for the earlier Ideal Scene progression |
| `TruthEngine_Meta_Evaluation.md` | Historical record of the 2026-11-30 Data Series self-evaluation (Situation, Data, Stats, Why, Ideal Scene, Handling) | Reference for how the meta-evaluation was conducted |

## How This Directory Is Used

1. **Session start:** Read `CURRENT_STATUS.md` to establish context — what's done, what's open, whether we're between programs.
2. **Outpoint capture:** When you find an outpoint in the project's own work, append a case to `outpoint_exemplars.md` per Skill 20 (sufficiency bar: re-derivable wrongness).
3. **Self-evaluation:** Before each Data Series self-evaluation (Loop C), review `Ideal_Scene.md` to establish what "should be there," then compare current state against each point. Any gap is an outpoint.
4. **Session closeout:** After verifying dones, update `CURRENT_STATUS.md` and `Ideal_Scene.md` revision histories as needed.

## When AGENTS.md Files Are Warranted (Project Convention)

Based on existing usage in this project, an `AGENTS.md` file goes in a directory when:

- The directory serves as a **hub or collection point** for multiple related artifacts (e.g., project root, `skills/`, `skills/ai_hero_skills/`, `docs/memory/`).
- New agents or sessions need **orientation** on what's in the directory and how to use it.
- The directory contains **living documents that are actively maintained** (not just static reference or code).

Directories that do **not** need AGENTS.md:
- Code directories (`src/`, `include/`) — individual files carry their own headers.
- Data directories (`evals/truth/*.tl`, `resources/data/`) — files are self-describing data.
- Pure receipt/archive directories (`archive/`) — no operational orientation needed.

## Revision History

| Date | Change |
|------|--------|
| 2026-12-05 | Created — orients new sessions to the project memory directory; establishes AGENTS.md placement convention |
| 2027-01-01 | Ideal Scene updated to 13 points (point 13: word-level predicate-calculus claim structure); added the 2027-01-01 full evaluation and proposed word-level claim program to the file table |
| 2027-01-01 | Point 13 corrected per predicate-calculus lecture (`pi` as relation on `D^n`); file-table row now cites OC-ORG-38–42 |
| 2027-01-01 | Point 13 extended with the copula/tense rule (time slot, `ProvTime` join); file-table row now cites OC-ORG-38–43 |
| 2027-01-01 | Program approved 2027-01-01; file-table row notes the predicate-calculus/lexicon reference and APPROVED status |
| 2027-01-01 | Added `eval_words_sample_20270101.md` (Target 1 sample) to the file table; program row updated to Target 1 COMPLETE |
| 2027-01-01 | Program row updated to Targets 1-2 COMPLETE (Target 2 lexicon lives in `resources/data/lexicon.tl`; no new memory file) |
| 2027-01-01 | Program row updated to Targets 1-3 COMPLETE (Target 3 schema lives in `docs/TruthEngine_Design.md` §4.1b, `tools/truth_ingest.py`, and `evals/truth/words_sample/manifest.tsv`) |
| 2027-01-01 | Program row notes Target 4 prepared (v1 template/validator gaps recorded; HalluMix 12-claim extraction artifacts stored under `evals/truth/hallumix/`) |
| 2027-01-01 | Program row updated to Targets 1-4 COMPLETE (Target 4 ATOMS v2 template/validator fields, homonym example `evals/truth/atom_template/`, regression tests `tools/test_atom_inputs.py`) |
| 2027-01-01 | Target 4 senses generalized to any word via template `SENSES` rows (`WORD | SENSE_ID | GLOSS`); homonym example is only one case; OC-ORG-47 added |
| 2027-01-01 | Program row updated to Targets 1-5 COMPLETE (Target 5 C word-level atom matching; engine 370/370; OC-ORG-48 added) |
| 2027-01-01 | Added Target 6 report `eval_target14_words_20270101.md`; program row updated to Targets 1-6 COMPLETE (word manifest conversion, re-baseline, complementary eval; OC-ORG-49 added) |
| 2027-01-01 | Added evidence-KB conversion plan `plan_fever_evidence_atom_20270101.md` (PLAN ONLY: matching contract, per-claim map, phases, open decisions); OC-ORG-50 added (stale outpoint count lines) |
| 2027-01-01 | Plan corrected to the emit pipeline (change `extracted_claims.json` + `truth_fever.py emit`, regenerate `kb_words/`); standing rule added to root/tools/FEVER AGENTS.md: never hand-edit `.tl` KBs; OC-ORG-51 added |
| 2027-01-01 | Plan rewritten after fresh-eyes review — scope expanded to FEVER, HalluMix, direct CSV/JSON, and template ATOMS; shared validator/emitter gaps G1–G10 and validator changes recorded; OC-ORG-52 added |
| 2027-01-01 | Plan Phases 0/1/4/5 implemented — shared atom mapper, atom CSV/JSON, frame slot checks, time `MentionText`, arity>2 gate, FEVER atom corpus `kb_words/` + `manifest_words_kb.tsv`; measured 2 atom matches demoted, word manifest stays 22/60; OC-ORG-53 added |
| 2027-01-01 | Plan Phases 2/3 and HalluMix atom corpus complete — optional claim slot `-` wildcard, 212317 coordination split, Phase 3 sentence-stated atoms only, 31 HalluMix lexicon frames, `kb_atoms/` + `manifest_atoms.tsv`; atom targets measured FEVER 22/61 and HalluMix 6 of 12; legacy receipts unchanged; engine 372/372 |
| 2027-01-01 | Sonnet critique program CLOSED and archived to `archive/programs/program_sonnet_critique_20261214.md` (DS 31 result recorded); OC-ORG-41 RESOLVED; OC-ORG-54 added (stale CURRENT_STATUS "Next step" paragraph); corpus 67 cases; program row updated to Targets 1-7 COMPLETE |
| 2027-01-01 | Word-level claim program Target 8 COMPLETE — DS 31 applied (inspection MET; point 13 approached more closely, NOT attained; commendation assigned to Targets 1–7); program CLOSED and archived to `archive/programs/program_predicate_calculus_claims_20270101.md`; stale current-state lines fixed, OC-ORG-55 added (corpus 68 cases); file-table row points to the archived program |
| 2027-01-01 | Full word-level claim conversion — 48 remaining FEVER claims converted through the Target 4 ATOMS template; all 60 FEVER word-manifest rows atom rows with 0 fused / 0 multi-word; point 13 attained on claim manifests; measured word manifest 20/60; report `eval_target15_words_full_20270101.md` added; OC-ORG-38 RESOLVED; OC-ORG-56 added (corpus 69 cases) |
| 2027-01-01 | Evidence atom conversion for the remaining 48 — 13 atom records for 9 claims; 39 no atom fact in attached evidence; word manifest stays 20/60, atom target 20/63; report `eval_target16_evidence_atoms_20270101.md` added; OC-ORG-57/58/59 added (corpus 72 cases) |
| 2027-01-01 | Session closeout cleanup — removed stale duplicate `program_ideal_scene_advancement_20261206.md` (archive copy kept); earlier full evaluations kept as historical records; CURRENT_STATUS summary and paths fixed; root debug log and old `bin/` test binary archived to `archive/build-artifacts/`; stray empty `-p` dir removed |
