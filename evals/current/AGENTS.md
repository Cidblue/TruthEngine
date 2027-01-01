# evals/current/ — Canonical Program Record

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01 (engine test count 370)  

## Purpose

Holds the single authoritative copy of `TruthEngine_Program.md` — the project's program record with targets, status, and stats. This is the canonical location; `evals/truth/TruthEngine_Program.md` is a historical copy.

## Ownership

- `TruthEngine_Program.md` — Program record: STATUS, targets A–E with completion status, Phase E attainment program, Four Final Targets (DS 31), authoritative engine test count (372/372)

## Local Contracts

- This is the single authoritative source for engine test counts and program stats
- No other document may duplicate stat counts; all references must point here
- Contradictory stat counts are an outpoint (#11 Contrary Facts)

## Work Guidance

- Before citing any stat (engine test count, accuracy, etc.), verify it here first
- When updating the program record, run `build.bat` and `bin_truth_engine_test.exe` to confirm the count
- After any meaningful change, update the root AGENTS.md Child DOX Index if child structure changes

## Verification

- `bin_truth_engine_test.exe` passes 372/372 (recorded in this document)
- All stat claims must match actual binary output

## Child DOX Index

No child AGENTS.md files under this directory.
