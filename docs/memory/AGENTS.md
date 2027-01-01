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
| `program_predicate_calculus_claims_20270101.md` | APPROVED 8-target program: word-level predicate-calculus claim atoms (Ideal Scene point 13); holds the predicate-calculus/lexicon reference for a new session | When working on claim representation, lexicon, or extraction schema |
| `eval_full_data_evaluation_20270101.md` | Loop C evaluation that produced the proposed program (13-point Ideal Scene) | Reference for the point-13 departure and OC-ORG-38–43 |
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
