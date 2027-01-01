# TruthEngine Portability Manifest

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


_Living document. Updated every DOX pass. Lists the EXACT minimal file set that
constitutes the standalone Truth Engine project. When the time comes to move it
to a minimized folder, copy these files + the build recipe below — nothing else
is required._

_Last updated: Oct 13, 2026 (**MEMO §4 PATH 5 SHIPPED: Altered Importance on the named-tier order — design doc §4.19**: `audit_altered_importance` (#5) resolves its `Importance` axis through `tier_cmp` — Path D's attribution gate `imp_is_major` (scalar `L1..L2` unchanged; a named tier is major iff at/above the top scalar `L1` via `tier_cmp` GT/EQ, below `L1`/incomparable ⇒ not major) and Path M's flattening gate `imp_tier_valid` + `tier_cmp` (two scalars keep the numeric `span >= 2` gate + the EXACT prior message byte-identical; a pair with a named tier fires on strict LT/GT with a named-tier message, equal/incomparable ⇒ decline); intake/template/belt unchanged (path 3 already relaxed `level()` + registered `Importance`/`TierAbove`); additive — fever/hallumix/time/constitution/extclaim CSV+summary byte-identical, demo (the only live `Importance` corpus, scalar `ParentAt L1`/`KnowsAt L3`) results CSV + summary + grades JSONL byte-identical + belt 90/0, engine tests **313 → 326/326** (+13 `test_altered_importance_tiers`); receipts `archive/scratch_20261004/_ai_*`; memo §4 CLOSED — the rank axis (`SourceRank`/`RelReq`/`Importance`) uniformly tier-order). Prior (Oct 12, 2026): **MEMO §4 PATH 4 SCOPE B SHIPPED: slot-disjoint #7/#14 via SlotClass — design doc §4.18**: one declared vocabulary `SlotClass(rel, slot, Class)` (slot ∈ {Arg1, Arg2, Time}; `SchemaArg1` = alias for `SlotClass(rel, Arg1, C)`) splits the two class detectors — #7 Assumed Similarities is the ARG0 authority (guard relaxed: any subject with a resolvable class, T/S ids too), #14 Incorrectly Included Datum is the ARG2/TIME authority (declaration-driven; honest decline on undeclared slot / untyped id; P5 mark only when judged); `SlotClass` registered across `is_meta_rel`/`RESERVED_RELATIONS`/`DECL_RELATIONS`/the identity skip list; latent `normalize_class` capitalization bug fixed same-day (engine structural classes are lowercase `time`/`source` — would have false-fired #14 on every well-timed record; the intake now preserves `entity`/`time`/`source`); additive — fever/hallumix/time/constitution/extclaim byte-identical, the demo corpus gained five `SlotClass` rows (both intakes, twin fact bodies byte-identical at 123 lines; #14 present 8/8/0; committed grades reference regenerated, belt 90/0), bench byte-identical, engine tests **313/313**; grade checks demo 90 / fever 1651 / hallumix 375 / time 1910 / constitution 392 / extclaim 759; receipts `archive/scratch_20261004/_sc_*`). Prior (Oct 11, 2026): **MEMO §4 PATH 3 SHIPPED: named-tier level order — RelReq expansion, design doc §4.17**: levels may be scalars `L1..L5` OR named tiers ordered by declared `TierAbove(a, b)` edges (transitivity, open-ended/stackable — the Qs frame §12.4, design §12.3 path 2); engine `tier_above()`+`tier_cmp()` drive `audit_wrong_source` (scalar message byte-identical, named-tier message, incomparable ⇒ decline); `TierAbove` registered across `is_meta_rel`/`RESERVED_RELATIONS`/`DECL_RELATIONS`/the identity skip list, self-edge rejected (OC-044); additive — all six live corpora byte-identical, engine tests **293/293**; receipts `archive/scratch_20261004/_tier_*`). Prior (Oct 4, 2026): **3b SHIPPED: multi-KB verification — design doc §13**: `kb_path` `;`-separated lists merge into one evidence pool (accumulate-load + single forward-chain, one verdict, no schema change); shared-identity refusal + `--merge-shared-ids` assertion + duplicate-path refusal (belt-style `refuse_run()`); receipts `archive/scratch_20261004/` `_3b_*`/`_3bpos_*` — cross-file derivation SUPPORTS w/o flag, byte-identity 12/12, grade 1590/362/1840/376, engine 282/282). Prior same day: **OC-049 FIXED: the verify runner refuses vacuous runs** — shared `row_countable` pre-scan before outputs + post-loop belt + output==manifest collision guard; 4 negative receipts exit 1 with no artifact left, positives byte-identical 12/12, grade checks 1590/362/1840/376, engine 282/282 (`archive/scratch_20261004/`); `truth_verify`'s stale build-line comment fixed. Prior same day: **TIME extraction coverage/fidelity review DONE — `evals/truth/time/time_extraction_review.md`: extraction faithful; the single finding is declaration-driven (intake auto-derived `SchemaTime`) and article-side; the 14-name outpoint vocabulary fully accounted (claim-side trio structural; prerequisite absences honest; no misfires); binary-provenance mtime forensics; r4 ≡ r4b.** Prior (Oct 3): **Step 2 — the Constitution corpus built declarations-first (`evals/truth/constitution/`, 15/15 zero findings, grade gate 376/0, `constitution_grounding.md`); TIME's 207 findings = 3 distinct facts × 69 shared-KB rows (distribution = recorded open question). Prior (Oct 1): the first real-world corpus runs — TIME article receipts on the fixed binaries; regression re-certification. Engine 282/282 (`archive/scratch_20260930/_engine_h.txt`); FEVER + HalluMix re-run byte-identical to the s23 receipts (results AND summaries; grade checks 1590 + 362/0); TIME 69/69 with EXACTLY the 5 targeted rows fixed — `neg` y|n parse (**OC-046**) + claim-struct relation truncation (**OC-045**); the article's findings kept honest (Dropped Time 69/69, Wrong Source 138/69); HalluMix live receipts refreshed from a stale Sep-14 copy; `docs/SampleInputs/US_Constitution_text.txt` assembled (A1–A27, **OC-047**). Later Oct 3: Constitution corpus built + **3a applied** — TIME re-declared (`SourceRank(Donald Trump)` L3→L2, Art II §3); r4 resolves Wrong Source to 0 while Dropped Time 69/69 remains (tiers MEDIUM; grade 1840/0, `_time_r4_*`); rank-scaling paths + the Q frame → design §12.** Prior (Sep 23, 2026): **Phase 3 delivery formats shipped — the machine-readable per-claim grading export: `truth_verify.exe --grades <out.jsonl>`, schema `truth-grades/1`, design §4.16; opt-in, so the results CSV + summary stay byte-identical; gate = `tools/truth_grade_check.py`; the CSV's `findings` field now doubles embedded quotes per RFC 4180 — OC-041.** Prior (Sep 21, 2026): **Findings-first verdict derivation shipped — design §4.9a, the §4.7 work item.** `TruthVerdictDerivation` + `truth_engine_derive_verdict_ex()`): the claim-side findings DECIDE when they fire (Falsehood → REFUTES, Contrary Facts → REFUTES, Omitted Data → UNKNOWN); when the detectors decline, the verdict rests on evidence geometry with the decline NAMED — bases `attestation_gap_support` (rule 1 → UNKNOWN), `attested_support`, `structural_support`, `rule_derived_support`, `structural_refutes`, `structural_absent`, plus `semantic_fallback`. The results CSV gains a trailing `basis` column; summaries report findings-decided vs geometry-carried verdicts (FEVER 56/60, HalluMix 9/12) + the basis distribution. The E2 fallback moved DOWNSTREAM of the derivation and is GATED (`basis != attestation_gap_support`, positive claims) so it can never undo a findings-decided verdict — the unguarded intermediate run (r36) flipped HalluMix h009 to SUPPORTS (11/12) and is kept as evidence. Receipts: engine tests **275/275** (+40 v2 checks incl. both contradiction-witness polarity guards); HalluMix r37 **12/12, 0 differing rows** vs r35; FEVER r37 **59/60**, verdicts identical, only the 2 negated claims (72654, 12691) gaining the now-correct claim-side Falsehood finding (Falsehood 16 → 18) via the polarity fix (**OC-036**); bench seed 20260829 CSV byte-identical (1306 marks, 11 of 14). Also fixed: the FEVER manifest's generated header (9 names for 8 fields → 8 names, body/KBs byte-identical; **OC-037**). _Prior (Sep 19, 2026): **B4/B5 emission slices: `Target` + `ExpectedWindow`/`ProvEnd` — Correct Target 79/79/0 + Expected Time Period 31/31/0 on the clean corpus; marks 1196 → 1306, 11 of 14 pluspoints present; tests 235/235; results CSV + FEVER/HalluMix receipts byte-identical; SameAs honestly not emittable (OC-034). Same-day earlier session B3 added the corpus-text layer (DocText): the grounding declines closed — Data Proven Factual + Applicable Data judged 118/118; marks 960 → 1196, 9 of 14 present; tests 235/235; results CSV byte-identical. Same-day earlier session B2 raised the mark-log cap + declared MentionText (narrative below).** The P5 mark-log cap (`TRUTH_SCOPE_MARKS_CAP`) had silently become the binding constraint on the emission backlog: the bench clean corpus already emitted 464 of 512 marks, so every remaining slice (Target +79, DocText +118, MentionText +496, ExpectedWindow +10) exceeded it or left no headroom. Cap raised 512 → **2048** (`dropped` counting unchanged, so a corpus beyond it is still reported as truncated). The bench emitter now declares `MentionText(e, surface)` for its 32 entities (distinct surfaces, no Prov rows), so #8 judges the clean corpus pairwise: **Differences Are Different 496/496/0**, clean corpus **960 marks / 0 violated / density 1.0000 / dropped 0 / 7 of 14 pluspoints present** (was 464 / 6 of 14). Tests **221/221** (+13 #8 pair-path checks); bench label CSV, FEVER (59/60) and HalluMix (12/12) per-claim CSVs AND summaries all **byte-identical**. Carried from Sep 18: **#9 Correct Target judging logic** + B1 `EntityClass`/`SchemaArg1` emission (Similarities Are Similar 79/79/0). Coverage **14/14 implemented, 5/14 fire on real data** (no real corpus declares these conventions — honest; path = extraction emitting them). B3 (same day) added the corpus-text layer — one `DocText` atom per assertion (relation words + arg surfaces, no Prov rows) so #13 grounds the clean corpus: Applicable Data + Data Proven Factual **118/118/0**, marks 960 → **1196**, **9 of 14 present**; tests **235/235** (+14 grounding-path checks); results CSV byte-identical; 41–43 unique doc tokens/scene vs `GROUND_TOK_CAP` 128. Program: P1–P5 + #9 + B1–B5; the synthetic-corpus emission backlog is COMPLETE (remaining not-judged pluspoints are claim-side [OC-033] or need a corpus-model change [OC-034]); next: E4/P6 (DEFERRED, user decision) or real-corpus convention emission. See `evals/current/TruthEngine_DataSeries_Eval_20260913.md` and `docs/agents/handoff_20260919.md`.)_

---

**Current stats (2027-01-01):** engine tests 372/372; sem_synonymy 0 failures (202 terms); FEVER 23/60 (38.33%, blind extraction — 58/60 was the superseded label-aware baseline); HalluMix 11/12.

## Core files (Layer 1 — TL Framework)

_The standalone manifest for this layer — the complete Tensor Logic language
file set, build recipe, and dependency contract — lives in
`TensorLogic_Language_Manifest.md` (same folder)._

| File                     | Role                                                                              |
| ------------------------ | --------------------------------------------------------------------------------- |
| `include/tensor_logic.h` | Dense/sparse tensor store, bilinear joins, TlDB3 engine, TlSparseRel              |
| `include/tl_lang.h`      | TL language: tokenizer, parser, Datalog KB (forward/backward chaining), AD engine |

## Truth Engine files (Layer 2)

| File                                  | Role                                                 | Status                       |
| ------------------------------------- | ---------------------------------------------------- | ---------------------------- |
| `include/truth_engine.h`              | Outpoint rule library, audit API, audit-time per-finding confidence; **#9 judging logic (Sep 18, 2026)**; **pluspoint layer (P5): scope marks + `truth_engine_set_scope_mark`, `TruthPluspointId`, `TruthScopeLog`, `truth_scope_*` queries; mark-log cap 512→2048 (B2, Sep 19, 2026)**; **findings-first derivation v2: `TruthVerdictDerivation` + `truth_engine_derive_verdict_ex()` + polarity-gated claim-side Falsehood (Sep 20–21, 2026)** | Phase B2 — DONE Aug 29, 2026; **all 14 detectors implemented (P2/P3, Sep 14–15, 2026); pluspoint layer P5, Sep 17, 2026; #9 semantics Sep 18, 2026; cap raise B2 Sep 19, 2026; findings-first v2 Sep 20–21, 2026** |
| `include/sem_synonymy.h`              | Semantic-synonymy service                          | E2 v2 — DONE Sep 8, 2026     |
| `src/truth_engine.c`                  | TruthEngine Layer 2 implementation (outpoint detectors, claim-side detectors, pluspoint layer, verdict derivation, lexicon loader/lookup, claim atom key, word-level atom parser/matcher Target 5) | Split from header per `docs/Architecture_Report.md`; current; Target 5 Jan 1, 2027 |
| `src/truth_bench.c`                   | Outpoint-injection benchmark harness; clean-corpus pluspoint block (P5); declaration conventions `EntityClass`/`SchemaArg1` (B1) + `MentionText` (B2) | Phase A — DONE Aug 28, 2026; **9 injector scenes (P3, Sep 15, 2026); clean-corpus pluspoints (P5, Sep 17, 2026); B1 Sep 18 / B2 Sep 19, 2026** |
| `src/truth_engine_test.c`             | Truth engine acceptance tests                        | Phase B3 — DONE Aug 29, 2026; **372/372 checks (current run 2027-01-01; earlier 352/352, 326/326, 313/313, 293/293)** — the count is the RUN's, not a frozen total: per-section breakdown in `include/AGENTS.md` + the program record's Log |
| `src/tl_lang_test.c`                  | TL Language acceptance tests (280 checks) | Complete |
| `src/truth_verify.c`                  | Claim-verification runner (Target D): 3-way verdict, E2 semantic fallback, **findings-first verdict derivation v2 (per-claim `basis`; fallback gated so it cannot undo a findings-decided verdict)**, E5 track records + Skill-12 tiers, pluspoint pass + density-by-tier (P5); Target 5 atom manifest columns and word-level atom matching with named declines | Target D — DONE Sep 6, 2026; **P4 Sep 15 / P5 Sep 17, 2026; findings-first v2 Sep 20–21, 2026; Target 5 Jan 1, 2027** |
| `src/sem_synonymy.c`                  | Semantic-synonymy service implementation             | E2 v2 — DONE Sep 8, 2026     |
| `src/sem_synonymy_test.c`          | Semantic-synonymy standalone tests                   | E2 v2 — DONE Sep 8, 2026     |

## Tooling (Layer 3)

| File                              | Role                               | Status                       |
| --------------------------------- | ---------------------------------- | ---------------------------- |
| `tools/truth_ingest.py`           | CSV/JSON → .tl (+ declared-conventions / ordering flags; atom schema + `--atom-manifest` with optional `sense` column) | Phase C1 — DONE Aug 30, 2026; conventions Sep 21 / ordering Sep 28, 2026; Target 3/5 Jan 1, 2027 |
| `tools/truth_extract_template.py` | Text → fill-in extraction template (declarations/classes/ordering; legacy CLAIMS; ATOMS v2 word-level atom fields, data-driven SENSES rows, and LLM lexicographer role, Target 4) | Phase C2 — DONE Aug 30, 2026; conventions Sep 23 / ordering Sep 28, 2026; Target 4 Jan 1, 2027 |
| `tools/truth_extract_validate.py` | Filled template → validated .tl (same declaration AND ordering resolvers as C1; `--doc-texts`; ATOMS v2 via shared atom checks and SENSES validation, Target 4) | Phase C2 — DONE Aug 30, 2026; conventions Sep 23 / ordering Sep 28, 2026; Target 4 Jan 1, 2027 |
| `tools/test_atom_inputs.py` | Persistent regression tests for accepted atom input forms and the Target 4 template atom contract | Target 4 — Jan 1, 2027 |
| `tools/truth_fever.py`            | FEVER JSONL → .tl (download / sample / resolve / emit + E3 contradiction mining + ProvTime mining); `words-manifest` emits the Target 6 word-level claim manifest | Phase D — DONE (Sep 2026); Target 6 Jan 1, 2027 |
| `tools/truth_hallumix.py`         | HalluMix parquet → .tl (download / sample / emit)  | Phase D — DONE (Sep 6, 2026) |
| `tools/gen_sem_synonymy_data.py`  | Semantic-synonymy training-TSV generator (corpus of record) | E2 v2 — DONE (Sep 8, 2026; WordNet merge Sep 11, 2026) |
| `tools/truth_fever_mine_pairs.py` | Label-free FEVER paraphrase-pair miner (report-only) | E2 v2 — DONE (Sep 8, 2026)   |
| `tools/truth_grade_check.py`      | Per-claim grading-export validator (schema `truth-grades/1`; cross-checks the export against the results CSV) | Phase 3 — DONE (Sep 23, 2026) |


## Data (required at runtime)

| File                                | Role                                                                                  |
| ----------------------------------- | ------------------------------------------------------------------------------------- |
| `evals/truth/sem_synonymy_data.tsv` | Semantic-synonymy training pairs (`term_a\tterm_b\tlabel`) — trained IN-PROCESS by `bin_truth_verify.exe` and `bin_sem_synonymy_test.exe`; corpus of record is `tools/gen_sem_synonymy_data.py`. Without it the E2 v2 relation kernel silently degrades to bigram-Dice only |
| `resources/data/lexicon.tl` | Word-level lexicon (program Target 2): word forms/lemmas/classes, senses, predicate frames, slots, prepositions, modifiers, noun hypernyms, compounds, temporal words; includes `MINUTE` and `READ` frames for sense tests. Loaded through the existing TL parser by `truth_lexicon_load()` into its own `TlKB`; queried by the Target 5 atom matcher |

## Docs

| File                                            | Role                                            |
| ----------------------------------------------- | ----------------------------------------------- |
| `docs/TruthEngine_Design.md`                    | Canonical design doc                            |
| `docs/Truth_Algorithm_Feasibility.md`           | Feasibility & market research (context)         |
| `evals/current/TruthEngine_Program.md`          | Program record (targets, status)                |
| `docs/TruthEngine_Outpoint_Pluspoint_Nuance.md` | Outpoint/pluspoint reference + detection nuance |
| `docs/TruthEngine_Manifest.md`                  | This file                                       |

## Build recipe (for the future minimized folder)

```
folder/
   include/   <- Layer 1 + Layer 2 headers, unchanged
   src/       <- truth_*.c only
   tools/     <- truth_*.py only
   docs/      <- the docs above (Design, Feasibility, Program, Outpoint/Pluspoint Nuance, Manifest)
   evals/     <- truth/sem_synonymy_data.tsv (sem-synonymy training pairs, trained in-process)
   premake5.lua  (fresh, minimal: one project per standalone .c, or plain gcc)
```

Direct compile (no premake needed):

```bat
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_bench.exe src/truth_bench.c src/truth_engine.c -lm
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_engine_test.exe src/truth_engine_test.c src/truth_engine.c src/sem_synonymy.c -lm
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src/truth_verify.c src/truth_engine.c src/sem_synonymy.c -lm
gcc -O2 -Wall -Wextra -Iinclude -o bin_sem_synonymy_test.exe src/sem_synonymy_test.c src/sem_synonymy.c -lm
```

## Dependency contract (enforced by review)

- Layer 2 (`truth_engine.h`, `truth_*.c`, `sem_synonymy.h`/`sem_synonymy.c`) includes ONLY: `tl_lang.h`,
  `tensor_logic.h`, C stdlib headers.
- `sem_synonymy.h` includes ONLY C stdlib (no dependency on any Layer 1 or Layer 2 header).
- Layer 3 communicates with Layer 2 ONLY via `.tl` / CSV / JSON files.
- Layer 1 includes nothing from Layers 2–3.

## Data artifacts (regenerable, not part of the manifest core)

- `evals/truth/` — benchmark corpora, ground-truth labels, result CSVs
- `evals/truth/words_sample/manifest.tsv` (+ source `claims.json`) — program
  Target 3 sample manifest for the 12 Target 1 claims: 12 rows with single-word
  predicates, `arity`, named `slots`, `time`, and `mods` (extended schema, no
  CamelCase predicate). Regenerate with
  `python tools/truth_ingest.py --atom-manifest evals/truth/words_sample/claims.json evals/truth/words_sample/manifest.tsv`.
- `evals/truth/atom_template/homonym_example_{source,filled}.txt` → `homonym_example.tl` — Target 4 worked homonym example of the general `SENSES` mechanism (`WORD | SENSE_ID | GLOSS` for any word; here `Minute` senses `SENSE_MINUTE_01`/`_02`, `Read` senses `SENSE_READ_01`/`_02`). Regenerate with `python tools/truth_extract_validate.py evals/truth/atom_template/homonym_example_filled.txt evals/truth/atom_template/homonym_example.tl`.
- `evals/truth/fever/manifest_words.tsv` + `verify_results_words.csv` + `verify_summary_words.txt` — Target 6 word-manifest receipts: 12 atom rows from the Target 1 sample (`conversion=converted`), 48 legacy rows (`conversion=not_yet_converted`); word-manifest result 22/60 (legacy baseline 23/60). Regenerate with `python tools/truth_fever.py words-manifest` then `bin_truth_verify.exe evals/truth/fever/manifest_words.tsv evals/truth/fever/verify_results_words.csv evals/truth/fever/verify_summary_words.txt`; report `docs/memory/eval_target14_words_20270101.md`.
- `evals/truth/hallumix/extracted_claims.json` + `hallumix_template_sources.json` + `template/claim_h00N_{source,filled}.txt` — reproducible 12-claim HalluMix extraction artifacts (2027-01-01). Adapter path: download `hallumix.parquet`, then `python tools/truth_hallumix.py emit --extracted evals/truth/hallumix/extracted_claims.json`; verify with `bin_truth_verify.exe --binary`. Template path: validate each filled template with `python tools/truth_extract_validate.py`.
- `evals/truth/demo/conventions_demo_template_filled.txt` →
  `conventions_demo_template.tl` (+ `conventions_demo_template_manifest.tsv`)
  — the Phase C2 twin of the conventions demo (Sep 23, 2026): the same corpus
  expressed through the extraction-template contract, whose emitted fact body
  is byte-identical to `conventions_demo.tl`. Regenerate with
  `python tools/truth_extract_validate.py evals/truth/demo/conventions_demo_template_filled.txt evals/truth/demo/conventions_demo_template.tl --doc-texts evals/truth/demo/conventions_demo_doc_texts.txt`.
- `evals/truth/**/verify_grades_*.jsonl` + `evals/truth/demo/conventions_demo_grades.jsonl`
  — the per-claim grading export (schema `truth-grades/1`, design §4.16):
  machine-generated by `truth_verify --grades`, validated by
  `tools/truth_grade_check.py` (which cross-checks it against the results CSV).
- `evals/truth/demo/_ordering_demo.csv` + `_ordering_demo_ordering.txt` →
  `_ordering_demo_ingest.tl` (+ `_ordering_demo_ingest_manifest.tsv`,
  `_ordering_demo_ingest_{results,summary}_s23.*`) — the C1 twin of the
  ordering demo (Sep 28, 2026, C3): the same content as
  `_ordering_demo.tl` (template path) whose fact body is byte-identical, and
  whose results CSV is byte-identical. Regenerate with `python tools/truth_ingest.py
  evals/truth/demo/_ordering_demo.csv evals/truth/demo/_ordering_demo_ingest.tl
  --ordering evals/truth/demo/_ordering_demo_ordering.txt`.
- `evals/truth/constitution/` — **the convention-authority corpus** (Oct 3,
  2026): `constitution_template_filled.txt` → `constitution.tl` (15 claims,
  5 SourceRank declarations, 13 classes, 153 doc-text chunks;
  internal-attestation manifest + results/summary/grades in the folder;
  audit 15/15, zero findings, grade gate 376/0). Regenerate with
  `python tools/truth_extract_validate.py
  evals/truth/constitution/constitution_template_filled.txt
  evals/truth/constitution/constitution.tl --doc-texts
  evals/truth/constitution/constitution_doc_texts.txt`; the grounding memo
  `constitution_grounding.md` cites every declared row to a provision.


  (machine-generated by `truth_bench.c`; regenerate, don't copy).
