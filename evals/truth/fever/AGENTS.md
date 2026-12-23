# evals/truth/fever/ — FEVER Benchmark Data

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Holds FEVER (Fact Extraction and VERification) benchmark KB files, manifest, and results. FEVER claims are verified with a 3-way verdict (SUPPORTS/REFUTES/NOT ENOUGH INFO).

## Ownership

- KB files (.tl) — Per-claim evidence knowledge bases
- `manifest.tsv` — FEVER claim manifest
- `verify_results.csv` — Verification results per claim
- `verify_summary.txt` — Summary of FEVER accuracy

## Local Contracts

- FEVER results are EVALUATION data only — never feed detector inputs or steer detection
- Results must be verified against actual `bin_truth_verify.exe` output
- Authoritative FEVER accuracy: **58/60 (96.67%)** per evals/current/TruthEngine_Program.md (single authoritative source; this directory's receipt confirms 58/60 per run 2026-12-06)

## Work Guidance

- When re-running FEVER, compare against the authoritative summary for regressions
- Do not tune detectors to match FEVER labels
- Convention declarations (SourceRank, RelReq, Target, ExpectedWindow, SlotClass) are now emitted in all 60 FEVER KB files via `tools/truth_ingest.py --declarations`; Wrong Target (#9) fires with 49 findings, pluspoint coverage increased from 3/14 to 4/14

## Verification

- `bin_truth_verify.exe` on FEVER manifest produces results matching verify_summary.txt

## Child DOX Index

No child AGENTS.md files under this directory.
