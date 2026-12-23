# evals/truth/hallumix/ — HalluMix Benchmark Data

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Holds HalluMix (hallucination detection) benchmark KB files, manifest, and results. HalluMix claims are verified with a binary verdict (faithful/hallucinated).

## Ownership

- KB files (.tl) — Per-claim evidence knowledge bases
- `manifest.tsv` — HalluMix claim manifest
- `verify_results.csv` — Verification results per claim
- `verify_summary.txt` — Summary of HalluMix accuracy

## Local Contracts

- HalluMix results are EVALUATION data only — never feed detector inputs or steer detection
- Results must be verified against actual `bin_truth_verify.exe --binary` output
- Authoritative HalluMix accuracy: **11/12 (91.67%)** per evals/current/TruthEngine_Program.md (single authoritative source; confirmed by bin_truth_verify.exe --binary run 2026-12-06)

## Work Guidance

- When re-running HalluMix, compare against the authoritative summary for regressions
- Do not tune detectors to match HalluMix labels

## Verification

- `bin_truth_verify.exe --binary` on HalluMix manifest produces results matching verify_summary.txt

## Child DOX Index

No child AGENTS.md files under this directory.
