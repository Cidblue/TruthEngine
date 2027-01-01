# evals/truth/fever/ — FEVER Benchmark Data

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Holds FEVER (Fact Extraction and VERification) benchmark KB files, manifest, and results. FEVER claims are verified with a 3-way verdict (SUPPORTS/REFUTES/NOT ENOUGH INFO).

## Ownership

- KB files (.tl) — Per-claim evidence knowledge bases
- `manifest.tsv` — FEVER claim manifest (named columns: claim_id, kb_path, rel, modifier, arg1, arg2, functional, neg, gold, claim_text; relation predicate key `Base__modifier`, re-emitted 2027-01-01 Target 13)
- `verify_results.csv` — Verification results per claim
- `verify_summary.txt` — Summary of FEVER accuracy
- `baseline/` — Target 10 baseline comparison receipts: `FREEZE.json`, `split_meta.json`, held-out split (512 claims, seed 20270101), NLI baseline results + summaries for dev60 and held-out; report `docs/memory/eval_target10_baseline_20270101.md`
- `../detector_marginal/` — Target 11 per-detector marginal receipts (`fever_marginal.csv`, `hallumix_marginal.csv`, `summary.txt`); report `docs/memory/eval_target11_detectors_20270101.md`
- `complementary/` — Target 12 receipts: `llm_baseline_dev60.csv`, `per_system_metrics.csv`, `complementary_summary.txt`; report `docs/memory/eval_target12_complementary_20270101.md`

## Local Contracts

- FEVER results are EVALUATION data only — never feed detector inputs or steer detection
- Results must be verified against actual `bin_truth_verify.exe` output
- Authoritative FEVER accuracy: **23/60 (38.33%)**, blind extraction, run 2026-12-31 per `evals/current/TruthEngine_Program.md`; this directory's `verify_summary.txt` is the receipt. The former 58/60 (96.67%) was the label-aware extraction baseline, superseded by Targets 1 and 4 of `docs/memory/program_sonnet_critique_20261214.md`.

## Work Guidance

- When re-running FEVER, compare against the authoritative summary for regressions
- Do not tune detectors to match FEVER labels
- Convention declarations (SourceRank, RelReq, ExpectedWindow, SlotClass) are emitted in the FEVER KB files; Target auto-generation was removed by Target 5, so Wrong Target (#9) now declines honestly (0 findings) when no explicit Target declarations exist

## Verification

- `bin_truth_verify.exe` on FEVER manifest produces results matching verify_summary.txt

## Child DOX Index

No child AGENTS.md files under this directory.
