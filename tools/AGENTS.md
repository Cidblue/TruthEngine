# tools/ — Layer 3 Python Tooling

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01  

## Purpose

Contains Layer 3 Python tools that communicate with Layer 2 ONLY via `.tl` / CSV / JSON files. These tools handle ingestion, extraction, validation, FEVER/HalluMix adaptation, grade checking, and other operational tasks.

## Ownership

- `truth_ingest.py` — CSV/JSON → .tl conversion with declaration and ordering flags (Phase C1); relation + optional modifier schema, canonical predicate key `Base__modifier` (Target 13)
- `truth_extract_template.py` — Text → fill-in extraction template generator (Phase C2; CLAIMS optional 10th `modifier` field, Target 13)
- `truth_extract_validate.py` — Filled template → validated .tl (Phase C2; accepts optional `modifier` field)
- `truth_fever.py` — FEVER JSONL → .tl with E3 contradiction mining + ProvTime mining (Pipeline 4); emit accepts `relation` + optional `modifier`, manifest has named `rel` + `modifier` columns (Target 13)
- `truth_hallumix.py` — HalluMix parquet → .tl (Pipeline 5); same relation + modifier emit and named manifest columns as FEVER
- `truth_grade_check.py` — Per-claim grading-export validator (schema truth-grades/1)
- `truth_crossdoc.py` — Cross-document claim evaluation (Pipeline 6)
- `truth_fever_mine_pairs.py` — Label-free FEVER paraphrase-pair miner (report-only)
- `gen_sem_synonymy_data.py` — Semantic-synonymy training-TSV generator (corpus of record)
- `chat_survey.py` — Mine saved Cline/Claude-Dev chat stores for outpoint/pluspoint candidates
- `pub_output.py` — Publication-ready output generator
- `prep_notmnist.py` — Convert notMNIST PNG folders into TL tensor files
- `_scale_up.py` — WordNet/PPDB scale-up for gen_sem_synonymy_data.py
- `doc_check.py` — Doc-stat drift checker: reads the real sources (engine test binary, sem_synonymy TSV/test, FEVER + HalluMix receipts) and prints only current-state doc lines whose numbers disagree; exit 0 = clean
- `fever_baseline.py` — Target 10 baseline comparison experiment: builds the held-out FEVER split from `paper_dev.jsonl` + local `wiki-pages.zip`, writes the freeze snapshot, and scores an off-the-shelf NLI model on dev60 + held-out with Wilson CIs, calibration, and abstention stats. `run` imports torch + transformers (installed locally); other tools stay stdlib-only. Receipts in `evals/truth/fever/baseline/`
- `detector_marginal.py` — Target 11 leave-one-out detector measurement: runs `bin_truth_verify.exe` on FEVER and HalluMix with each detector disabled via `--disable "<outpoint name>"`, writes marginal CSVs + summary to `evals/truth/detector_marginal/`
- `complementary_eval.py` — Target 12 complementary-layer evaluation: `llm` runs an off-the-shelf instruct LLM on raw evidence (dev60) and writes `evals/truth/fever/complementary/llm_baseline_dev60.csv`; `analyze` (stdlib) computes per-system precision/recall/F1, bootstrap deltas, error-flag coverage, and audit counts. `llm` imports torch + transformers; receipts in `evals/truth/fever/complementary/`

## Local Contracts

- Layer 3 communicates with Layer 2 ONLY via `.tl` / CSV / JSON files
- No direct calls into C binaries except through file-based interfaces
- Python stdlib only where specified; external dependencies must be documented

## Work Guidance

- After creating or modifying a tool, test its .tl/CSV/JSON output against the C binaries
- Verify that emitted .tl files parse and load correctly in the Truth Engine
- When emitting convention declarations (SourceRank, RelReq, Target, ExpectedWindow, etc.), update the relevant corpus AGENTS.md or docs/AGENTS.md

## Verification

- Tool output .tl files must parse without errors via `tl_kb_load`
- `bin_truth_engine_test.exe` must pass 340/340 after tool changes that affect emitted corpora
- `python tools/doc_check.py` exits 0 after doc-stat changes (use `--no-engine` for a fast check)
- `python tools/fever_baseline.py split` then `run` regenerates the Target 10 receipts in `evals/truth/fever/baseline/`
- `python tools/detector_marginal.py` regenerates the Target 11 receipts in `evals/truth/detector_marginal/`
- `python tools/complementary_eval.py llm` then `analyze` regenerates the Target 12 receipts in `evals/truth/fever/complementary/`

## Child DOX Index

No child AGENTS.md files under this directory.
