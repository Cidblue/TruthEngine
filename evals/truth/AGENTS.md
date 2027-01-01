# evals/truth/ — Benchmark Corpora and Results

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01  

## Purpose

Holds the synthetic benchmark corpora (.tl files), ground-truth label CSVs, benchmark results, FEVER/HalluMix data, and the sem_synonymy_data.tsv training corpus. These are the evaluation artifacts used by the Truth Engine binaries.

## Ownership

- 10 `.tl` corpora: corpus_clean.tl, corpus_wrong_source.tl, corpus_contrary_facts.tl, corpus_omitted_data.tl, corpus_dropped_time.tl, corpus_added_time.tl, corpus_altered_sequence.tl, corpus_altered_importance.tl, corpus_falsehood.tl, corpus_incorrectly_included_datum.tl
- Label CSVs: labels_*.csv per corpus
- Bench results: truth_bench_*.csv, truth_bench_summary_*.txt
- `sem_synonymy_data.tsv` — Semantic-synonymy training pairs (corpus of record)
- `sem_synonymy_model.bin` / `sem_synonymy_model_test.bin` — Trained model files
- `fever/` — FEVER KB files, manifest, results, summaries
- `hallumix/` — HalluMix KB files, manifest, results, summaries
- `words_sample/` — word-level claim sample artifacts: `manifest.tsv` + `claims.json` (Target 1, 12 claims), `template_48_filled.txt` (filled Target 4 ATOMS template, remaining 48 claims), and `claims_remaining48.json` (validated claim atoms from that template)
- `atom_template/` — program Target 4 worked homonym example (`homonym_example_source.txt`, `homonym_example_filled.txt`, emitted `homonym_example.tl`) showing the general `SENSES` registry (`WORD | SENSE_ID | GLOSS`) for any word

## Local Contracts

- All `.tl` corpora should contain convention declarations (SourceRank, RelReq, Target, ExpectedWindow) where applicable so detectors can fire on real data
- `sem_synonymy_data.tsv` is the corpus of record; regenerate with `tools/gen_sem_synonymy_data.py`
- Benchmark labels are EVALUATION data only — never pre-organize data, feed detectors as inputs, or steer detection in production

## Work Guidance

- When adding a new corpus, verify it parses and loads in the Truth Engine
- When emitting convention declarations, check that detectors that previously declined can now fire
- FEVER/HalluMix subdirectories contain per-benchmark KB files and results

## Verification

- Each `.tl` corpus must parse without errors via `tl_kb_load`
- `bin_truth_engine_test.exe` must pass 372/372 with no regressions

## Child DOX Index

| Child AGENTS.md | Scope | Owns |
|-----------------|-------|------|
| `evals/truth/fever/AGENTS.md` | FEVER benchmark data | KB files, manifest.tsv, verify_results.csv, verify_summary.txt; atom evidence corpus `kb_words/` + word manifests |
| `evals/truth/hallumix/AGENTS.md` | HalluMix benchmark data | KB files, manifest.tsv, verify_results.csv, verify_summary.txt |
