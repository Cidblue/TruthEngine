# tools/ — Layer 3 Python Tooling

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01 (words-template claim extraction; full 60-claim word manifest)  

## Purpose

Contains Layer 3 Python tools that communicate with Layer 2 ONLY via `.tl` / CSV / JSON files. These tools handle ingestion, extraction, validation, FEVER/HalluMix adaptation, grade checking, and other operational tasks.

## Ownership

- `truth_ingest.py` — CSV/JSON → .tl conversion with declaration and ordering flags (Phase C1); relation + optional modifier schema, canonical predicate key `Base__modifier` (Target 13); claim atom schema `pred`, `arity`, `slots`, `time`, `mods`, `sense` with fused-CamelCase / slot-count / TIME-frame / frame slot-label and order validation, `atom_key()`, `pair_key_to_atom()`, `--atom-manifest <claims.json> <manifest.tsv>`, and the shared `map_atom_record()` mapper used by every intake (Target 3; shared mapper + atom CSV/JSON + time `MentionText` + arity>2 gate 2027-01-01; a claim-side `-` slot value is an unconstrained wildcard in C, while an evidence atom slot must have a value)
- `truth_extract_template.py` — Text → fill-in extraction template generator (Phase C2; legacy CLAIMS optional 10th `modifier` field, Target 13; ATOMS v2 fields `PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT`, data-driven `SENSES` rows `WORD | SENSE_ID | GLOSS`, and LLM lexicographer role, Target 4)
- `truth_extract_validate.py` — Filled template → validated .tl (Phase C2; legacy CLAIMS plus ATOMS v2 through the shared `map_atom_record()` mapper and `SENSES` validation for any word, Target 4)
- `test_atom_inputs.py` — Persistent regression tests for accepted atom input forms, the Target 4 template atom contract, and the shared atom contract (direct CSV/JSON atom records, frame slot label/order rejects, named arity>2 gate, ISO evidence time, time `MentionText`, claim wildcard slot, coordination split; 22 tests)
- `truth_fever.py` — FEVER JSONL → .tl with E3 contradiction mining + ProvTime mining (Pipeline 4); emit accepts `relation` + optional `modifier`, manifest has named `rel` + `modifier` columns (Target 13); `emit` has `--kb-dir`, `--manifest-out`, and `--atom-evidence` (maps atom blocks on evidence records through the shared mapper; default legacy path byte-identical); `words-template` validates a filled Target 4 ATOMS template as claim atoms (shared `validate_atom_record`; ENTITIES check; context `[claim <id>]`) and writes claim-atom JSON without emitting `.tl`; `words-manifest` combines the Target 1 atom sample and any `--extra-sample` JSON into an atom manifest (word manifest 60 converted atom rows; atom target 63 rows after `--split-coordination`; Target 6 + full conversion + evidence atom conversion 2027-01-01); `--split-coordination` expands a repeated claim slot into one atom row per value (shared claim_id; atom target only); atom-only evidence records (no legacy `relation`) are skipped by the default legacy emit and emitted only with `--atom-evidence`; `extracted_claims.json` carries atom evidence records for all 9 remaining claims that have a source-stated fact plus the Target 1 atoms (13 new records from the full 48 conversion)
- `truth_hallumix.py` — HalluMix parquet → .tl (Pipeline 5); same relation + modifier emit and named manifest columns as FEVER; `emit --atom-evidence` maps atom evidence through the same shared mapper (baseline manifest stays legacy); when `hallumix.parquet` is absent emit warns and emits no DocText; `atoms-manifest` joins `claims_atoms.json` onto the binary manifest to write the atom target manifest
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
- Generated `.tl` KBs are build outputs: never edit a `.tl` KB by hand or post-process emitted `.tl` text. Change the Layer 3 source (`extracted_claims.json`, filled template, input CSV/JSON) or the emitter, then regenerate (`truth_fever.py emit`, `truth_hallumix.py emit`, `truth_ingest.py`, `truth_extract_validate.py`).
- No direct calls into C binaries except through file-based interfaces
- Python stdlib only where specified; external dependencies must be documented
- Claim atom schema (Target 3): predicates and slot constants are single words (underscore allowed for lexical compounds); fused CamelCase names are rejected; slot count must equal arity; a `TIME` frame must carry `time`; `atom_key()` must stay identical to C `truth_atom_key()`
- Atom `slots`/`mods` inputs accept the canonical semicolon string, a mapping, or a list of pairs/strings; output manifests always use the canonical string
- Shared atom evidence contract: one `map_atom_record()` in `truth_ingest.py` maps atom fields to emitter records for direct CSV/JSON, template ATOMS, FEVER emit, and HalluMix emit. Frame slot labels must exist in the lexicon frame and follow frame order; evidence records need a value in every frame slot (`require_values`); ISO date evidence times are accepted; more than 2 non-time slot values is rejected with the named gate `atom evidence arity > 2 not yet producible`; atom records emit `MentionText(T-id, time token)`; a record that mixes atom fields with legacy `relation`/`arg1` is rejected
- Evidence atoms on a record that already has legacy fields use a nested `"atom": {pred, arity, slots, time, mods, sense, context}` block (the legacy `time` field stays the record time); flat atom fields are for atom-only records (direct ingestion, template ATOMS)
- Template ATOMS v2: PRED one word (fused CamelCase rejected), SLOTS `label=value;...` with one-word values, optional SENSE, CONTEXT kept with the record; legacy CLAIMS stay accepted; the LLM proposes tokens/lemmas/classes/senses/roles and never outputs a verdict or sees gold labels
- Template SENSES: `WORD | SENSE_ID | GLOSS` declares meanings for any word (no fixed homonym list). With a SENSES section, an atom SENSE must resolve to a declared sense for its PRED, a multi-sense word must choose one, and duplicate/unknown/wrong-word senses are rejected. Without SENSES, SENSE stays a free-form identifier.
- Atom manifest optional `sense` column (Target 5) carries the chosen sense to the C verifier; legacy manifests without the column stay readable. Letter+digit identifiers such as `T02` and `W1` are valid constants, not fused names.

