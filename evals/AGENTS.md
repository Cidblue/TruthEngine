# evals/ — Evaluation Data and Program Record

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Contains evaluation corpora, program records, benchmark results, and training data. The canonical program record lives at `evals/current/TruthEngine_Program.md`. Training data for the semantic-synonymy service lives at `evals/truth/sem_synonymy_data.tsv`.

## Ownership

- `evals/current/TruthEngine_Program.md` — Canonical program record: targets, status, authoritative stats (340/340 engine tests)
- `evals/truth/` — Benchmark corpora, ground-truth labels, result CSVs, sem_synonymy_data.tsv training data
  - 10 `.tl` corpora (clean, wrong_source, contrary_facts, omitted_data, dropped_time, added_time, altered_sequence, altered_importance, falsehood, incorrectly_included_datum)
  - Label CSVs per corpus
  - Bench results and summaries
  - FEVER and HalluMix subdirectories with KB files, manifests, results, summaries
  - `fever/baseline/` — Target 10 held-out split + NLI baseline receipts (report: `docs/memory/eval_target10_baseline_20270101.md`)
  - `detector_marginal/` — Target 11 per-detector marginal contribution receipts for FEVER + HalluMix (report: `docs/memory/eval_target11_detectors_20270101.md`)
  - `fever/complementary/` — Target 12 LLM raw-evidence baseline results + per-system metrics + summary (report: `docs/memory/eval_target12_complementary_20270101.md`)
  - `sem_synonymy_data.tsv` — Semantic-synonymy training pairs (trained in-process by bin_truth_verify.exe and bin_sem_synonymy_test.exe)
  - `sem_synonymy_model.bin` / `sem_synonymy_model_test.bin` — Trained model files

## Local Contracts

- `evals/current/` holds the canonical program record; `evals/truth/` holds historical copies
- All stat counts (engine tests, accuracies) must be verified against actual binary output before being recorded
- Contradictory stat counts across documents are an outpoint (#11 Contrary Facts) and must be resolved

## Work Guidance

- When updating bench results, verify against `bin_truth_engine_test.exe` output (340/340 target)
- When adding new corpora, ensure convention declarations (SourceRank, RelReq, Target, ExpectedWindow) are present where needed
- The sem_synonymy_data.tsv is the corpus of record; the generator is `tools/gen_sem_synonymy_data.py`

## Verification

- `bin_truth_engine_test.exe` passes 340/340 (authoritative count in evals/current/TruthEngine_Program.md)
- `bin_sem_synonymy_test.exe` passes with 0 failures (202 terms)

## Child DOX Index

| Child AGENTS.md | Scope | Owns |
|-----------------|-------|------|
| `evals/current/AGENTS.md` | Canonical program record | TruthEngine_Program.md — authoritative targets, status, stats |
| `evals/truth/AGENTS.md` | Benchmark corpora and results | .tl corpora, label CSVs, bench results, FEVER/HalluMix data |