## Work Guidance

- After creating or modifying a tool, test its .tl/CSV/JSON output against the C binaries
- Verify that emitted .tl files parse and load correctly in the Truth Engine
- When emitting convention declarations (SourceRank, RelReq, Target, ExpectedWindow, etc.), update the relevant corpus AGENTS.md or docs/AGENTS.md

## Verification

- Tool output .tl files must parse without errors via `tl_kb_load`
- `bin_truth_engine_test.exe` must pass 372/372 after tool changes that affect emitted corpora
- `python tools/doc_check.py` exits 0 after doc-stat changes (use `--no-engine` for a fast check)
- `python tools/test_atom_inputs.py` exits 0 (persistent atom-input and Target 4 template regression tests)
- `python tools/fever_baseline.py split` then `run` regenerates the Target 10 receipts in `evals/truth/fever/baseline/`
- `python tools/detector_marginal.py` regenerates the Target 11 receipts in `evals/truth/detector_marginal/`
- `python tools/complementary_eval.py llm` then `analyze` regenerates the Target 12 receipts in `evals/truth/fever/complementary/`
- `python tools/truth_fever.py emit --atom-evidence --kb-dir evals/truth/fever/kb_words --manifest-out evals/truth/fever/manifest_words_kb.tsv` then `words-manifest --extra-sample evals/truth/words_sample/claims_remaining48.json --manifest evals/truth/fever/manifest_words_kb.tsv --out evals/truth/fever/manifest_words.tsv` then `words-manifest --split-coordination --extra-sample evals/truth/words_sample/claims_remaining48.json --manifest evals/truth/fever/manifest_words_kb.tsv --out evals/truth/fever/manifest_words_kb.tsv` regenerates the atom-evidence corpus, 60-row word manifest, and 63-row atom target

## Child DOX Index

No child AGENTS.md files under this directory.
