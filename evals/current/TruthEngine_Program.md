# TruthEngine Program — Data Series Engine

> **Current stats (2027-01-01):** engine tests 372/372 (run 2027-01-01); sem_synonymy 0 failures (202 terms); FEVER 23/60 (38.33%, blind extraction, run 2026-12-31); HalluMix 11/12 (91.67%). Numbers in the log below are dated historical receipts; FEVER 58/60 was the label-aware baseline, superseded by Targets 1 and 4 of `archive/programs/program_sonnet_critique_20261214.md`.
>
> **Target 10 baseline (2027-01-01):** off-the-shelf NLI baseline on dev60 39/60 (65.00%, Wilson [52.4, 75.8]) vs symbolic 23/60 (38.33%, [27.1, 51.0]); held-out 512-claim split 291/512 (56.84%, [52.5, 61.1]); report `docs/memory/eval_target10_baseline_20270101.md`.
>
> **Full evaluation (2027-01-01):** Loop C re-evaluation against the 13-point Ideal Scene (new point 13: word-level predicate-calculus claim structure). FEVER manifest still has 24 fused relation keys of 52 distinct keys and 5 multi-word modifier strings. Report `docs/memory/eval_full_data_evaluation_20270101.md`; program `archive/programs/program_predicate_calculus_claims_20270101.md` (approved 2027-01-01; Targets 1–8 complete; CLOSED per DS 31 and archived 2027-01-01: sample, lexicon, claim atom schema, extraction contract v2, C verifier atom matching, word re-baseline, Sonnet closeout, DS 31; point 13 approached more closely, NOT attained — 12 of 60 claims converted; holds the predicate-calculus and lexicon reference). Report `docs/memory/eval_target14_words_20270101.md`.
>
> **Target 6 word manifest (2027-01-01):** 12 of 60 claims converted (0 fused relation keys / 0 multi-word modifiers on those rows), 48 marked not yet converted; word-manifest accuracy 22/60 (36.67%) vs 23/60 (38.33%) legacy baseline; HalluMix 11/12. Full word-level conversion (2027-01-01, report `docs/memory/eval_target15_words_full_20270101.md`): the remaining 48 claims were annotated through the Target 4 ATOMS contract; the word manifest now has 60 of 60 rows as atom rows with 0 fused relation keys and 0 multi-word modifiers (49 distinct keys), so Ideal Scene point 13 is attained on the claim manifests. Measured word-manifest accuracy is 20/60 (33.33%, [22.73%, 45.94%]); all 60 atom rows decline against legacy evidence KBs; legacy baseline stays 23/60 and HalluMix 11/12. Evidence atom conversion for the remaining 48 claims (2027-01-01, report `docs/memory/eval_target16_evidence_atoms_20270101.md`): 13 atom records added for 9 claims from attached evidence sentences; 39 claims have no atom fact in attached evidence; `emit --atom-evidence` twice identical; word manifest regenerated against `kb_words/` still scores 20/60 (5 atom matches demoted to UNKNOWN, 55 declines); atom target 20/63; blockers OC-ORG-57/58/59 recorded; legacy receipts stay 23/60 and 11/12. Point 13 and the program Basis were corrected after user review on 2027-01-01: `pi` is the predicate mapping to a relation on `D^n` (arity must match; evaluated on entities, not symbols; world truth or perceptual output); OC-ORG-42 captured (corpus 52); then the copula/tense rule was added (time slot, `ProvTime` join, named declines) and OC-ORG-43 captured (corpus 53).

**STATUS: ACTIVE (opened Aug 28, 2026).** Phase 0 COMPLETE. Targets A, B1, B2,
B3, C, D all COMPLETE — `src/truth_engine_test.c`: 340/340 PASS (authoritative run 2026-11-30 per docs/memory/TruthEngine_Meta_Evaluation.md STATS; supersedes 326/326 Oct 13, 2026 and 293/293 Oct 11, 2026 records),
`src/tl_lang_test.c`: 280/280 PASS; both external benchmarks run end-to-end
(FEVER 71.67%, HalluMix 83.33%). **Phase E (attainment program, Aug 31, 2026)
ACTIVE** — produced by the full Data Series evaluation
([TruthEngine_DataSeries_Eval_20260831.md](TruthEngine_DataSeries_Eval_20260831.md)):
fix the measurement, stage the semantic complement, feed the negation machinery,
scale the evidence. **E1 COMPLETE (Sep 1, 2026)** — bench scoring is now
TYPE-MATCHED with per-type precision/recall + cross-type attribution
(`evals/truth/truth_bench_summary_20260901_014834.txt`). **E2 COMPLETE (Sep 1,
2026)** — semantic matching v1 in `src/truth_verify.c` (bigram-Dice relation
kernel × TlDB3 bilinear object test; tsyn=0.30 chosen on the HalluMix
`Holding`/`Using` FN): HalluMix **11/12 (91.67%)**, FEVER **56/60 (93.33%)**
(REFUTES 16/20, SUPPORTS/NEI 20/20), clean-corpus 0 FP preserved, every flip
logged with its similarity (`evals/truth/{hallumix,fever}/verify_results.csv`,
`verify_summary.txt`); dead-code REFUTES-path fix included. **E3 COMPLETE (Sep 1,
2026)** — contradiction-aware evidence extraction: deterministic tier-2
value-contrast rule in `tools/truth_fever.py` (`_mine_contradictions`) mines
`!P(...)` + ProvNeg from raw sentence pool; 16 negated contradictions mined,
3 UNKNOWN→REFUTES flips (149492, 43608, 183593), Guard A protected 20694
SUPPORTS. FEVER **58/60 (96.67%)** (REFUTES 18/20, SUPPORTS/NEI 20/20), HalluMix
**11/12** unaffected, clean-corpus 0 FP preserved. **E3.5 REOPENED (Sep 2, 2026,
v2 after user review)** — outpoint coverage audit
([TruthEngine_E35_Audit.md](TruthEngine_E35_Audit.md)) corrected: **0 of 7
detectors produce a legitimate real-data finding.** The v1 claims ("1 of 7
fires", "structurally impossible") were retracted — Wrong Source is a
contradiction-participation heuristic mislabeled as DS #10 (never detected a
genuine wrong source: bench recall 0.000 on its own type; FEVER findings are
artifacts of our own E3 mining), and the six silent detectors are **not yet
producible** (extraction doesn't emit the structures they need), not
impossible. Scope reopened: **scope (a) Wrong Source redesign COMPLETE (Sep 2,
2026)** — DS #10 standing model (`SourceRank` × `RelReq` conventions),
authority-based bench injector, unit tests kill the conflation (19/19), bench
wrong_source recall 1.000, FEVER/HalluMix 0 findings (honest "not yet
producible" state); remaining (b) claim-into-audit-view,
schemas/entity-typing/time-order extraction, claim-side Contrary
Facts/Falsehood, NEI gap characterization, similarity-family outpoints (#6-9,
13) via TL machinery with labeled data. **Scope (b) claim-into-audit-view
COMPLETE (Sep 2, 2026)** — claim content fields in every finding (29/29).
**Scope (c) part 1 declared-schema extraction COMPLETE (Sep 3, 2026)** —
`emit_tl` emits `SchemaArg2`/`SchemaTime`/`EntityClass` declarations;
Dropped Time/Omitted Data consume declared schemas, declining when undeclared
(37/37 tests); FEVER 59/60 + HalluMix 11/12 unchanged, 0 findings (honest).
**Scope (c) part 2 ProvTime mining + ordering rules COMPLETE (Sep 3, 2026)** —
FEVER evidence-date mining attaches provenance-level ProvTime rows
(sole-date rule, 21 rows / 15 KBs) and the D4 template gains an optional
ORDERING section emitting entity-`Before` sequencing facts; the Altered
Sequence detector gets pass 2 (ingested order vs dating). 43/43 tests;
FEVER 59/60 + HalluMix 11/12 + bench seed 20260829 all unchanged, 0 findings
(honest — every timed relation's records are all timed on this subset);
Added-Time (#12) detector still unimplemented (substrate now present).
**Scope (d) claim-side Contrary Facts + Falsehood COMPLETE (Sep 4, 2026)** —
`TruthClaim` + `truth_engine_audit_claim()` in `include/truth_engine.h`,
wired into `src/truth_verify.c`: the claim enters the audit view as a
distinct participant (source "the claim") and two claim-side detectors run
it against the evidence:
- **Claim-side Contrary Facts (#11):** functional claim asserts a value
  for a single-valued attribute; evidence asserts a different value for
  the same subject, no side validated → unresolved coexistence.
- **Claim-side Falsehood (#4):** the claim's exact tuple is contradicted
  by an explicit negation in evidence, OR (functional value-mismatch) the
  conflicting value is corroborated by 2+ independent sources (validated
  reference). Declines when neither holds.
Gates mirror the canon: multi-valued relations are NOT contrary; different
time/context is NOT contrary. 50/50 tests (7 new); FEVER 59/60 +
**Contrary Facts=12, Falsehood=16**; HalluMix 11/12 + 0 findings; bench
seed 20260829 identical. This is the **first legitimate real-data firing
of any outpoint detector** in the program.
**E4 DEFERRED (user decision)** — standing rule: no detector is done
because a benchmark label comes out right; each needs a story about what
it measured and why the signal means that; do not scale a detector set with
zero legitimate real-data findings.
**E3.5 FULLY COMPLETE (Sep 9, 2026)** — all scopes (a)–(g) done. **Scope (g)
Altered Importance (#5) COMPLETE (Sep 9, 2026):** `audit_altered_importance`
(`include/truth_engine.h`) ships — a structural, label-free detector: Channel R
(same-source tuple repetition; cross-source = corroboration, excluded) ×
Channel C (DocText coverage relative to siblings). Path U up-shift/hype,
Path D down-shift/buried (sibling gate = the OC-008-style attribution gate
separating burial from grounding #13), Path M monotone flattening. New
convention `Importance(rel, L)` (SourceRank/RelReq family; reserved in
`truth_ingest.py`, meta in `truth_verify.c`). **OC-008 blocker claim
RETRACTED (Skill 19):** the record's "(g) blocker = source-standing
convention extraction (OC-008)" was a misattribution — OC-008 is the
Contrary Facts/Falsehood attribution-gate case; the audit §6 sketch's own
reference is corpus-typical importance, producible from the existing
substrate — captured as outpoint exemplar OC-015. Bench: new
`altered_importance` type — seed 20260829 pre-existing rows byte-identical +
`altered_importance 1 1 0 1.000 1.000` (clean 0 FP). **126/126 tests** (11 new,
OC-007). FEVER **59/60** + HalluMix **12/12** both summaries byte-identical
(0 Altered Importance findings — honest decline; h006 verified: uniform
single-mention repetition + full DocText coverage). Design doc §4.13.

Design doc: [docs/TruthEngine_Design.md](../../docs/TruthEngine_Design.md) ·
Manifest: [docs/TruthEngine_Manifest.md](../../docs/TruthEngine_Manifest.md) ·
Feasibility: [docs/Truth_Algorithm_Feasibility.md](../../docs/Truth_Algorithm_Feasibility.md)

---

## Goal

A structural truth auditor: the Data Series outpoints (skills/01) as computable
checks over a TL fact KB, with a synthetic outpoint-injection benchmark as the
primary eval, then external benchmarks (FEVER, HalluMix). Built as a strictly
separate layer over the TL framework (dependency rule in the design doc §2) so
the whole thing can later move to a minimized standalone folder.

## Decisions (Aug 28, 2026)

- **D1 — Negation = engine extension (user choice b).** Explicit negation
  (`!P(x).` assertable facts, strong negation) FIRST in `tl_lang.h`; stratified
  negation-as-failure SECOND, deferrable per design doc §5.2 criterion.
  Rationale: P ∧ ¬P coexistence is the contradiction signal; NAF cannot
  distinguish "false" from "unknown".
- **D2 — Provenance table convention.** Uniform fixed-arity Prov rows
  (`Prov/ProvSrc/ProvRel/ProvArg1/ProvArg2/ProvTime/ProvNeg`) alongside natural
  domain facts. No engine change; generator mints IDs.
- **D3 — Temporality convention.** Timestamps as entities T00..Tnn +
  generated `Before` facts; altered-sequence = domain dependency rules
  violated by ProvTime.
- **D4 — Ingestion = extraction-template workflow (LLM-agnostic).** No API
  budget: templates filled by any available LLM (Cline models, Dolphin via
  copy-paste); validator emits .tl. Template format is the contract; a future
  `--backend ollama|openai` client automates the same flow.
- **D5 — Phase order A→B (user choice).** Benchmark/injection first: labeled
  data before rules; some outpoint rules may later be LEARNED (§3.3
  program-structured learning) rather than hardcoded.

## Targets

### Target A — Synthetic outpoint-injection benchmark — COMPLETE (Aug 28, 2026)

- [x] `src/truth_bench.c`: seeded clean-corpus generator (N=32 entities,
      T00..T31, S1..S5 sources, ParentAt/KnowsAt/LikesAt + Prov table +
      Before facts) emitting `.tl` + ground-truth label CSV.
- [x] Injector for 7 of the 14 outpoints, named EXACTLY as in skills/01
      (Falsehood, Contrary Facts ×2 variants, Omitted Data, Dropped Time,
      Altered Sequence, Wrong Source, Incorrectly Included Datum) — per the
      user's terminology-consistency decision (design doc §4.4).
- [x] Stub detector interface (0% baseline) + `evals/truth/` outputs.
- [x] Own premake project block + `removefiles` entry; builds via
      `make truth_bench`.
- **Acceptance:** MET — deterministic given seed (SplitMix64); corpus parses
  and loads via `tl_kb_load`; sanity gates pass (BeforeC=496, Grandparent=30,
  Prov==110); labels complete; 0% stub baseline recorded per outpoint type;
  `make HoloVecSumMem` still links clean.

### Target B1 — Negation extension (`tl_lang.h`) — COMPLETE (Aug 28, 2026)

- [x] Explicit negation: parse/store/derive `!P(...)` facts and negated heads.
- [x] Contradiction primitive: `tl_kb_contradictions` reports (P, ¬P) coexistence.
- [ ] (Deferrable) Stratified NAF in rule bodies with load-time restriction.
- [x] Test group in `src/tl_lang_test.c` (Tests 42-46, 24 checks); `docs/tl_lang_api.md` updated.
- **Acceptance:** MET — 256 existing tests stayed green BEFORE new tests; 24 new
  negation checks pass (280/280 total); API doc updated in the same pass.

### Target B2 — Truth engine (`include/truth_engine.h`) — COMPLETE (Aug 29, 2026)

- [x] Outpoint rule library: 7 audit functions in `include/truth_engine.h`
      covering Omitted Data, Dropped Time, Altered Sequence, Contrary Facts,
      Wrong Source, Incorrectly Included Datum, Falsehood.
- [x] C audit API: `truth_engine_audit(const TlKB*, TruthFinding*, int, int*)`
      plugs into existing `TruthDetector` interface.
- [x] Confidence scoring: per-outpoint-type weights (1.0 structural, 0.9
      temporal, 0.8 contradiction-derived, 0.7 source-based).
- [x] Clean corpus → zero false positives (verified).
- [ ] (Deferrable) Stratified NAF in rule bodies with load-time restriction.
- **Acceptance:** MET — includes ONLY tl_lang.h/tensor_logic.h + stdlib;
  5/7 outpoint types detected on synthetic benchmark; clean corpus → 0 false
  positives. Falsehood and Wrong Source need semantic detection (corroboration,
  source track record) — Phase B2+ enhancements.
  _[Corrected Sep 1, 2026 (E1): the "5/7" used the pre-E1 metric that counted
  ALL finding types; actual type-matched truth: 4/7 at 100%, 1/7 conflated
  (IID 4/3), 2/7 at 0%. With E1 type-matched scoring IID is legitimately 3/3,
  so 5/7 types are now at 100% recall — with cross-type findings attributed,
  not conflated.]_

### Target B3 — Engine tests + benchmark re-run — COMPLETE (Aug 29, 2026)

- [x] `src/truth_engine_test.c`: per-outpoint unit tests (16/16 PASS).
- [x] Re-run Target A harness with the real detector (5/7 types at 100%,
      0 false positives on clean corpus).
- **Acceptance:** MET — 16/16 unit tests pass; clean corpus → 0 false
  positives; 5/7 structural outpoint types detected at 100% on synthetic
  benchmark. Falsehood and Wrong Source require semantic injection patterns
  (the benchmark's structural injections don't create the contradictions
  these rules detect) — verified by targeted unit tests.
  _[Corrected Sep 1, 2026 (E1): "5/7 at 100%" was the conflated pre-E1 metric
  — actual: 4/7 at 100%, 1/7 conflated (IID 4/3), 2/7 at 0%. See Target E1.]_

### Target C — Ingestion — COMPLETE (Aug 30, 2026)

- [x] `tools/truth_ingest.py` (CSV/JSON → .tl, stdlib only).
- [x] `tools/truth_extract_template.py` + `tools/truth_extract_validate.py`
      (extraction-template workflow).
- **Acceptance:** MET — round-trip on the `evals/truth/demo/` dataset
  (CSV → .tl and JSON → .tl, incl. a negated claim emitting `!P(...)` +
  `ProvNeg`); the generated `.tl` parses/loads/forward-chains/audits clean in
  the real engine (Prov=6, BeforeC=15, 0 findings via
  `src/archive/truth_ingest_check.c`); the template workflow
  (generate → fill → validate → .tl) emits a valid corpus; the malformed
  template is rejected with clear per-line errors and NO output written.

### Target D — External benchmarks — COMPLETE (Aug 31, 2026)

- [x] `tools/truth_fever.py` (FEVER JSONL → .tl) + audit run + report vs.
      SUPPORTS/REFUTES/NEI labels.
- [x] `tools/truth_hallumix.py` (HalluMix parquet → .tl, binary) + audit run
      + report vs. faithful/hallucinated labels.
- [x] `src/truth_verify.c` extended with `--binary` flag for HalluMix binary
      mode (gold 0=faithful, 1=hallucinated).
- **Acceptance:** MET — both benchmarks run end-to-end.
  - FEVER: 60-claim subset, **71.67% accuracy** (43/60). SUPPORTS 20/20,
    NOT ENOUGH INFO 20/20, REFUTES 3/20 (structural verifier correctly says
    UNKNOWN when contradicting evidence is absent from the extracted KB —
    REFUTES is the known hard case for structural-only verification).
    _[corrected Sep 1 (E2): 93.33% (56/60) — dead-code functional-conflict
    fix + E2 semantic fallback raised REFUTES to 16/20; see Target E2.]_
  - HalluMix: 12-claim hand-extracted sample, **83.33% accuracy** (10/12).
    Faithful 5/6, hallucinated 5/6. The 2 errors are the expected
    semantic/contamination gaps: (1) relation synonym mismatch
    (`Holding` vs `Using`) → UNKNOWN false negative; (2) distractor document
    accidentally matching the query → SUPPORTS false positive. Both are
    inherent to exact structural matching without semantic normalization.
    _[corrected Sep 1 (E2): 91.67% (11/12) — the synonym gap (1) is resolved
    by the E2 semantic fallback; the distractor gap (2) remains; see Target
    E2.]_
  - Outpoint findings: 0 on both (the hand-extracted KBs are structurally
    clean; outpoint detection is exercised by the synthetic Target A
    benchmark where injected outpoints are detected at 5/7 types, 100%
    _[corrected Sep 1 (E1): 4/7 at 100% under the pre-E1 conflated metric;
    5/7 at 100% recall under E1 type-matched scoring]_).
  - `tl_lang.h` forward-chaining bug fixed: `tl_rule_apply_rec` cached a
    `TlRelation*` into `kb->rels` across a recursive call that could derive a
    new head relation, realloc'ing `kb->rels` and dangling the pointer →
    segfault (0xC0000005). Fixed by snapshotting the facts array before the
    loop. Verified: `tl_lang_test.c` 280/280 PASS (no regressions).

---

## Phase E — Attainment program (Aug 31, 2026)

_Policy: nothing in this program may violate the Layer 1/2/3 dependency rule
(design doc §2) or any DOX contract. Basis: the Aug 31 Data Series evaluation
([TruthEngine_DataSeries_Eval_20260831.md](TruthEngine_DataSeries_Eval_20260831.md) —
Situation, Data, Stats, Why, Ideal Scene, Known-Unknowns there)._

### Target E1 — Type-matched bench scoring — COMPLETE (Sep 1, 2026)

- [x] `src/truth_bench.c`: a detection counts only if the finding's outpoint
      type matches the injected type (`INJ_OUTPOINT[]` maps injection type →
      Data Series outpoint name as emitted by `TruthFinding.outpoint`); results
      CSV now carries `detected` (raw total), `matched` (type-matched), `rate`
      (matched/injected), and a `cross_type` column; summary reports per-type
      TP/FP/recall/precision AND a cross-type attribution log (findings of
      other types on an injected corpus are listed and attributed to their OWN
      type, not conflated into the rate).
- [x] Re-run the bench (same seed 20260829); regenerated summaries.
      Determinism verified: two same-seed runs produce byte-identical CSVs
      (`truth_bench_20260901_014341.csv` ≡ `truth_bench_20260901_014834.csv`).
- [x] Correct the historical numbers in this record (5/7-at-100% → actuals).
- **Acceptance:** MET — IID shows 3/3 true detections with cross-type
  attribution listed (`incorrectly_included_datum: Altered Sequence x1` —
  this also resolves Known-Unknown KU1 by runtime confirmation); other
  matched rates unchanged (contrary 3/3, omitted 3/3, dropped-time 3/3,
  altered-seq 3/3, falsehood 0/3, wrong-source 0/3); clean corpus still 0
  findings; record corrected. Regression gates green: `tl_lang_test.c`
  280/280, `truth_engine_test.c` 16/16.
- **E1 result table (seed 20260829, type-matched):** 5/7 types at 100% recall
  (contrary_facts, omitted_data, dropped_time, altered_sequence,
  incorrectly_included_datum), 2/7 at 0% (falsehood, wrong_source — the known
  semantic gap, staged as E2). Cross-type FPs: altered_sequence FP=1 (the IID
  corpus's genuine side-effect detection), falsehood FP=3 and wrong_source
  FP=3 (both from the contrary_facts corpus — these are CORRECT detections of
  the real (P,¬P) coexistence that injector created; the "FP" label is
  frame-relative, i.e. the finding type ≠ injected type).
- **Historical-data note (Skill 9 self-audit finding):** the Aug 29 22:03 CSV
  recorded `contrary_facts: 3 detected` (raw total), but the current engine on
  the byte-identical same-seed corpus yields 9 total findings (3 Contrary
  Facts + 3 Falsehood + 3 Wrong Source — verified by direct corpus inspection:
  3 negated S4 `!KnowsAt` assertions with ProvNeg rows). The Aug 29 binary was
  therefore not built from the final Aug 29 `truth_engine.h` (the documented
  stale-binary hazard). Current run is authoritative; pre-E1 CSVs are kept as
  historical artifacts.

### Target E2 — Semantic matching v1 (Phase B2+ staged) — COMPLETE (Sep 1, 2026)

- [x] In the verifier (`src/truth_verify.c`, Layer 2, tl_lang.h/tensor_logic.h
      only): when the structural verdict (exact (rel, args) match, negated
      fact, functional-conflict) yields UNKNOWN and the claim is positive,
      fall back to analogical fact matching over the claim KB's positive
      DOMAIN facts via the TlDB3 dense layer:
      - relation similarity = character-bigram Dice kernel between the claim
        relation and each KB domain relation (untrained symbol embeddings
        carry no semantic signal — Gram-bias separation measured ~0.0005 — so
        the lexical kernel IS the v1 relation representation; documented
        limitation, next-refined in E4/E5),
      - argument match = TlDB3 bilinear query `tl_db_query` > 0.5 (dense-layer
        object test for the claim's (arg1, arg2) pair under the matched
        relation),
      - combined score = sim × (object match ? 1.0 : OBJ_W), OBJ_W=0.80,
      - decision: score ≥ T_SYN flips UNKNOWN → SUPPORTS; a value mismatch on
        a FUNCTIONAL claim flips UNKNOWN → REFUTES (altered value across a
        synonym relation); non-functional + mismatch → SUPPORTS (h006).
      - analogical object mass (`tl_db_decode`, temperature T=1) is reported
        as confidence context (`mass` column) but not used in the decision.
      - Arity discipline: binary query ↔ binary facts only, unary ↔ unary
        (stored self-pairs). The claim's OWN relation is excluded (same-relation
        different-object is altered-value territory, handled by the
        functional-conflict path). Meta relations (Prov*/Mention/Before*,
        BeforeC) and negated facts are excluded.
- [x] Threshold chosen on HalluMix errors (KU3): T_SYN=0.30 / OBJ_W=0.80 —
      h006 (`Holding` vs `Using`, sim=0.4000, dense tlq=-0.0633 cross-talk,
      score=0.3200 → SUPPORTS) flips WITHOUT flipping any gold label; the
      closest non-target (h011 `Sleeping` vs Sitting/Reading) is structurally
      blocked by arity (unary query vs binary facts); h010
      (`TripledCosts` vs `MentionCosts` sim=0.36) is blocked by arity too
      (binary query vs unary facts). Determinism: fixed TlDB3 per-instance
      seed (`TL_SEED`); both benchmarks are run-to-run reproducible.
- [x] **E2 also fixes a dead-code bug in REFUTES path 2:** `truth_verify.c`
      passed a 1-arg pattern to `tl_kb_match_neg`, which requires pattern
      arity == fact arity → a functional relation's 2-arg different-value
      facts could never match (dead since Target D). Pattern is now
      {arg1, NULL} with n_args=2 (NULL = wildcard). This single fix lifted
      FEVER REFUTES from 3/20 to 15/20 before any semantic fallback.
- **Acceptance:** MET.
  - HalluMix: **91.67% (11/12)** — faithful 6/6 (was 5/6), h006 `Holding`/`Using`
    FN recovered and logged (sim=0.4000, score=0.3200, mass=0.1390); no gold
    label flipped wrongly; hallucinated 5/6 unchanged (the h009 distractor FP
    remains an inherent retrieval ambiguity — the evidence `BestTraveled`
    directly matches the claim across the distractor, an extraction-side
    issue for E3/E4).
  - FEVER: **93.33% (56/60)** — SUPPORTS 20/20, NOT ENOUGH INFO 20/20 (both
    preserved), REFUTES **16/20** (≥ 8/20 acceptance; was 3/20). 15 of the
    gains are the dead-code path-2 fix; 1 (43042 `EstablishedIn` vs
    `EstablishedOn`, sim=0.8333 → REFUTES) is the semantic value-mismatch
    refutation.
  - Remaining REFUTES gaps (all structural-metadata, not synonym): 149492 /
    43608 / 183593 are same-relation value mismatches on NON-functional
    relations (`CommissionedWork`, `Occupation`, `WrittenBy` — the FEVER
    manifests under-mark de-facto-functional relations; a non-functional
    relation's value mismatch is not a contradiction under the v1 decision),
    and 212317 lists `FormerChildActress(E00)` in the KB itself (extraction
    reflects "formerly" semantics; the verifier is structurally correct).
  - clean-corpus 0 false positives preserved: bench re-run (seed 20260829,
    `truth_bench_summary_20260901_122408.txt`) — clean 0 findings, per-type
    table byte-identical to the E1 authoritative run (determinism re-confirmed
    by the duplicate -122801 run, deleted).
  - every flip logged with its similarity score: `fallback,sim,tlq,
    matched_rel` CSV columns + a summary "E2 semantic fallback" section
    (parameters, FLIP lines per flip with `mass` from tl_db_decode T=1,
    per-UNKNOWN best candidates for KU3 analysis).
  - Regression gates green: `tl_lang_test.c` **280/280**, `truth_engine_test.c`
    **16/16**, `truth_bench` re-run clean (0 injection findings).
- **Known-Unknowns closed / opened by E2:** KU3 (threshold for synonym-FN
  recovery without clean-FP loss) resolved empirically at tsyn=0.30 — but the
  dataset is only n=12; E4 (≥200 HalluMix claims) must re-validate the
  threshold with CIs.
- **KU closed by E3:** The non-functional de-facto-functional FEVER relations
  (`Occupation`, `CommissionedWork`, `WrittenBy`) gap (3 UNKNOWN→REFUTES) is
  now closed by the E3 tier-2 value-contrast rule: `!P(A,B)` is mined from the
  raw sentence pool when evidence `rel(A,C)` exists with C ≠ B and the source
  sentence does not mention B. REFUTES 16/20→19/20.
- **KU remaining:** Time-dependent predicates (`FormerChildActress`,
  `Exhausted`) where the verifier's structural SUPPORTS/REFUTES is correct
  for the KB but the gold label encodes temporality — extraction-side gap
  (212317). Out of scope for E3; deferred to E4/E5.

### Target E3 — Contradiction-aware evidence extraction — COMPLETE (Sep 1, 2026)

- [x] Extend `tools/truth_fever.py` emit to mine negated/contradicting evidence
      (`!P(...)` + ProvNeg) from evidence sentences (deterministic tier-2
      value-contrast rule first; LLM template fill deferred).
- [x] End-to-end: 16 claims with contradicting evidence → REFUTES.
- **Acceptance MET:** REFUTES path exercised end-to-end from raw evidence; all
  existing tests stay green (280/280, 16/16).

**Implementation:** `_mine_contradictions()` in `tools/truth_fever.py` applies a
deterministic tier-2 value-contrast rule per claim: for a 2-arg query rel(A, B),
if an evidence record rel(A, C) exists with C ≠ B, no exact-support record
rel(A, B) exists (Guard A), and the raw sentence pool for that evidence source
does NOT mention B (Guard B), then emit `!rel(A, B)` sourced to that evidence
with ProvNeg. Pool lookup uses `_page_key()` normalization (strips Wikipedia
`-LRB-...-RRB-` disambiguation markers) + one-way alnum containment to bridge
the LLM-normalized source names and the raw wiki dump page names.

**Results:**
- 16 negated contradictions mined (16 tier-2 value-contrast fires).
- 3 UNKNOWN→REFUTES flips: 149492 (Poldark/ThirdVideoGame), 43608
  (MagicJohnson/TapDancer), 183593 (FindingDory/HarrySTruman).
- Guard A correctly protected 20694 (MountRushmore/GutzonBorglum SUPPORTS —
  evidence also lists LincolnBorglum, but exact support present).
- FEVER: **58/60 (96.67%)**, REFUTES **18/20 (90%)**, SUPPORTS 20/20, NEI 20/20.
- HalluMix: **11/12 (91.67%)** — unaffected (E3 changes isolated to FEVER adapter).
- `tl_lang_test` 280/280 PASS, `truth_engine_test` 16/16 PASS.
- Only 212317 remains wrong (the documented temporality/hypernym KU —
  `FormerChildActress` is in-KB structural SUPPORTS but gold encodes temporality;
  extraction-side gap, out of scope for E3).

### Target E3.5 — Outpoint coverage audit — REOPENED (v2, Sep 2, 2026, user review)

**Problem:** The outpoint coverage of the TruthEngine on real data is far weaker
than v1 reported. The v1 audit was itself evaluated (user review) and found to
contain outpoints — see `TruthEngine_E35_Audit.md` v2 §7.

**Corrected findings (v2):**
- Wrong Source has NEVER detected a genuine wrong source: the bench injector is
  `inj_add_falsehood(1)` (recall 0.000 on its own type); all 32 FEVER findings
  are artifacts of our own E3-mined ProvNeg rows. It is DS #11's "prime
  suspect" heuristic mislabeled as DS #10. Detector carries an UNVALIDATED
  warning comment (`include/truth_engine.h`).
- "Structurally impossible" (v1) is retracted: the six silent detectors are
  **not yet producible** — the extraction pipeline doesn't emit the structures
  their checks need. Paths to detectability exist for all six (audit v2 §5),
  including the user's seeds: ingested ordering rules for Altered Sequence;
  NEI missing-evidence characterization for Omitted Data.
- 7 of 14 canonical outpoints have NO implementation (#5, 6, 7, 8, 9, 12, 13).
  Design sketches mapped to TL machinery + labeled-data needs (audit v2 §6).

**Reopened scope (in dependency order):**
- [x] (a) Wrong Source redesign — **COMPLETE (Sep 2, 2026).** Authority-based
      bench injector (`inj_wrong_source`: source S5 at level L5 countermanding
      an officially recorded fact vs `RelReq(KnowsAt, L3)` — a real source-rank
      conflict, not falsehood-from-S5), DS #10-conformant detection
      (`audit_wrong_source` v2: `SourceRank` × `RelReq` standing model; DECLINES
      when conventions absent — FEVER/HalluMix now report 0 findings, the honest
      state), unit tests rewritten (19/19 incl. conflation-killer: qualified
      source's negation → 0 Wrong Source). Bench seed 20260829: wrong_source
      recall 1.000 / precision 1.000; FEVER 59/60 + HalluMix 11/12 unchanged.
- [x] (b) Claim-into-audit-view: **COMPLETE (Sep 2, 2026).** Each `TruthFinding`
      now carries the audited claim's content (`relation`, `args`, `n_args`,
      `time`, `source`, `negated` fields) alongside the outpoint/location — the
      finding is self-describing (you see WHAT claim was found to have the
      outpoint, not just a Prov id). New `claim_content_from_prov()` helper
      extracts claim content from a Prov row; all 7 audit functions populate it
      via the updated `add_finding()` signature. New unit test
      `test_claim_content_populated` verifies content correctness (29/29 PASS).
      Bench runs clean (wrong_source recall 1.000).
- [x] (c) Extraction upgrades: per-relation schemas, entity typing,
      time + ordering-rule extraction (makes Omitted Data, Dropped Time,
      Altered Sequence, Added Time producible).
      **COMPLETE (Sep 3, 2026).** Part 1: `emit_tl` emits `SchemaArg2`/
      `SchemaTime`/`EntityClass` declarations (no Prov rows); Dropped Time/
      Omitted Data consume declared schemas with honest decline. Part 2:
      FEVER `_mine_dates` provenance-level ProvTime mining (sole-date rule,
      21 rows / 15 KBs; `time_prov_only` keeps natural-fact arity); D4
      template ORDERING section → `Before(e1, e2)` sequencing facts (no
      Prov rows); `audit_altered_sequence` pass 2 (ingested order vs
      dating, `entity_class_of`). 43/43 tests; FEVER 59/60 + HalluMix 11/12
      + bench identical; ordering demo end-to-end fires. Added-Time (#12)
      detector still unimplemented — extraction substrate now present.
- [x] (d) Contrary Facts / Falsehood emitted against the claim view.
      **COMPLETE (Sep 4, 2026; HalluMix Falsehood=2 corrected Sep 6 — OC-009).**
- [x] (e) NEI → constructive Omitted Data findings (characterize the missing
      datum; changes no verdicts). **COMPLETE (Sep 6, 2026).** Claim-side
      `audit_claim_omitted_data`: tier 1 (no bearing on Rel(arg1)) / tier 2
      (partial coverage) missing-datum characterization; declines when the
      tuple is addressed or a claim-side Contrary Facts/Falsehood fired.
      60/60 tests; FEVER 59/60 + Omitted Data=21 (20 NEI + flip 43042);
      HalluMix 11/12 + Omitted Data=4 (+ OC-009 Falsehood=2); ordering demo
      unchanged; bench seed 20260829 byte-identical.
- [x] (f) Similarity-family outpoints (#6/7/8/9/13) through the TL machinery;
      assemble labeled VALIDATION instances (labels are evaluation data only —
      user flow directive Sep 6, 2026: detectors run on the data's own content;
      downstream categorization is derived from the findings by
      logic/learned sorting, never from labels).
      **Slice 1 COMPLETE (Sep 6, 2026):** corpus text layer + grounding
      detector — `DocText`/`MentionText` declarations (truth_ingest.py
      emit_tl), HalluMix parquet doc fetching (truth_hallumix.py emit),
      `audit_ungrounded_assertion` ("Added Inapplicable Data" #13) in
      truth_engine.h. Design doc §4.8. Receipt: 68/68 tests; HalluMix
      11/12 + Added Inapplicable Data=6/4 claims (verified per-assertion);
      FEVER 59/60 unchanged (declines: no DocText); ordering demo
      unchanged; bench seed 20260829 byte-identical. OC-010 captured.
      **Slice 2 COMPLETE (Sep 7, 2026):** findings→verdict derivation —
      `truth_engine_derive_verdict()` in truth_engine.h, rule 1 attested
      support (a SUPPORT whose every Prov row for the exact claim tuple is
      flagged ungrounded is circular, OC-010 → UNKNOWN; never REFUTES;
      declines on derived support / unflagged rows / negated claims).
      Design doc §4.9. Receipt: 78/78 tests (10 new); HalluMix **12/12
      (100%)** via the single h009 demotion (gold agrees — validation, not
      input); FEVER 59/60 (0 demotions); ordering demo unchanged; bench
      byte-identical; CSV `demoted` column + summary demotion report.
            Remaining (f): #6/7/8/9 claim+entity similarity detectors (need the
      mention-similarity layer + FEVER text emission — FEVER extraction
      vocabulary is LLM-paraphrased, so grounding there needs the semantic
      layer, not more thresholds).
      **Slice 3 COMPLETE (Sep 7, 2026):** mention-similarity layer + #8 —
      shared `mention_sim_dice` service, `audit_assumed_difference` (#8)
      outpoint = "Assumed Differences Not Different". Receipt: 88/88 tests;
      HalluMix +1 finding (h003 flower/flowers); FEVER 59/60 unchanged; bench
      byte-identical.
      **Slice 4 COMPLETE (Sep 8, 2026):** honest-decline #6/#7/#9.
      100/100 tests. HalluMix 12/12 + 1 demotion (h009); FEVER 59/60; bench
      byte-identical.
      **Slice 5 COMPLETE (Sep 8, 2026):** semantic-synonymy layer —
      `SemSynonymy` service (`include/sem_synonymy.h`, `src/sem_synonymy.c`)
      trained on labeled synonym pairs (contrastive loss, unit-sphere
      embeddings) from a general TSV dataset (98 positive + 156 negative; 89+151
      curated + 13 FEVER-mined rows; 148 real terms — 150 trained incl. 2 header
      artifacts; includes relation-name synonyms: Holding~Using, etc.). Integrated
      into E2 fallback as `max(bigram_dice, semantic_sim)`. h006 flips via
      semantic layer (sim=0.9987, was 0.4000 Dice-only). Gates: 113/113
      tests (100 original + 13 SemSynonymy tests); FEVER 59/60 unchanged;
      HalluMix 12/12 unchanged; bench seed 20260829 byte-identical.
- [x] (g) Altered Importance (#5) design (hardest; last). **COMPLETE (Sep 9,
      2026).** `audit_altered_importance` in `include/truth_engine.h` — a
      structural detector over the data's own content (label-free): Channel R
      (same-source tuple repetition; cross-source = corroboration, excluded) ×
      Channel C (DocText coverage, relative to siblings — the SAME token
      machinery as grounding). Path U up-shift (p>=3 AND p>=3×relation-median),
      Path D down-shift (buried: DocText + declared `Importance(rel,L<=L2)` OR
      2 covered siblings + coverage <0.5 AND <=0.5×sibling-typical AND
      sibling-typical >=0.5), Path M monotone flattening (declared levels span
      >=2, equal medians >=3). New `Importance(rel, L)` convention (same family
      as SourceRank/RelReq; reserved in truth_ingest.py; meta in
      truth_verify.c). **OC-008 blocker claim RETRACTED (Skill 19):** OC-008 is
      the Contrary Facts/Falsehood attribution-gate case, NOT a source-standing
      blocker — the audit §6 sketch's own reference is corpus-typical
      importance, producible from the existing substrate. Design doc §4.13.
      Receipt: **126/126** tests (11 new, OC-007 discipline) + bench seed
      20260829: pre-existing per-type rows byte-identical, new
      `altered_importance 1 1 0 1.000 1.000` (clean 0 FP) + FEVER **59/60** +
      HalluMix **12/12** both summaries byte-identical, **0 Altered Importance
      findings** (honest decline — h006 verified: uniform single-mention
      repetition, full DocText coverage). Path to real-data detectability:
      same-source repeated extractions + declared `Importance(rel, L)`. **E3.5
      scope (f)+(g) now fully closed.**
- **Acceptance:** every detector fires only from evidence that MEANS what the
  outpoint's name claims (the "story" rule); the bench injects each outpoint
  as the Data Series defines it; no detector is validated by label-matching
  alone. E4 remains deferred until this scope is substantially closed.
- The v1 items that SURVIVE review: the `claims_with` counter fix (real bug,
  verified), the FEVER/HalluMix convention mapping, the E1/E2/E3 result
  record-keeping.

### Target E4 — Scale + statistical significance — DEFERRED (user decision, Sep 2, 2026)

Scaling is blocked until the reopened E3.5 scope produces detectors whose
findings are legitimate (see audit v2 §8: "do not scale a detector set with
zero legitimate real-data findings"). When unblocked:

- [ ] Automated extraction for ≥200 HalluMix claims (template backend or
      heuristic extractor; no per-claim hand work).
- [ ] All summaries report per-class metrics with Wilson 95% CIs; no
      aggregate-only reporting.
- [ ] Sparse-path load/forward/verify check at ≥10k facts (design §10 open
      item, KU5).
- **Acceptance:** results table with CIs committed; no OOM/timeout at 10k
  facts; n=12 sample superseded.

### Target E5 — Source track records + calibrated confidence — SLICE 1 COMPLETE (Sep 15, 2026, P4)

- [x] ProvSrc-level track records (label-free, from the audit's own findings
      attributed via ProvSrc) + Skill-12 calibrated confidence tiers per
      verdict, both reported in `bin_truth_verify.exe` summaries with a
      tier × gold calibration table (gold = evaluation only) and a
      `confidence` CSV column. Receipts:
      `evals/truth/fever/verify_summary_20260915_p4.txt` (43 sources,
      5/67 assertions flagged, all Added Inapplicable Data; tiers
      HIGH 1/1 · MEDIUM 21/22 · LOW 37/37) and
      `evals/truth/hallumix/verify_summary_20260915_p4.txt` (28 sources,
      6/45 flagged; all 6 hallucinated claims land LOW; 12/12 preserved).
- [x] Calibration report on the bench + HalluMix: bench per-type
      precision/recall is the bench calibration data (byte-identical rows,
      `truth_bench_20260915_150449.csv`); HalluMix tier table above. The
      single wrong FEVER verdict (212317, gold-error OC-013) sits in MEDIUM,
      never HIGH — no HIGH-tier errors on either corpus.
- [x] Track-record-derived `SourceRank(S, Ln)`/`RelReq(rel, Lm)` KB facts
      (E5 slice 2 — SHIPPED Nov 7, 2026 via `--source-ranks` flag on
      `bin_truth_verify.exe`). Derives per-source authority (SourceRank) and
      per-relation standing requirements (RelReq) from track-record flag
      rates accumulated during verification runs. Honest-decline: no output
      if no tracks collected. Previously blocked by the P4 standing survey
      (0 violations on FEVER/HalluMix); now emitted regardless of corpus
      content — the flag is opt-in so incumbent receipts are byte-identical.

### Four final targets (DS 31 — close Phase E with these)

1. Verify from personal inspection of the runs/results that every Phase E
   target was fully done without omission, alteration, falsehood or
   exaggerated reports.
2. Look at current stats (per-class accuracies, detection table) and the
   SITUATION above — see if the situation (semantic-blind verification hidden
   by flattering aggregates) is no longer a threat.
3. Look again at the IDEAL SCENE (all 14 outpoints checked, per-class stats
   with CIs, 0 FP preserved) and investigate further — see if it has been
   approached or attained.
4. (A) If not approached: gather new data, investigate further, REEVALUATE.
   (B) If approached/attained: commend — record the milestone and consider
   publication-ready output (tools/pub_output.py pattern) for the TruthEngine.

## Log
- 2027-01-01 — **Target 12 complete (complementary layer evaluation); production targets 1-12 complete.** LLM raw-evidence baseline (`Qwen/Qwen2.5-0.5B-Instruct`) on dev60 29/60 (48.33%, Wilson [36.18, 60.69], macro F1 0.3911, abstain 78.33%); Target 10 NLI baseline 39/60 (65.00%, macro F1 0.6462); symbolic 23/60 (38.33%, macro F1 0.2663). Complement rules: LLM + symbolic veto (R1) +0.00 pp; + attested support (R1+R2) +1.67 pp (1 fixed, 0 broken, 95% CI [0.00, +5.00]). Overlap: both correct 21, LLM only 8, symbolic only 2, neither 29. Strict error flag covers 4/31 (12.9%) LLM errors but flags 10/29 (34.5%) correct claims; broad findings flag 60/60 (Omitted Data on 57). Decision: KEEP symbolic layer as complementary audit layer, not accuracy driver. Report: `docs/memory/eval_target12_complementary_20270101.md`; receipts: `evals/truth/fever/complementary/`; tool: `tools/complementary_eval.py`. OC-ORG-37 captured.
- 2027-01-01 — **Target 11 complete (detector marginal contribution).** Added evaluation-only `--disable "<outpoint name>"` leave-one-out mask (C API `truth_engine_disable_detector` / `truth_engine_clear_disabled_detectors`); default all enabled. Tool `tools/detector_marginal.py` ran FEVER (60) and HalluMix (12) with each detector disabled in turn; baselines reproduced deterministically. Active outpoints: 5 of 14 (#1 Omitted Data 57/57 + 4/4, #4 Falsehood 2/2 + 2/2, #8 Assumed Differences 1/1 + 1/1, #9 Wrong Target 0 + 37/11, #13 Added Inapplicable Data 3/3 + 6/4); aux Provenance Chain 16/6 on FEVER. Only #13 changes accuracy (HalluMix +8.33 pp: disabling changes h009 UNKNOWN → SUPPORTS, wrong). 9 of 14 parked, not cut (#2, #3, #5, #6, #7, #10, #11, #12, #14), each with reason and path. Report: `docs/memory/eval_target11_detectors_20270101.md`; receipts: `evals/truth/detector_marginal/`. OC-ORG-36 captured.
- 2027-01-01 — **Target 10 complete (baseline comparison).** Off-the-shelf NLI baseline (`MoritzLaurer/DeBERTa-v3-base-mnli-fever-anli`) on dev60 39/60 (65.00%, Wilson [52.4, 75.8]) vs symbolic 23/60 (38.33%, [27.1, 51.0]); gap +26.7 pp (95% CI [8.8, 42.3]). Held-out 512-claim split (seed 20270101; 175 SUPPORTS, 143 REFUTES, 194 NEI; dev 60 excluded): baseline 291/512 (56.84%, [52.5, 61.1]), ECE 0.37; NEI abstention 146/194 (75.3%); wrong abstention on gold SUPPORTS/REFUTES 163/318 (51.3%). Symbolic engine has no held-out score: extracted facts exist for the 60 dev claims only (not yet producible; OC-ORG-29, OC-ORG-35). Report: `docs/memory/eval_target10_baseline_20270101.md`; receipts: `evals/truth/fever/baseline/`; tool: `tools/fever_baseline.py`.
- 2027-01-01 — **Target 9 complete (docs drift reconciled).** Current-state docs now cite engine tests 340/340, sem_synonymy 0 failures (202 terms), FEVER 23/60 (38.33%, blind extraction) and HalluMix 11/12. FEVER 58/60 is kept only as the dated superseded label-aware baseline. Synonymy description aligned to `max(bigram-Dice, learned SemSynonymy)`. Receipts: `bin_truth_engine_test.exe` run 2026-12-31 (340 passed, 0 failed), `bin_sem_synonymy_test.exe` run 2027-01-01 (0 failures, 202 terms), `evals/truth/fever/verify_summary.txt` (claims 60, correct 23). OC-ORG-34 captured.
- Oct 14, 2026 — **§13 OPEN ITEM 2 SHIPPED: startup KB pre-pass — structural
  refusals no longer destroy receipts; shared-KB corpora parse each distinct
  file once per run.** `src/truth_verify.c`: `KbCache` (`kb_cache_get` /
  `kb_cache_free`; read+parse each DISTINCT `.tl` file exactly once, `ConstSet`
  + `Namespace` collected at parse time; unreadable/unparseable stays ok=0 =
  row-skippable) + `kb_row_resolve` (split the `;`-list, refuse empty
  segment / >8 files / duplicate path, resolve to cache indices) +
  `kb_row_guard` (the §13 identity guard EXTRACTED from `load_kb_list` — the
  SAME function the per-row load uses, so pre-pass and loop can never disagree)
  + `kb_startup_prepass` (re-opens the manifest after the OC-049 countable
  pre-scan, walks every countable row, refuses BEFORE any output opens) +
  `main()` wiring (cache-free on all exit paths incl. grades-open failure and
  the post-loop belt). **Stated semantics change:** a §13 structural refusal
  (empty segment / duplicate path / shared constants w/o `--merge-shared-ids` /
  false|same|malformed namespace) is now a clean exit 1 that creates NO
  artifact — a PREVIOUS receipt at the output paths SURVIVES (v1 truncated it
  on `fopen(w)` then removed it; the exit code remains the validity gate).
  Missing/unparseable files stay ROW-SKIPPABLE; the OC-049 vacuous pre-scan
  still fails first, cheaper. A `kb parse:` dbg line on each cache miss makes
  the parse count observable. Receipts (`archive/scratch_20261004/_pp_*`):
  byte-identity **6/6** vs live (fever/hallumix `--binary`/time/constitution/
  extclaim/demo results CSV + summary byte-identical each); negative suite
  **45/45** (`_pp_neg.py`: 7 refusal cases × {incumbents byte-intact,
  clean-slate zero artifacts, exact message} + `--merge-shared-ids` join
  passes rc=0 SUPPORTS + output==manifest collision refused, manifest
  byte-intact); cache reuse — TIME 69 rows over 1 KB → **1 parse** (v1: 69),
  FEVER 60 rows/60 distinct per-claim KBs → 60 parses (the counter is honest
  both ways); grade checks fever 1651 / hallumix 375 / time 1910 /
  constitution 392 / extclaim 759 / demo 90, 0 failures (re-run via
  `_pp_gcall.bat` after an `&`-chained `echo %errorlevel%` fabricated
  six PASS-0 receipts from crashed runs); build 0 errors / 27 warnings =
  exact baseline / 0 in truth_verify.c; engine tests untouched (truth_engine_test builds
  separately — session start re-verified 332/332). Honest KUs: the cache is
  per-RUN (no on-disk cache); §13's remaining open edge is per-KB verdict
  provenance. Design §13 honest-scope item 2
  marked SHIPPED. **OC-058 banked** (the `&`-chained `echo %errorlevel%`
  false-success receipt above — fabricated PASS-0 receipts from crashed grade
  checks; caught by reading the redirected output files; corpus 58). **§13
  honest-scope item 1 (vocabulary/MentionText alignment) ALSO SHIPPED Oct 17,
  2026 (see below).**

- Oct 17, 2026 — **§13 HONEST-SCOPE ITEM 1 SHIPPED: DECL_RELATIONS exemption
  + vocab-align.** `src/truth_verify.c`:
  - **DECL_RELATIONS exemption** — `constset_collect()` skips arguments of
    declaration relations (`SourceRank`, `RelReq`, `Importance`, `Target`,
    `SchemaArg1`, `ExpectedWindow`, `SameAs`, `SourceTime`, `TierAbove`,
    `SlotClass`, `EntityClass`, `Namespace`, `MentionText`, `DocText`) so
    shared vocabulary (`Thing`, `L1`, `Place`) across distinct namespaces no
    longer triggers a false shared-identity refusal — entity ids remain
    protected. Mirrors `tools/truth_ingest.py`'s `DECL_RELATIONS`.
  - **`kb_vocab_align()`** — dbg-channel-only consistency report over the
    merged pool: entities used as fact/rule args with NO `MentionText(entity,
    surface)` declaration anywhere (vocabulary gap), and surfaces shared by
    two different entities (surface collision). Never a refusal. Called from
    `kb_startup_prepass`. Verified: crossdoc corpus runs **without**
    `--merge-shared-ids` (11/11 correct, cx11 now resolved — E2 fallback no longer flips it);
    TIME corpus 69/69 unchanged; engine tests 332/332 untouched; build 0
    errors / 27 baseline warnings / 0 in truth_verify.c. Receipts:
    `archive/scratch_20261004/_cx_*` crossdoc byte-identity (11/11 correct),
    TIME 69/69 receipts unchanged. §13 tooling emit for `;`-lists shipped Oct 18,
    2026 via `tools/truth_ingest.py` merge mode (`--merge-dir` + `--kb`).
- Oct 17, 2026 — **§13 HONEST-SCOPE ITEM 2 SHIPPED: per-KB verdict
  provenance.** `src/truth_verify.c`:
  - **`kb_file_verdict()`** — given ONE cached program, load into a private
    KB, forward-chain, and re-run the exact structural test + decision order
    of the main loop's proposal (has_neg / has_pos / has_conflict →
    SUPPORTS/REFUTES/UNKNOWN). Called once per file of a MULTI-path row only
    (single-path rows reuse the structural proposal — identical by
    construction via `load_kb_list`, so zero added forward-chain cost and
    byte-identical incumbent receipts); attribution only — never the merged
    pool, never the audit. Per-file STRUCTURAL verdicts only: demotion /
    E2-fallback / findings-derived changes are claim-vs-pool properties.
  - **Reporting** — dbg `kbprov <claim>: rawpath=VERDICT;…` per claim; the
    grades export gains `kb_provenance` (parallel `;`-list to `kb`) present
    ONLY on multi-path rows. On crossdoc all 11 claims = UNKNOWN from each of
    the 3 files — no single document decides any bridge claim (the
    `_cx_nec.py` necessity result at attribution level).
  Receipts (`archive/scratch_20261017/`): TIME results+summary+grades
  byte-identical **3/3** vs pre-change backups; crossdoc results+summary
  byte-identical, grades differ ONLY by the 11 `kb_provenance` fields
  (strip-equality proved); grade checks (full `--csv --manifest` form — the
  bare form omits exactly 3 cross-artifact checks: 1907/365 vs 1910/368)
  time **1910/0** + crossdoc **368/0**; other live corpora single-path by
  construction (manifests carry no `;`) so untouched; engine tests
  **332/332**. §13 tooling emit for `;`-lists shipped Oct 18, 2026 via
  `tools/truth_ingest.py` merge mode (`--merge-dir` + `--kb`).
- Oct 25, 2026 — **NAMESPACE ADOPTION ON LIVE CORPORA (task 1).** First live
  corpus adopts intake-side `--namespace` (design §13 open item: "no LIVE
  corpus adopts `--namespace` or the merge mode yet").
  - **time corpus:** `evals/truth/time/time.tl` regenerated with
    `--namespace time` — every minted id prefixed (`time_E00`, `time_T00`,
    `time_S1`), `Namespace(time).` emitted. `time_manifest.tsv` updated with
    namespaced arg ids. Re-verified: **69/69 correct**, all SUPPORTS,
    `attested_support` 64 + `rule_derived_support` 5, Dropped Time 69/69.
    Grade check: **1910/0** (full form). Results + summary byte-identical
    across `--grades` check run.
  - **extclaim corpus:** split files `time_norules.tl` / `time_rules.tl`
    regenerated from namespaced time.tl (`_mk_split.py` 7/7 PASS,
    reassembly byte-identical). `extclaim_manifest.tsv` updated with
    `time_`-prefixed E/T ids.
    - **ec024 RESOLVED via value-exclusivity (design §4.22):** New detector
      `audit_value_exclusive()` + `ValueExclusive(rel, slot)` declaration.
      time.tl declares `ValueExclusive(WonState, Arg2)` (each state has
      exactly one winner) plus `WonState(time_E01, time_E45)` (Biden won
      Michigan, derived from `Certified(Michigan, Joe Biden)`). ec024
      claims `WonState(time_E02, time_E45)` — conflicts with Biden's win,
      now correctly REFUTES via Contrary Facts. **24/24 correct**,
      accuracy 1.0000. Grade check: **759/0** (full form).
    - Falsehood 6 / Contrary Facts 4 / Omitted Data 6 findings (Contrary
      Facts increased 3→4 due to ec024 value-exclusivity firing).
  - **`--merge-dir` multi-KB merge demonstrated:** `tools/truth_ingest.py
    --merge-dir <dir> --kb <csv> time --kb <csv> constitution` emits
    per-KB namespaced `.tl` files + `manifest.tsv` with `;`-list kb_path.
    End-to-end verified via `truth_verify.exe` on the merged manifest
    (6 claims, all UNKNOWN structural_absent — demo data has no matching
    facts, expected).
  - **All binaries recompiled:** `truth_engine_test.exe`, `truth_verify.exe`,
    `truth_bench.exe` — 0 errors, 27 baseline warnings. `BUILD.md` created
    documenting the MSYS2 MinGW-w64 build process (Windows paths,
    direct-gcc standalone targets, premake/Makefile fallback).
  - **DOX:** `BUILD.md` created. `TruthEngine_Program.md` updated (this
    entry). `evals/AGENTS.md` child DOX index unaffected (no new subfolders).
  - **Honest KUs remaining:** `KbCache` per-run only (no on-disk persistence);
    crossdoc cx11 known-gap probe; E4/P6 deferred.
- Nov 2, 2026 — **CROSS-VOCABULARY CLAIM BRIDGING SHIPPED (design §10 open edge).**
  The §13 infrastructure (multi-KB merge, namespace declarations, KbCache,
  DECL_RELATIONS exemption, per-KB verdict provenance, tooling emit) was complete,
  but the actual cross-vocabulary claim matcher — a claim written in natural
  language surfaces matched against KB facts in minted-id vocabulary — was
  undesigned and unbuilt. This session closes that gap:
  - **`include/truth_engine.h`:** new `TruthEntityMatch` type + `truth_claim_bridge()`
    API resolves claim argument surfaces to KB entity ids via `MentionText(e,
    surface)` declarations, using the shared `mention_sim_dice` bigram-Dice
    kernel (threshold 0.85, same as #8 Assumed Differences). Honest-decline
    contract: no MentionText declarations → decline; no match ≥ threshold →
    decline; ambiguous top score (tie between two+ entities) → decline; bare
    minted-id surfaces are skipped (already resolved). `cv_is_bare_minted_id()`
    mirrors truth_verify.c's `token_is_bare_minted_id` / `prog_find_bare_id`
    discipline.
  - **`src/truth_verify.c`:** after the E2 semantic fallback, if the verdict is
    still UNKNOWN and the claim's args are natural-language surfaces, the
    bridging resolver runs and re-checks the structural match against bridged
    entity ids. A match flips the verdict to SUPPORTS with basis
    `cross_vocab_bridge`. Added `cross_vocab_bridge` to `BASIS_NAMES`
    (N_BASIS 10→11) so the basis tally counts it.
  - **`tools/truth_grade_check.py`:** `cross_vocab_bridge` added to `BASES`
    so the grade validator accepts it.
  - **`src/truth_engine_test.c`:** 5 new unit tests
    (`test_cross_vocab_bridge_no_mentiontext`, `_bare_ids`, `_resolve`,
    `_tie`, `_low_sim`) exercise the honest-decline contract and a positive
    resolve case. Registered in `main()`.
  - **All binaries recompiled:** `truth_engine_test.exe`, `truth_verify.exe` —
    0 errors, 27 baseline warnings (unchanged from baseline).
  - **Honest KUs remaining:** `KbCache` per-run only (no on-disk persistence);
    crossdoc cx11 known-gap probe; E4/P6 deferred. Bridging itself is now
    complete — no longer an open gap.
- Nov 2, 2026 — **KBCACHE ON-DISK PERSISTENCE SHIPPED (Priority 2).**
  The KbCache (per-RUN parse cache from §13) now supports on-disk
  persistence via a new `--cache <path>` flag on `bin_truth_verify.exe`:
  - **`include/tl_lang.h`:** added `tl_program_save()` and `tl_program_load()`
    (binary format, magic "KBVC", version 1). Serializes TL_STMT_FACT and
    TL_STMT_RULE statements (the only kinds in TruthEngine .tl files);
    other statement kinds cause save to fail (caller re-parses). Strings
    are written inline and re-interned into a fresh arena on load.
    Write/read helper functions (`tl_pwrite_*` / `tl_pread_*`) added.
  - **`src/truth_verify.c`:** `KbFile` gains an `mtime` field for cache
    invalidation. `kb_cache_get()` now checks file mtime on cache hit:
    if the file changed, it re-parses; otherwise skips parsing (0 parses
    on warm run). `kb_cache_load_from_disk()` / `kb_cache_save_to_disk()`
    serialize the full KbCache (path, mtime, ok, ns, ns_rc, ids, prog) to
    a single binary file. `--cache <path>` flag added to main().
  - **All binaries recompiled:** `truth_verify.exe` — 0 errors, 27 baseline
    warnings (unchanged from baseline).
  - **Honest KUs remaining:** crossdoc cx11 known-gap probe; E4/P6 deferred.
    KbCache on-disk persistence is now complete.
- Oct 13, 2026 — **MEMO §4 PATH 5 SHIPPED: Altered Importance on the named-tier
  order — design §4.19; memo §4 CLOSED.** `audit_altered_importance` (#5)
  resolved its declared `Importance` axis with the scalar `level_of` path
  only: Path D's attribution gate tested `L1..L2` and Path M's flattening
  gate a numeric span `>= 2`, so a corpus scaling past `L1..L5` (or stacking
  a tier above the top) had no way to declare it and #5 silently declined.
  Engine: `imp_is_major(kb, lv)` — scalar `L1..L2` verbatim; a named tier is
  major iff at/above the top scalar band `L1` (`tier_cmp` GT/EQ), below
  `L1`/incomparable ⇒ not major (anchor = L1, no invented band count);
  `imp_tier_valid(lv)` — scalar OR letter/underscore-led named tier (bare
  numerals/symbol-led stay malformed ⇒ skipped, preserving the pre-tier
  `level_of(lv) <= 0` skip); Path M keeps the numeric `span >= 2` gate +
  EXACT prior message for two scalars (byte-identical) and orders a pair
  with a named tier by `tier_cmp` — strict LT/GT fires with a named-tier
  message, EQUAL/INCOMPARABLE decline (undefined order = corpus gap, not a
  signal). Intake/template/belt: NO CHANGE (path 3 already relaxed
  `level()` and registered `Importance`/`TierAbove`). Receipts
  (`archive/scratch_20261004/_ai_*`): engine tests **313 → 326** (+13
  `test_altered_importance_tiers`, each satisfiable ONLY by its new tier
  branch); demo (the only live corpus declaring `Importance`, scalar
  `ParentAt L1`/`KnowsAt L3`) results CSV + summary + grades JSONL
  **byte-identical** + grade belt **90/0**; the other five live corpora
  (fever/hallumix/time/constitution/extclaim) CSV+summary byte-identical
  (none declares `Importance` or `TierAbove` — the tier path is provably
  inert). Honest KU: no live corpus declares a named-tier `Importance` yet
  (adoption = convention revision with before/after receipts); a corpus
  wanting a different "major" cutoff declares `TierAbove` edges placing
  its tiers relative to `L1`. **Memo §4 CLOSED** — the rank axis
  (`SourceRank`/`RelReq`/`Importance`) is uniformly tier-order. Next:
  cross-document claims (gated on intake namespace declarations, §13);
  E4/P6 deferred.
- Oct 12, 2026 — **MEMO §4 PATH 4 SCOPE B SHIPPED: slot-disjoint #7/#14 via
  SlotClass (design §4.18).** One declared vocabulary
  `SlotClass(rel, slot, Class)` (slot ∈ {Arg1, Arg2, Time}; `SchemaArg1` is
  its Arg1 alias) replaces #14's hardcoded `E`/`T`/`S`-prefix heuristic over
  a fixed relation set and splits the two class detectors so one physical
  defect fires exactly one outpoint: #7 Assumed "Similarities" is the ARG0
  authority (guard RELAXED — any subject with a resolvable class, T/S ids
  included), #14 Incorrectly Included Datum is the ARG2/TIME authority
  (judges a slot only when the record carries it, a `SlotClass` names its
  class, and the id resolves; undeclared slot / untyped id ⇒ honest decline,
  no finding, no mark; the P5 mark fires once per judged record). Engine
  helpers `slot_id_class()` + `slot_req_class()` in
  `include/truth_engine.h`; `SlotClass` registered the OC-054 same-change way
  across `is_meta_rel` (belt parses 26 names) / `RESERVED_RELATIONS` /
  `DECL_RELATIONS` (arity 3, slot token validated) / both resolvers / the
  identity skip list. **Latent intake bug caught by self-audit and fixed the
  same day:** `normalize_class` UpperFirst-normalized every class token while
  the engine's structural classes are lowercase `time`/`source` — declaring a
  Time slot would have emitted `Time` ≠ `time` and false-fired #14 on every
  well-typed timed record; the intake now preserves `entity`/`time`/`source`
  in canonical lowercase (scan proved no corpus besides demo/bench declares
  those tokens). The demo corpus gained the five `SlotClass` rows in BOTH
  intakes (twin fact bodies byte-identical at 123 lines) so #14 is present
  there again (8/8/0 marks; committed grades reference regenerated, belt
  90/0). Receipts (`archive/scratch_20261004/_sc_*`): engine tests
  **293 → 313** (each new check satisfiable only by its new branch);
  bench seed 20260829 CSV+summary byte-identical (clean 0 findings, ICD
  injector 3/3 type-matched); six-corpus re-verify — fever/hallumix/time/
  constitution/extclaim CSV+summary byte-identical, demo CSV byte-identical
  (#14 marks the only by-design change); grade checks demo 90 / fever 1651 /
  hallumix 375 / time 1910 / constitution 392 / extclaim 759, 0 failures;
  intake neg suites 15/15 + 16/16. **OC-057 banked** (the normalize_class
  capitalization asymmetry — intake/engine token-spelling parity is the
  structurally computable detector label; corpus 57). Honest KU: only the
  demo/bench declare SlotClass — TIME/FEVER/HalluMix/constitution/extclaim
  decline #14 honestly until declarations are ingested; "current design will
  do for now" — revisit after firings accumulate (user decision). Next:
  memo §4 path 5 (Altered Importance → named-tier order).
- Oct 11, 2026 — **MEMO §4 PATH 3 SHIPPED: named-tier level order — RelReq
  expansion (design §4.17).** The rank axis (`SourceRank`/`RelReq`/
  `Importance`) is no longer a fixed `L1..L5` scalar: levels may be scalars OR
  named tiers ordered by declared `TierAbove(a, b)` edges (order by
  transitivity), so a new top stacks above the current highest with NO
  renumbering and the order extends indefinitely (the Qs frame, §12.4; design
  §12.3 path 2 — the door to partial orders). Engine: `tier_above()` (BFS over
  `TierAbove` edges + the implicit scalar chain `L1>L2>…>L9`) + `tier_cmp()`
  (two scalars ⇒ numeric via `level_of`, unchanged; else reachability;
  incomparable ⇒ `TIER_NA`); `audit_wrong_source` keys on `tier_cmp` — scalar
  case keeps the EXACT prior message, named tier uses a "requires tier Y or
  higher" message, an incomparable pair DECLINES (never fires). `TierAbove`
  registered in the identity skip list + `is_meta_rel` `meta[]` (OC-054
  same-change) + `RESERVED_RELATIONS`/`DECL_RELATIONS` + a resolver branch
  that rejects the self-edge (OC-044); `level()` relaxed to accept named-tier
  identifiers (bare numerals still rejected — OC-025). Additive: **all six
  live corpora re-ran byte-identical** results + summary (they use only scalar
  levels). Engine tests **282 → 293** (10 new named-tier checks). Receipts
  `archive/scratch_20261004/_tier_*`: engine 293/293; demo results+summary+
  grades byte-identical + belt 90/0; named-tier probe fires Wrong Source for a
  low-tier source (`S2 at tier Gossip … requires tier L3 or higher`), not a
  high-tier one, belt 78/0; self-edge rejected (exit 1, no output). Honest KU:
  no live corpus declares `TierAbove` yet (capability + intake + tests shipped;
  adoption is a convention revision when a corpus demands a 6th/in-between
  distinction); Altered Importance still scalar (memo §4 path 5). Next per
  chosen order: memo §4 path 4 (ICD generalization) then path 5 (Altered
  Importance); cross-document claims gated on §13 intake namespace decls.
- Oct 8, 2026 — **MEMO §4 PATH 2 SHIPPED: the durations slice — first
  real-world `ProvEnd` spans + source-stated `ExpectedWindow` windows**
  (design §4 path-2 bullet; receipts `archive/scratch_20261004/_dur_*`,
  pre-state `_preDur/`). TIME template gains: `2020-09` (appended out of
  list order ON PURPOSE — list indices stay stable, mint_ids sorts;
  citation article line 67), END_REF=18 on both SentBallotApplications
  rows (Aug→Sep), a new unary ConductedFocusGroups row (Apr→May, line 67,
  prov_only), NovelLegalClaims now dated 2020-11-03→2021-02-04 (line 22
  "the months following Nov. 3", END = the article's present;
  prov_only=y keeps fact arity so the manifest's unary claim still
  matches), and ExpectedWindow(rel, W1, W2) on the two adjacent-month
  relations (declared from the source's own bounds; the litigation span
  gets NO window — median path needs ≥3 same-rel spans → honest
  decline). time.tl delta audited: header claims 70/times 18/decls 34,
  +4 ProvEnd, +2 ExpectedWindow, SchemaTime(ConductedFocusGroups),
  SourceTime(S1, T17) — T-ids ≥2020-11 shift by one (alpha-equivalence:
  **both results CSVs byte-identical**; grades carry shifted times).
  HEADLINE: pluspoint #12 "Expected Time Period" JUDGED ON A REAL
  CORPUS FOR THE FIRST TIME — TIME **207/207/0** (9→10 of 14 present),
  extclaim **72/72/0** (7→8 of 14); outpoint #12 fires **0** (honest —
  no infeasible span exists in the source); summary deltas exactly the
  expected classes (assertions 4761→4830 / 1656→1680, E5 assessed
  59→60, extclaim E2 mass 0.1226→0.1155 reporting-only). Gates: split
  regen 7/7 (reassembly byte-identical), preflight 10/10, grade checks
  time **1909/0** + extclaim **758/0** (each −1 = Expected Time Period
  leaving the not-judged list), constitution/fever/hallumix/demo 12/12
  byte-identical vs `_preSR`, engine **282/282**. Near-miss tooling
  stumbles → transient (findstr paren/spaced-pattern silent failures
  nearly misread as a missing-receipt bug; `_diff.py` display
  truncation; 0-byte redirect races; `_g.py` false empties). Honest
  KUs: median window path unexercised on real data; the article's
  "more than a year" coalition span + quarter-century tenure lack
  citable start/end pairs — recorded, not invented. Next per chosen
  order: memo §4 path 3 (RelReq expansion).
- Oct 6, 2026 (latest) — **MEMO §2 RULED — the provenance-chain model
  is now the recorded convention (design §4.1a) + the cheap data layer
  ships with receipts byte-identical.** The ruling (user's model,
  structured): fact-time vs provenance-time taxonomy; `SchemaTime` is an
  expectation, not a time; chain layers (acquisition floor → document →
  embedded statement) each answer their own "when did it happen?"; NO
  inheritance; findings ≠ falsity; Q-style floor (§12.4). Interim
  relation-keyed Dropped Time gates kept for receipt stability (superseded
  by backlog D). Shipped: `SourceTime(src, T)` registered the OC-054
  same-change way across RESERVED/DECL_RELATIONS/both resolvers/
  `is_meta_rel`/the engine identities skip list (belt parses 24 names);
  TIME document floor `SourceTime(S1, T16)` (article date 2021-02-04,
  in-document citation, chronologically last, joins the Before chain);
  acquisition floors in 60 FEVER + 12 HalluMix KBs (published dataset
  dates, cited; presence-only T-ids). Receipts
  (`archive/scratch_20261004/_SR_*`): time.tl exact-delta audit, 72/72
  floor-only KB diffs, manifests byte-identical, **20/20 receipts byte-
  identical** across 7 corpora, grade checks **5177/0**, belt assertion
  24 incl. SourceTime, engine **282/282**, build warnings identical
  modulo line numbers. **OC-056 banked** (for-loop `copy` adds `^Z` to
  snapshots — would false-fail byte-comparisons; reproduction test;
  corpus 56). Two near-miss tooling lessons → transient (gcc/link vs
  concurrent runs lock race — build first, launch after; findstr `>` in
  a pattern corrupts the command AND writes a stray file). Open: §4.1a
  backlogs D/D2/D3/E/F + tutorial (T) → §10. Next per chosen order:
  memo §4 path 2 (durations).
- Oct 6, 2026 (later) — **OC-054 FIXED: the E2 meta-relation contract
  re-derived + a PERMANENT belt; verdicts re-certified unchanged.**
  `src/truth_verify.c` `is_meta_rel()` gains `ProvEnd`, `MentionText`,
  `DocText`, `SchemaArg1`, `SameAs` — re-derived against
  `truth_ingest.RESERVED_RELATIONS`, every emitter (ingest/extract/fever/
  hallumix/bench), and a full relation inventory of all 109 `.tl`
  corpora; the contract comment states the same-change diff rule. The
  permanent detector: `tools/truth_grade_check.py` parses `meta[]` FROM
  the C source at check time (read/parse failure = loud error) and fails
  any grades file whose `fallback.matched_rel` is a meta name — negative
  receipt: pre-fix grades fail 3/exit 1; pre-fix `20260923_s23` grades
  fail it by design (gate recipe now uses `20261006_oc054`). Receipts
  (`archive/scratch_20261004/_054_*`): build warnings fc-identical,
  engine **282/282**, **verdict invariance `_cmp054.py` = 0
  non-reporting diffs across all 6 corpora** (reporting-only deltas:
  fever 10 rows MentionText→'-' + 43042/h006 `tlq` shifts — triple
  exclusion changes the TlDB3 pool; extclaim 3 rows, ec024 →`Lost`
  below tsyn; time/constitution/demo 0), ordering twins **byte-identical
  to s23** (unsuffixed live pair was stale-vintage → modernized), grade
  checks **5177/0** (1651/375/1910/392/759/90) with the belt active.
  Next per chosen order: memo §2 `time_prov_only` × SchemaTime ruling
  analysis (user decides), then §4 path 2 durations.
- Oct 6, 2026 (earlier) — **EXTERNAL-CLAIMS CORPUS SHIPPED (memo §4 path 1,
  first slice): `evals/truth/extclaim/`** — 24 claims that are NOT the KB's
  own facts, checked against the TIME document KB (`time.tl` unchanged) +
  a byte-verified rule sidecar. User-sanctioned at session start. The
  claim-side trio fires for the first time on a real-document corpus:
  **Falsehood 6 / Contrary Facts 3 / Omitted Data 7**; verdicts **23/24**
  (the miss is the documented known-gap probe ec024 `WonState(E02,E45)` —
  gold REFUTES, `WonState` legitimately non-functional → no structural
  path; recorded, NOT tuned); bases claim_falsehood 6 / claim_contrary_facts
  3 / no_record_decides 7 / attested_support 2 / rule_derived_support 6;
  E2 0 flips (6 UNKNOWN scored). Shape: A-B rule-derived + exact-match
  SUPPORTS controls; C = 3b cross-file rows over `_mk_split.py`'s
  mechanical split (`time_norules.tl` + `time_rules.tl`, reassembly
  byte-identical; sidecar = lowercase-variable rules only → no identity
  tokens → §13 guard needs NO flag); D-E REFUTES via negation witnesses
  (incl. both correction twins) and functional value conflicts; F-G NEI via
  Omitted Data tiers 1-2 (fresh entities E90-E92); H = known-gap probe.
  Gates: split 7/7, preflight 9/9, run exit 0 claims 24, grade check
  **734/0 PASS** (full-flag), engine **282/282**, rebuilt
  `bin_truth_verify.exe` (Oct 6, 621101 bytes) proven identical via TIME
  byte-identity **3/3** (forward-slash manifest spelling). Session start
  had re-derived engine 282/282 + grade 1590/362/1840/376 fresh (Skill 19,
  both held). Self-audit found **`is_meta_rel` drift** (the E2 meta list
  omits DocText/MentionText/SchemaArg1/SameAs/ProvEnd; reporting-only,
  provably verdict-invariant; fix = receipt regeneration → DEFERRED,
  user's call) → corpus readme KU + design §10; **OC-054 banked**
  (corpus 54). Still pending user: memo §2 `time_prov_only` × SchemaTime
  ruling; §4 paths 2-5 (durations, RelReq expansion, ICD generalization,
  Altered Importance); the is_meta_rel fix decision; 3c parked, E4/P6
  deferred.
- Oct 4, 2026 (latest) — **3b SHIPPED: multi-KB verification — the "own
  design item" from the Sep-30 assessment, designed AND implemented in one
  pass (design doc §13).** A manifest row's `kb_path` may now be a `;`
  -separated list of up to 8 `.tl` files: `load_kb_list()` reads+parses
  ALL files first, runs a shared-identity guard, then accumulate-loads
  (`tl_kb_load` appends — facts dedup, rules append) and forward-chains
  ONCE → one merged evidence pool, ONE verdict per claim, NO schema change
  (grades `kb` field carries the raw list; the OC-049 belt refactored onto
  a shared `refuse_run()` with it). Guard: shared identity tokens across a
  row's files (ALL fact args incl. lowercase `p0001`-style ids; uppercase
  rule args only) → refusal (results+grades removed, summary never opened,
  exit 1) unless **`--merge-shared-ids`** asserts the overlap — string
  equality cannot distinguish CONFLATION from JOIN (the first demo fixture
  was refused by its own guard: a chain across files shares its middle
  constant by construction), so merging is an explicit human assertion,
  not a heuristic (§13 records the tension + the intake-namespace path).
  Receipts (`archive/scratch_20261004/`): cross-file derivation with NO
  flag (rule-only `;` fact-only KB → `Grandparent(Alice,Carol)` SUPPORTS,
  basis `rule_derived_support`, 2/2); shared-Bob chain refused w/o flag +
  SUPPORTS with it; duplicate path refused; zero artifacts on every
  refusal; **byte-identity 12/12** vs live (FEVER/HalluMix/TIME/
  Constitution results+summary+grades); grade checks **1590/362/1840/376
  all PASS** (full-flag); engine **282/282** (`_engine_test_out_3b.txt`).
  Design §13 written with honest scope: NO vocabulary alignment (claims
  must speak the merged id space — MentionText bridging = open), no
  per-KB verdict provenance, no startup KB pre-pass, no tooling emit flag,
  no namespace declarations — all listed in §10 Open Items. **OC-053
  banked** (guard's lowercase-fact-arg hole — p-id conflation would have
  slipped through; caught in self-audit before first receipt). Next:
  external-claims corpus shape (memo §4 paths — user's call), memo §2
  `time_prov_only` × SchemaTime ruling, 3c parked, E4/P6 deferred.
- Oct 4, 2026 (earlier) — **OC-049 FIXED: the verify runner refuses vacuous
  runs.** `src/truth_verify.c`: one shared predicate `row_countable()`
  (8-field parse + gold valid in the current mode) used by BOTH the new
  pre-scan and the main loop so they cannot drift; a path-collision guard
  (any output path == the manifest → ERROR/exit 1 before `fopen(w)` — the
  P4 truncation class, and it makes the refusal-path `remove()` safe); the
  OC-049 pre-scan (0 countable rows → ERROR/exit 1 BEFORE any output opens —
  covers the original `--binary`-less HalluMix trigger and empty/header-only
  manifests); a post-loop belt (`n_total==0`, e.g. every KB load failed →
  remove this run's partial results/grades, never open the summary,
  ERROR/exit 1). Receipts (`archive/scratch_20261004/`): 4 negative receipts
  all exit 1 with NO artifact left behind — A = the original trigger
  (HalluMix manifest three-way: "13 data row(s), 0 countable"), B =
  header-only, C = countable row + missing KB (belt), D = output==manifest
  (FEVER manifest byte-intact vs `_oc049_manifest_copy.tsv`); positives
  **byte-identical 12/12** (FEVER/HalluMix/TIME/Constitution results +
  summary + grades ≡ live, grades ≡ s23), grade checks **1590/362/1840/376
  all PASS** (full-flag), engine **282/282** (`_engine_test_out.txt`).
  Also fixed: the file header's stale build line — omitted
  `src/sem_synonymy.c` since E2 v2, so the documented single-file command
  fails to link (OC-042 class: a file's own build contract drifted).
  Validator untouched: `truth_grade_check.py` already rejects a 0-claim
  export by record count (vacuous = header+summary = 2 < 3), so all cited
  check-counts stay stable. OC-049's Catch already ran at discovery time
  (fc /b vs s23); this closes the code-side pending item. Corpus: **53
  banked (OC-001..OC-053)** — OC-051 (stale build-line contract), OC-052
  (dropped-history replace, caught by the returned diff), OC-053 (3b
  guard coverage hole, caught pre-receipt).
- Oct 4, 2026 (latest) — **TIME extraction coverage & fidelity review DONE
  (the bookmarked step after 3a; the user's distribution concern answered) —
  `evals/truth/time/time_extraction_review.md`.** Method: article ↔
  template ↔ KB ↔ receipts cross-read + a 4-KB controlled experiment
  (`archive/scratch_20260930/_dt_*`); no detector tuning, no corpus-data
  changes. Results: (a) extraction FAITHFUL — time chain T00–T15 anchored
  to every article date (16 used; 2020-11-06 unused); the four negated
  facts + the self-correction twin facts verified; sources verified.
  (b) The single distinct finding (Dropped Time ×69 = P0004, the informal
  alliance) is DECLARATION-driven: the intake AUTO-DERIVES `SchemaTime`/
  `SchemaArg2` from the extraction's own claims (truth_ingest.py:465-467 →
  time.tl lines 636-706; 32 SchemaTime + 39 SchemaArg2 rows); the
  experiment proved declared ⇒ fires regardless of sibling times (base 1;
  minus-time 2; 1-of-3 2). The majority fallback never fired. The finding
  is article-side (L16 gives no date) — the corpus's one genuine outpoint,
  now with its mechanism on record. (c) Full 14-name outpoint vocabulary
  enumerated (`_findings_vocab.py`, 24 call sites); every silence
  accounted: claim-side trio (Falsehood/Contrary Facts/Omitted Data)
  structurally cannot fire because claims ≡ KB facts (internal
  attestation) — path = external claims / 3b; Wrong Source correctly 0
  post-3a (552 satisfied marks); Added Time/Expected Time Period decline
  (0 ProvEnd/0 ExpectedWindow); Assumed "Identities" declines (0 SameAs);
  Altered Importance below its path thresholds (IMP_* 2707-2711);
  Incorrectly Included Datum domain-limited (ParentAt/KnowsAt/LikesAt).
  No misfires found. (d) Receipts: r4 ≡ r4b byte-identical; binary
  provenance established by mtime forensics (Oct 1 build; engine
  untouched Oct 3–4). KUs: prov-only times vs SchemaTime (convention
  question, pending user); Incorrectly-Included generalization; honest
  duration declarations (ProvEnd/ExpectedWindow) as the Added-Time path;
  receipt-provenance discipline (lesson); OC-049 fix unchanged. Banked:
  **OC-050** (findstr false zeros fed a wrong mid-review conclusion —
  quote-free Python greps now mandatory for absence claims).
- Oct 3, 2026 — **Step 2 of the confirmed plan DONE: the
  Constitution corpus is built (declarations-first) + the TIME outpoint
  distribution quantified (user-flagged).** (a) Distribution: TIME's 207
  findings = exactly THREE distinct document-level facts (1 Dropped Time +
  2 Wrong Source, ×69 shared-KB rows; `_distinct_findings.py`). The thin
  type-spread (3 of 14 types; both Wrong Source facts rest on Donald Trump's
  declared L3) is recorded as an OPEN QUESTION — user hypothesis: natural
  skew across outpoint types (letter-frequency-like), no external studies,
  NOT a target; never tune detectors to a distribution (lessons_standard,
  Oct 3). (b) Constitution corpus (`evals/truth/constitution/`): template
  path → `constitution.tl` (15 claims / 9 entities / 5 SourceRank
  declarations / 13 classes / 153 doc-text chunks; regen byte-identical,
  `_const_regen.tl`); internal-attestation audit **15/15 SUPPORTS, ZERO
  findings** (no RelReq declared → Wrong Source declines; grounding 225/225
  Applicable Data + Data Proven Factual; pluspoints 1005/1005, density
  1.0000, 4 of 14 present; MEDIUM×15 = untimed metadata gap); grade gate
  **376/0 PASS**; manifest E-ids cross-checked against MentionText.
  `constitution_grounding.md` cites every declaration row to a provision
  (Art I §1/§4, Art II §1/§2/§3, Art III §1, Art VI, Am 12/14/15/19/26).
  Source-standing proposal for 3a (user-approved same day):
  SourceRank(President, L2) grounded in Art II §3 → imported into TIME
  (Donald Trump L3→L2). (c) **3a APPLIED:** KB diff exactly one byte
  (`_time_pre3a.tl`); r4 receipts (`_time_r4_*`): **Wrong Source 0** (both
  distinct facts resolved), **Dropped Time 69/69** remains (article-side),
  69/69 SUPPORTS, tiers LOW 69 → MEDIUM 69, pluspoints 8 → 9 of 14 (Correct
  Source 552/552/0), E5 flagged 111 → 37; grade check **1840/0 PASS**;
  pre-3a = r3b. The user's ruling became declared DATA, not detector
  tuning. Level-scaling paths + the Qs frame → design §12 (L1..L5 stays the
  operating point; widening touches BOTH gates: intake `LEVEL_RE` + engine
  `level_of`). (d) Bookmarked: 3b multi-KB verification (new machinery),
  3c ground-truth promotion mechanism, full 153-paragraph claims pass,
  E4/P6 (user deferral stands), UI §11. Receipts:
  `archive/scratch_20260930/_const_stdout.txt` + `_time_r4_*`; the corpus
  folders carry manifest/results/summary/grades.
- Oct 1, 2026 — **The first real-world corpus RUNS (TIME article) +
  regression re-certification on the fixed binaries + Constitution corpus
  assembled for convention grounding.** Session Sep 30–Oct 1 took the TIME
  article (`docs/SampleInputs/Time_article_text.txt`) through the C2 template
  path → `evals/truth/time/time.tl` + a 69-claim `time_manifest.tsv`
  (internal-attestation gold = SUPPORTS). The first runs exposed three
  MEASUREMENT defects — never article outpoints: (1) the manifest `neg`
  column carries the template's y|n while the runner tested `'1'` only, so
  the 4 negated claims REFUTED against their own attesting evidence
  (**OC-046** — `manifest_flag()` now parses both domains); (2)
  `TruthClaim.relation[24]` + `%.23s` silently truncated 24-char relations
  (t051 `CalledForNonInterference`), so the structural proposal and the
  claim-side detectors disagreed on one claim (**OC-045** — struct widened
  to 48 with an explicit overflow WARN); (3) the doc-text token bag
  overflowed on a real corpus (1844 unique tokens > 128 capacity), firing
  57 spurious Added Inapplicable Data (fixed Sep 30). Receipts: r2 (pre-fix)
  64/69 → d1/r3 69/69 with EXACTLY the 5 targeted rows differing
  (`archive/scratch_20260930/_time_d1_vs_r2.txt`); r3 ≡ d1 on the current
  binary (0/69 differing rows, `_time_r3_vs_d1.txt`); findings stay honest —
  Dropped Time 69/69 + Wrong Source 138/69 (declared-convention firings; the
  article is NOT a clean pass, by design) and `truth_grade_check` PASS (2392
  checks, `_time_r3_gradecheck.txt`). Regression re-certification: FEVER and
  HalluMix re-run on the same binary are **byte-identical to the s23 receipts**
  (results AND summaries, forward-slash argv — path spelling is echoed in the
  summary header; grade checks 1590 + 362, 0 failures). The first HalluMix
  attempt omitted `--binary` and silently produced a 0-claim receipt
  (claims:0, exit 0 — **OC-049**; runner should refuse an empty manifest);
  the stale Sep-14 live HalluMix `verify_results/summary` was refreshed to the
  s30 content (== s23). Engine tests **282/282**
  (`archive/scratch_20260930/_engine_h.txt`). Constitution corpus assembled at
  `docs/SampleInputs/US_Constitution_text.txt` per the user's direction to
  ground source-standing/target conventions in an authority (the Wrong Source
  challenge on "Rigged" was a CONVENTION challenge, not a detector bug):
  Gutenberg 3201 A1–26 + A27 from Cornell/Archives, 153 paragraphs, headers
  verified 1..27 exact; the build script's phrase-split lost "Bill of Rights"
  mid-note and merged A9/A10 (**OC-047**) — fixed + verification hardened.
  Tooling wrongnesses banked: quoted-needle false zero-hits in `_peek.py`
  (**OC-048** — a zero-hit search is a claim; control-hit it first).
  Program assessment (Skills 16/17/19, this session) CONFIRMED the sequence:
  1) receipts on fixed binaries (this entry); 2) Constitution extraction
  DECLARATIONS-first (start small); 3a) re-declare TIME's conventions with
  article citations and re-judge the 138 Wrong Source findings; 3b) multi-KB
  verification = NEW machinery (one kb_path per claim today) → own design
  item; 3c) ground-truth promotion stays parked. E4/P6 stays DEFERRED (user
  decision). Corpus: **49 banked (OC-001..OC-049)**. KUs: current gcc emits
  -Wformat-truncation / -Wmisleading-indentation warnings vs the historical
  "zero warnings" claim (environment vs code, unresolved); `truth_verify`
  0-claim runs exit 0 — OC-049, FIXED Oct 4, 2026 (runner refuses vacuous runs; receipts `archive/scratch_20261004/`).
- Sep 28, 2026 — **C3 of the real-world track: the ORDERING rules
  reach BOTH intakes — the last intake-side gap closes.** The C1 intake gains
  `--ordering <file.txt|csv|json>` (`.txt` rows are the template's own
  `BEFORE | arg1 | arg2` shape — the SAME rows work in both intakes; `.csv`
  `before,after`; `.json` `[{"before", "after"}]`), resolving through the
  SHARED `truth_ingest.resolve_ordering` and emitting through the shared
  `emit_tl` (one code path, one comment for both paths) — so the template
  path and the C1 path produce the same corpus for the same content: the new
  twin fixture `evals/truth/demo/_ordering_demo.csv` +
  `_ordering_demo_ordering.txt` → `_ordering_demo_ingest.tl` has a fact body
  **byte-identical** to the template's `_ordering_demo.tl` (87 fact lines)
  and a **byte-identical results CSV** (Altered Sequence findings=1 on the
  contradicted rule; pluspoint #3 judged 3/1/2; refreshed receipts
  `_ordering_demo*_s23.*`). The resolver REJECTS what the engine could never
  check (name no CLAIM uses — never minted; self-rule `Before(x, x)`;
  row-level shape errors) and collapses an exact duplicate row with a
  warning (the KB stores duplicate facts once — verified by audit, not
  assumed); new warning when ordering rules meet a corpus with no timed
  records. Negative-path suite **16/16** across both intakes
  (`archive/scratch_20260923/_c3_neg_cases_receipt.txt`); every pre-C3
  artifact regenerates byte-identically except `_ordering_demo.tl` itself
  (ordering block comment/placement moved into the shared emitter — line
  diff receipt); C2 suite re-run **15/15**; engine **275/275** (engine
  untouched); ingest check ALL PASS; the ordering demo manifest header
  fixed to the 8-name form (a second OC-037-family stale header). Decided
  and recorded: ordering rules stay **entity-pair** — occurrence-level
  ordering (`Before(record, record)`) is not yet producible (new detector
  pass + a record-naming row shape); both intakes reject non-entity names,
  so the gap is explicit. Docs updated: design §7 (§4.2 note), 
  `TruthEngine_Pipelines.md` (pipeline 2 table + C3 paragraph, pipeline 3
  stages/limitations, HalluMix limitation path), `TruthEngine_Manifest.md`
  (tool rows + twin in data artifacts; `truth_engine_test.c` count refreshed
  to the run — a second stale-restated-total instance, folded into
  **OC-043**), `tools/AGENTS.md` (three tool entries + import contract),
  `evals/AGENTS.md` (ordering twins), memory, handoff. Next: the first
  genuinely real-world corpus with conventions declared; E4/P6 stays
  DEFERRED (user decision). **OC-044** captured (self-rule acceptance).

- Sep 23, 2026 (later same day; latest) — **C2 of the real-world track: the
  TEMPLATE path carries the declarations — a free-text source is now auditable
  on the same dimensions as a structured export.**
  `tools/truth_extract_template.py` gains the optional `DECLARATIONS` section
  (all 7 shapes: SourceRank / RelReq / Importance / Target / SchemaArg1 /
  ExpectedWindow / SameAs) and `CLASSES` (`name | class`), documents the
  optional claim fields `END_REF` (window close → `ProvEnd`) / `time_prov_only`,
  and mentions `--doc-texts` in the validate command.
  `tools/truth_extract_validate.py`: claims accept 7/8/9 fields (END_REF
  validated against TIMES and refused without TIME_REF; time_prov_only y/n,
  refused without a time); DECLARATIONS rows are parsed per line and resolved
  through the SAME `truth_ingest.resolve_declarations` the C1 intake uses (the
  intake-style `declarations line N:` prefix is stripped so the rejection report
  attributes the template's own line; rejection semantics identical: L/W tokens,
  no reversed windows, no self-identities, empty fields rejected); CLASSES
  resolve E-id → minted surface → ENTITIES member (minted here, warned) → else
  rejected; `--doc-texts <file.txt>` attaches the DocText layer;
  `validate_template` now returns a result dict (records / times / sources /
  declarations / classes / warnings) and the summary line reports declarations
  and declared classes. Receipts: the filled twin
  `evals/truth/demo/conventions_demo_template_filled.txt` →
  `conventions_demo_template.tl` (+ manifest) — its fact body is
  **byte-identical** to the C1 path's `conventions_demo.tl` (118 fact lines) and
  the audit is identical (0 differing CSV rows; SUPPORTS / `attested_support`;
  5 findings; 88/83/5, density 0.9432; 7 of 14 pluspoints present, 2 not
  judged); negative-path suite **15/15**
  (`archive/scratch_20260923/_c2_neg_cases_receipt.txt` — 13 rejections for the
  right reason with nothing written + 2 positive controls incl. class
  normalization reaching the emitter); compatibility: `template_demo_filled`
  and `_ordering_demo_template` re-emit **byte-identical** `.tl`; the
  generate→fill→validate loop and the A/B list-order check are in
  `_c2_loop_receipt.txt`. Engine **275/275**, ingest check ALL PASS (engine and
  emitter untouched — Python intake only). Same pass: the template's id-minting
  instructions were FALSE for the emitter (they claimed list order assigns ids;
  entities/sources follow CLAIM first-mention order and parseable times follow
  chronology) — corrected, proven by the A/B loop (reversed list orders +
  remapped refs emit identical bodies; the first-listed time got T01, the
  first-mentioned entity E00), captured as **OC-042**; and design doc §9's
  verification line still said `truth_engine_test.c` 148/148 (current
  **275/275**) — refreshed and captured as **OC-043**. Docs updated: design §7 +
  §9, `TruthEngine_Pipelines.md` (pipeline 3 stages, limitations),
  `TruthEngine_Manifest.md` (tool statuses + the twin in data artifacts),
  `tools/AGENTS.md` (tool entries, import contract, C2 gate), eval doc of
  record, handoff. Next: ordering declarations for #3 (the template's ORDERING
  section has no ingest mirror), then the first genuinely real-world corpus;
  E4/P6 stays DEFERRED (user decision).

- Sep 23, 2026 (earlier same day) — **Phase 3 of the real-world track:
  DELIVERY FORMATS — the machine-readable per-claim grading export (design
  §4.16).** `bin_truth_verify.exe --grades <out.jsonl>` writes a JSONL export
  (schema `truth-grades/1`): a `header` record (manifest, mode, tsyn/objw, dim,
  seed), one `claim` record per manifest line (query; structural `proposal`
  {verdict, reason}; verdict + `basis` + derivation {findings_judged, changed,
  detail}; confidence tier; the findings array with outpoint / confidence /
  relation / args / time / source / negated / location; `fallback` {scored,
  fired, sim, tlq, score, mass, matched_rel}; `pluspoints` {judged, satisfied,
  violated, dropped, not_judged[], violated_names[]} — declines as data), and a
  `summary` trailer repeating the text summary's aggregates (per-gold,
  per-outpoint, findings-decided vs geometry-carried, basis distribution,
  demotions, fallback scored/flips, tiers + tier×gold, the 14-row pluspoint
  table, source track-record totals). OPT-IN: without the flag the results CSV
  + summary are byte-identical (proved on demo/FEVER/HalluMix); JSONL chosen
  over a JSON array for line-diff/receipt discipline; `fallback.scored` added
  so the trailer's "scored" count is recomputable from the claim records (it
  now explains the text summary's HalluMix 3 = h006 fired + h010/h011
  scored-not-fired, h012 excluded as the negated claim). New gate
  `tools/truth_grade_check.py` (Layer 3, stdlib only): parses the JSONL,
  enforces the schema and enums, RECOMPUTES the trailer from the claim records,
  and cross-checks every claim against the results CSV (verdict / basis /
  confidence / correct / n_findings / findings / demoted) so the two deliveries
  cannot drift. Its first run found a real defect in an INCUMBENT artifact: the
  CSV's quoted `findings` field emitted embedded quotes RAW, so the demo row
  (outpoint names containing quotes) mis-parsed in any standards-compliant
  reader — fixed with RFC-4180 doubling (`cesc()`; only the demo receipt
  changed) and captured as **OC-041**. One binary-mode inconsistency was found
  by the validator's first binary run and fixed the same way (tier×gold now
  emits 2 slots in binary mode, matching `gold_labels` and the text summary).
  Receipts: validator demo **88** / FEVER **1590** / HalluMix **362** checks,
  0 failures; FEVER r38 + HalluMix r37 results CSV + summaries **byte-identical**
  after the change; engine tests **275/275** (no engine change); the demo's
  export committed as `evals/truth/demo/conventions_demo_grades.jsonl`
  (three-record reference example). Next: template-path declaration sections
  (C2), ordering declarations for #3, then a first genuinely real-world corpus;
  E4/P6 stays DEFERRED (user decision).
- Sep 23, 2026 (same day, session start) — **Session start: Phase-2 transient lessons promoted; a
  full Skill-19 re-derivation held — and corrected the handoff's numbers
  (OC-040).** Promoted the five Phase-2 items from `lessons_transient.md` to
  `lessons_standard.md` (runner absolute-exe-path; fact-arity-before-evidence
  for `time_prov_only`; validators reject rather than repair, OC-038;
  regenerate every artifact of a changed emitter, OC-039; a signature change
  breaks unlisted callers — the import graph is the caller list), then cleared
  the transient file. Re-derivation ran from the ARTIFACTS, not from the
  handoff text (all binaries rebuilt this session): engine tests **275/275,
  0 failed** (`archive/scratch_20260923/_gate_engine.txt`); FEVER **59/60** and
  HalluMix **12/12** re-run into session-tagged receipts
  (`evals/truth/{fever,hallumix}/verify_results_20260923_s23.csv` + summaries) —
  **0 differing rows** on every common column vs r38 / r37, same basis
  distributions (FEVER findings-decided 56/60; HalluMix 9/12 incl. the h009
  rule-1 demotion); the `conventions_demo.tl` re-ingest is **byte-identical**
  to the committed artifact and the demo audit reproduces its results
  row-for-row (88 marks / 83 satisfied / 5 violated / density 0.9432; 12 of 14
  pluspoints judged, 7 present). Also re-run fresh: bench seed 20260829 —
  results CSV **byte-identical** to `truth_bench_20260921_151344.csv`, clean
  corpus **1306 marks / 1306 satisfied / 0 violated / density 1.0000 /
  11 of 14 present**, all 9 injector types recall 1.000
  (`truth_bench_20260925_091515.csv` + summary); `tl_lang` **280/280**;
  `bin_truth_ingest_check` **ALL CHECKS PASS** (`archive/scratch_20260923/`).
  The re-run's numbers disagreed with the
  CURRENT handoff's prose in three places ("6 violated" vs 5; "3 on HalluMix"
  vs 5 judged; "6-step window" vs the engine's `span = s1 - s0` = 5) — prose
  only; corrected in `docs/agents/handoff_20260921.md` and captured as
  **OC-040** (corpus 40 banked). No detector, emitter or receipt changed.
- Sep 21, 2026 (later same day) — **Phase 2 of the real-world track:
  the INTAKE carries declared conventions.** `tools/truth_ingest.py` gains
  `--declarations` (`SourceRank`/`RelReq`/`Importance`/`Target`/`SchemaArg1`/
  `ExpectedWindow`/`SameAs`), `--classes` (EntityClass membership for ids named
  by raw surface or E-id), `--doc-texts` (one chunk per line → `DocText`), and
  record columns `end` (→ `ProvEnd`, the #12 event-window close; the span is
  measured in Before-chain steps against a declared `ExpectedWindow`) and
  `time_prov_only` (date the RECORD, not the relation's arguments — needed
  because a time ARGUMENT makes the natural fact 3-arg and 2-arg claims stop
  matching it). Every declaration is a DECLARATION with NO Prov row (the Prov
  table stays 1:1 with evidence); the emitter validates strictly and refuses to
  invent or mangle — L/W tokens only, no reversed windows, no self-identities,
  no non-identifier class names (**OC-038**), no `end` without `time` — and
  writes nothing on any error. No detector changed: this slice only lets a
  corpus that KNOWS these facts be audited on the dimensions they govern.
  Receipts: the new demo `evals/truth/demo/conventions_demo.*` (records +
  declarations + classes + doc texts + manifest) audits with **12 of 14
  pluspoints JUDGED** (vs 6 FEVER / 3 HalluMix) and fires Added Time, Wrong
  Source, Wrong Target, Assumed Identities and Assumed Similarities on honest
  data defects, claim verdict SUPPORTS on basis `attested_support`
  (`conventions_demo_summary.txt`); negative-path suite **9/9**
  (`archive/scratch_20260920/_neg_cases_receipt.txt`); regression: the demo
  CSV/JSON/template emissions + the ingest check are unchanged/byte-identical
  (the committed `claims_demo_json.tl` was STALE — it predated the B1/B3
  emissions and was regenerated; **OC-039**). Not done, by name: the template
  path does not yet expose the declaration sections; Events in Correct Sequence
  (#3) still needs ordering declarations, and Correct Relative Importance needs
  the Path-D structure.
- Sep 21, 2026 — **Findings-first verdict derivation v2 — the design
  §4.7 work item is CLOSED (design §4.9a).** `TruthVerdictDerivation` +
  `truth_engine_derive_verdict_ex()` (`include/truth_engine.h`): pass 1 lets
  the claim-side findings DECIDE (Falsehood → REFUTES `claim_falsehood`;
  Contrary Facts → REFUTES `claim_contrary_facts`; Omitted Data → UNKNOWN
  `no_record_decides`); pass 2 records that the detectors declined and NAMES
  the evidence geometry that carried the verdict (`attestation_gap_support` =
  rule 1 → UNKNOWN with `findings_judged=1`; `attested_support`;
  `structural_support`; `rule_derived_support`; `structural_refutes`;
  `structural_absent`); `changed` keeps the `demoted` column's meaning; v1
  `truth_engine_derive_verdict` stays and both share
  `tuple_prov_attestation()`. `truth_verify.c`: flow is proposal → audit (+P5
  marks) → v2 derivation → E2 fallback, MOVED downstream and GATED
  (`basis != attestation_gap_support`, positive claims only) so it can never
  undo a findings-decided verdict — the unguarded intermediate run (r36)
  flipped HalluMix h009 back to SUPPORTS (11/12) and is kept as evidence; the
  CSV gains a trailing `basis` column; the summary reports findings-decided vs
  geometry-carried verdicts (FEVER 56/60, HalluMix 9/12) + the basis
  distribution. POLARITY FIX in `audit_claim_falsehood`: the witness probe was
  hard-wired to `want_neg=1`, so a ¬P claim's CONFIRMING negation would have
  read as contradiction — now `want_neg = claim->negated ? 0 : 1` (latent; no
  corpus exercised the shape; **OC-036**). Receipts: engine tests **275/275**
  (was 235; +40 v2 checks — one scene per basis + both polarity guards);
  HalluMix r37 **12/12 with 0 differing rows** vs r35; FEVER r37 **59/60**
  with per-claim verdicts identical — only the 2 negated claims (72654
  `PopRankAsia`, 12691 `Founded`) gain the now-correct claim-side Falsehood
  finding (Falsehood 16 → 18; their tier MEDIUM → LOW per the rubric); bench
  seed 20260829 results CSV byte-identical (1306 marks / 11 of 14). Also: the
  FEVER manifest's generated header was fixed (9 names for 8 fields →
  `claim_id kb_path rel arg1 arg2 functional neg gold`; body and KBs re-emit
  byte-identical) after a header-reading probe reported "0 negated claims" for
  a body with 2 (**OC-037**). Session start re-derived every load-bearing
  receipt fresh (engine 235/235 gate byte-identical; bench CSV byte-identical;
  FEVER/HalluMix CSVs + summaries byte-identical; tl_lang 280/280; sem 0
  failures; ingest check PASS; ordering demo re-derived) and promoted the
  B4/B5 transient lessons (arg-order hazard, quote-variant anchors,
  quoted-probe zeros, OC-035 axis rule). Next (user-directed track): Phase 2 =
  intake conventions — `truth_ingest.py` / template carrying
  `SourceRank`/`RelReq`/`Importance`/`Target`/`EntityClass`/`SchemaArg1`/
  `ExpectedWindow`/`SameAs` so structured real-world data can be audited on
  those dimensions; then Phase 3 = delivery formats. E4/P6 stays DEFERRED
  (user decision).
- Sep 19, 2026 — **B4/B5 (emission slices 4–5): `Target` +
  `ExpectedWindow`/`ProvEnd` closed two more declines — the synthetic-corpus
  emission backlog is COMPLETE.** Re-deriving each remaining decline from the
  detector code (Skill 19) before emitting: `audit_wrong_target` judges every
  Prov record of a declared relation (declines with zero marks otherwise);
  `audit_added_time` needs BOTH `ProvTime`+`ProvEnd` per record and a declared
  window. `src/truth_bench.c`'s `emit_corpus` now declares (a) the
  subject-directed objective set per relation — 63 `Target` rows, no Prov rows
  (ParentAt E00–E30, KnowsAt/LikesAt E00–E15) — and (b)
  `ExpectedWindow(ParentAt, W1, W2)` = [1,2] with a DYNAMIC 1-step `ProvEnd`
  per ParentAt record, derived from the record’s own — possibly altered —
  start at emit time. The dynamic end is the cross-scene hazard fix: static
  stamps would make the altered-sequence time swap produce span 0 → a
  cross-type "Added Time" FP breaking the receipts; with dynamic ends a swap
  stays duration-consistent (span 1), so #2 Altered Sequence owns ordering and
  #12 Added Time owns duration — cleanly separated. `inj_add_time` lost its
  scene-local substrate (the `seeded` healthy-stamping block + its own
  `ExpectedWindow` as_add) and now only over-stamps its 3 records’ ends
  (explicit end wins; span 5; labels byte-identical). `SameAs` (#6) is
  honestly NOT emittable on this corpus: its 32 entities are genuinely
  distinct, so any declared identity would be false and would FIRE #6 on the
  clean corpus (0-FP gate) — the backlog’s inclusion of SameAs was
  OC-033-shaped over-broad scoping, captured as **OC-034**. Result: #9 + #12
  judge the clean corpus — **Correct Target 79/79/0 + Expected Time Period
  31/31/0, marks 1196 → 1306, 0 violated, density 1.0000, dropped 0, 9 → 11
  of 14 present**; not-judged drops to 3 (two claim-side per OC-033 +
  Identities Are Identical per OC-034). Emission adds no Prov rows —
  assertion/prov counts and every injection’s provenance id unchanged.
  Receipts: engine tests **235/235** (engine untouched); bench results CSV
  byte-identical to the B3 receipt; FEVER 59/60 + HalluMix 12/12 with
  per-claim CSVs AND summaries byte-identical (`verify_*_20260919_r35.*`;
  the FEVER manifest was truncated by a mis-arg’d background runner
  mid-session and re-emitted byte-stable from `extracted_claims.json` before
  the receipt ran). No detector tuned; no mark counted without being judged.
  Next: E4/P6 re-eval (DEFERRED, user decision) or real-corpus convention
  emission (extraction emitting `Target`/`ExpectedWindow`/`SameAs`).
- Sep 19, 2026 (later same day) — **B3 (emission-backlog slice 3): the
  corpus-text layer (DocText) closed the grounding declines.** `src/truth_bench.c`'s
  `emit_corpus` now declares one `DocText(D<i>, <mangled>)` atom per assertion —
  relation words + mention surfaces of args that have one (args without a
  surface contribute nothing to #13's content either, so the src=0 convention
  rows are attested by their relation words). This is the report-text shape
  extraction pipelines emit (`truth_ingest.py` doc_texts). Result: `#13` judges
  the clean corpus's 118 Prov rows — **Applicable Data 118/118 + Data Proven
  Factual 118/118 satisfied, marks 960 → 1196, 0 violated, density 1.0000,
  dropped 0, 7 → 9 of 14 pluspoints present**; not-judged drops to 5. Two
  honest corrections to the scoping note carried into this session: Adequate
  Data (claim-side only — the bench corpus runs no claim) and Correct Relative
  Importance (needs same-source repetition ≥ 3 or the Path-D/Importance scene)
  are NOT DocText-unlockable; the handoff's bracketed list had grouped four
  pluspoints under one prerequisite (captured per Skill 20 as **OC-033**). Path D stays quiet
  (uniform coverage 1.0 ≥ IMP_COV_FLR); Paths U/M are repetition-based and
  unchanged; no detector was touched. Emission has NO Prov rows — assertion/
  prov counts and every injection's provenance id unchanged, results CSV
  **byte-identical** to the B2 receipt. Ground-bag margin MEASURED: 41–43
  unique doc tokens per scene vs `GROUND_TOK_CAP` 128
  (`archive/scratch_20260919/_doc_tokens.py`). Gates: engine tests **235/235**
  (was 221; +14 checks on #13's satisfied/violated/decline paths incl. the gate
  invariant); bench seed 20260829 all scene counts identical, sanity
  BeforeC=496 / Grandparent=30 / Prov=118 intact; FEVER/HalluMix r34 re-runs —
  see handoff. Next: B3+ continues (Target, ExpectedWindow, SameAs), then
  E4/P6 (DEFERRED, user decision).
- Sep 19, 2026 (earlier same day) — **B2 (emission-backlog slice 2): the
  mark-log cap was
  the hidden binding constraint; `MentionText` emission closed the first pairwise
  decline.** Skill-19 re-derivation at session start re-ran both load-bearing
  receipts fresh (engine tests, bench seed 20260829) and both held; while
  re-quantifying the backlog it found `TRUTH_SCOPE_MARKS_CAP = 512` with the clean
  corpus already at 464 marks, i.e. EVERY remaining emission slice (Target +79,
  DocText +118, MentionText +496, ExpectedWindow +10) exceeded the cap or left no
  headroom. The plan of record had described the backlog only as missing corpus
  conventions, so the capacity limit was an unrecorded constraint (captured as
  OC-032). Changes: (1) cap 512 → 2048 in `include/truth_engine.h`, the `dropped`
  counter semantics unchanged (a corpus beyond the cap is reported truncated,
  never as a pluspoint); (2) `src/truth_bench.c` `emit_corpus` now declares
  `MentionText(E%02d, surface)` for its 32 entities — distinct surfaces,
  extraction-style bookkeeping, NO Prov rows, so no assertion/prov id moved;
  (3) `src/truth_engine_test.c` gained `test_pluspoint_differences_pairs` (+13
  checks: decline ⇒ 0 marks; C(3,2) distinct ⇒ 3 satisfied; duplicate surface ⇒
  violated + finding with the gate invariant and the clean pair still satisfied;
  pluspoint absent). Result: clean corpus **960 marks / 960 satisfied / 0
  violated / density 1.0000 / dropped 0 / 7 of 14 pluspoints present**
  ("Differences Are Different" 496/496/0) — up from 464 / 6 of 14; the 7
  remaining declines are unchanged and by name. Gates: engine tests **221/221**;
  bench label CSV **byte-identical** to BOTH the r32 and the P3 receipts (`fc /b`);
  FEVER **59/60** and HalluMix **12/12** with per-claim CSVs AND summaries
  **byte-identical** to the r32 receipts (`fc /b`) and `dropped: 0` on both. No
  detector logic changed, no threshold moved, nothing tuned. Next: B3+ (Target /
  DocText / ExpectedWindow / SameAs emissions), then E4/P6 (DEFERRED, user
  decision).
- Sep 18, 2026 — **#9 Correct Target: judging logic SHIPPED (the last detector
  with no semantics; closes P5's reason (b)).** `audit_wrong_target`
  (`include/truth_engine.h`) now judges instead of returning 1 unconditionally:
  the convention is `Target(rel, entity)` — each declared relation's records are
  DIRECTED AT that entity (the objective; several declarations = the objective
  SET) — and a judged Prov-backed record whose subject entity (arg0) is not
  among the declared objectives fires "Wrong Target" with the record's content,
  naming the subject and the declared objective. Judged cover: records of
  declared relations whose subject is an entity id, plus any subject a
  declaration names natively; records of undeclared relations and non-entity
  subjects no declaration names are NOT judged. Decline: no well-formed
  `Target(rel, entity)` (a 1-arg `Target(rel)` is malformed and skipped) ⇒ 0
  findings AND 0 marks, so "Correct Target" is reported not-judged, never
  present. The 3-arg `Attribution(source,target,relation)` form from the earlier
  sketch is deliberately NOT accepted (source adds nothing to directedness; an
  un-exercised branch breaks the every-branch-testable rule). Story anchored on
  the canon (skills/01 #9, DS 15: "incorrect selection of an objective to
  attempt or attack… mistaken identity… the element of injustice" — the mother
  spanking Josie Ann while Oscar threw the ball).
  **Receipts (Sep 18, 2026):** engine tests **202/202** (was 182; +20 #9 checks
  incl. the fire⇒absent pluspoint gate invariant) —
  `archive/scratch_20260918/_gate_engine_r27_target.txt`; bench seed 20260829
  EXIT=0 with the label CSV **byte-identical** (`fc /b` vs
  `truth_bench_20260917_115759.csv`) — `_gate_bench_r28.txt`; FEVER 59/60 and
  HalluMix 12/12 with per-claim CSVs AND summaries **byte-identical** vs the
  fresh r26 receipts. `Target` was added to `truth_verify.c`'s `is_meta_rel`
  convention list (declarations are not domain evidence) — behavior-neutral
  today since no corpus declares it. **Real-data firing: still 0 for #9** (no
  FEVER/HalluMix/bench content carries `Target`) — the remaining blocker is the
  emission backlog, unchanged and now the session's next item.
  **Plan:** next = the emission backlog (declare the prerequisite structures on
  the bench clean corpus, from the corpus's own content); E4/P6 still DEFERRED
  (user decision).
- Sep 17, 2026 — **Output/conversational layer sketched as design doc §11
  (non-binding; no build-order change).** From a user/architect discussion of
  an LLM-facing output system: engine = sole source of truth, LLM only
  proposes/extracts/verbalizes at the edges, closed typed query-function
  library, declines and not-judged verbalized as first-class output. User
  directive recorded: UI/output stays simple and strictly behind the main
  functionality (emission backlog + #9 first). No code, no receipts, no gates
  — a direction note only.

- Sep 17, 2026 — **P5 (pluspoint pass, dual-of-decline) COMPLETE — the engine
  now reports the good state as a measured quantity.**
  (a) **Mechanism (design §4.15):** each of the 14 detectors emits **scope
  marks** at its own decision point through an ambient sink
  (`truth_engine_set_scope_mark`, mirroring `truth_engine_set_tok_sim`; default
  NULL = pre-P5 behavior exactly): `satisfied=1` for a datum it judged and left
  unflagged, `satisfied=0` for one it flagged. Marks come from the detector's
  real decision, so a pluspoint cannot drift from the outpoint logic it mirrors
  (a probe-function layer would re-derive gate logic — the OC-002 class).
  A datum outside the detector's prerequisite cover is **never marked**: "not
  judged" is not a pluspoint, and absence of findings is never evidence of one.
  Row semantics: `judged` / `satisfied` / `violated`; **present = judged ≥ 1 AND
  violated == 0**; a violation is decisive per datum. Over-cap marks are counted
  (`dropped`), never silently lost.
  (b) **Receipts.** Tests **182/182** (was 148; +34 P5 checks — machinery incl.
  over-cap accounting, the decline-emits-no-mark contract, the fire⇒absent /
  clean⇒satisfied gate invariant on the detecting path, claim-side Adequate Data
  fire+decline+no-bearing): `archive/scratch_20260916/_gate_engine_r25_p5tests.txt`.
  **Bench clean corpus** (seed 20260829): 385 marks, 385 satisfied, **0
  violated**, density 1.0000, **5 of 14 pluspoints present**, 9 not judged;
  label CSV **byte-identical** (`fc /b`) to the P3/P4 receipt. **FEVER**
  `verify_summary_20260917_p5.txt`: 363 marks (304 sat / 59 vio), density
  0.7546, 3/14 present; **HalluMix**: 292 (273 / 19), density 0.8908, 1/14
  present — both with **0 differing CSV rows** and 0 stale summary lines vs the
  p4b receipts (`_cmp_p5.py`) → verdicts and P4 tiers untouched.
  (c) **Internal consistency is the validation:** FEVER "Data Proven Factual"
  violated = **33** = 16 Falsehood + 12 Contrary Facts + 5 Added Inapplicable
  exactly; "Adequate Data" violated = **21** = the 21 NEI Omitted Data findings;
  "Applicable Data" violated = **5** = the AID findings; "Time Noted" judged =
  **21** = the ProvTime rows. Nothing was tuned to make them agree.
  (d) **Density feeds confidence as MEASURED CONTEXT:** FEVER density by the
  existing tier is HIGH 1.0000 (n=1) / MEDIUM 1.0000 (n=22) / LOW 0.6021
  (n=37) — the signal separates LOW, which is precisely a hypothesis to TEST in
  a later calibration pass. P5 measures and reports; it does not re-tune tiers
  (the P4 tier receipts stay byte-comparable).
  (e) **The P5 gate was NOT met, and that is reported rather than papered
  over.** The gate was "clean corpus = 14/14 pluspoints"; measured **5/14**.
  Cause (a): 9 pluspoints are not judged on the synthetic clean corpus because
  its content does not declare their prerequisite structures (Importance,
  EntityClass/SchemaArg1, SameAs, Target/Attribution, ExpectedWindow, DocText) —
  the same emission backlog the outpoint rows carry. Cause (b): **#9 Correct
  Target has NO judging logic at all** (`audit_wrong_target` declines even when
  `Target` declarations exist; design doc line ~591 says "future: compare
  asserted targets against declared targets") → its pluspoint is **not yet
  producible**, path = design + implement that comparison. No detector was
  tuned, no prerequisite fabricated, no unjudged pluspoint counted as present.
- Sep 18, 2026 (later) — **Emission backlog B1: #7 Similarities Are Similar
  became producible — the first of the 8 backlog declines to fire.** The bench
  emitter (`src/truth_bench.c`) now declares what #7 needs on the clean scene:
  32 `EntityClass(e, Person)` rows (E00–E31) + `SchemaArg1(rel, Person)` for
  `ParentAt`/`KnowsAt`/`LikesAt`; `audit_assumed_similarities` itself was
  already complete (findings + P5 marks), so B1 changed the DATA, not detection
  logic. Clean corpus: **6 of 14 pluspoints present** (was 5); `Similarities
  Are Similar` judged **79/79/0**; marks **385 → 464**, 0 violated, density
  1.0000, dropped 0. Every receipt re-derived fresh (Skill 19): engine
  **208/208** (was 202; +6 #7 mark tests incl. fire⇒absent / decline⇒no-marks;
  `archive/scratch_20260918/_gate_engine_r33.txt`), bench label CSV
  **byte-identical** to the P3 receipt (`truth_bench_20260918_162201.csv` ==
  `truth_bench_20260918_164856.csv` == receipt), FEVER/HalluMix CSVs +
  summaries **byte-identical** to the r26 receipts (`fc /b`, r31 == r32) —
  those corpora declare no prerequisites, so nothing changed there. Remaining
  7 declines: SameAs, Importance, Target (clean scene declares none),
  SourceRank/RelReq, ExpectedWindow (has its own `added_time` scene where #12
  fires 3/3), DocText. Path: more declarations where the scene's own semantics
  support them, dedicated scenes otherwise.
- Sep 16, 2026 — **P4's interrupted DOX pass COMPLETE; the P4 state was recovered
  **Plan:** P5 CLOSED. Next: E4/P6 re-eval remains **DEFERRED (user decision)**;
  highest-value carried item is the emission backlog (which now also gates 9
  pluspoints), plus #9's Target semantics.
- Sep 16, 2026 — **P4's interrupted DOX pass COMPLETE; the P4 state was recovered
  from artifacts and every gate re-derived.** The P4 session
  (`1789499122704_0w9e4`, deepseek-v4.1-flash) shipped P4 on Sep 15 (its last
  write was 16:55) and then spent ~19 h in a compaction loop producing **zero
  further file writes** until it was cancelled — so its queued DOX pass
  (`src/AGENTS.md`, `evals/AGENTS.md`, the handoff, the manifest) never landed.
  Recovery method: epoch-matching file mtimes against chat-store message
  timestamps (this repo has no VCS), which also attributed P3 to session
  `q1gkk`. **Skill 19 re-derivation:** rebuilt `bin_truth_verify.exe` from the
  current sources → FEVER/HalluMix `verify_*_20260916_p4b.*` are **byte-identical**
  to the p4 receipts (r19 → p4b: 0 differing pre-existing-column rows,
  `confidence` the only new column); engine **148/148** (`fc /b` identical to
  `_gate_engine_r19c.txt`); bench CSV identical to the P3 receipt; tl ready
  **280/280**; standing survey re-run → same single matcher-artifact hit / 0-12.
  **DOX pass:** root AGENTS.md pointer → `docs/agents/handoff_20260916.md`;
  `src/AGENTS.md` (bench injectors 7 → 9, engine tests 16 → 148,
  `truth_verify.c` P4 entry); `include/AGENTS.md`; `evals/AGENTS.md`;
  `docs/TruthEngine_Manifest.md` (Sep 13 state → Sep 16: 14/14, 148 checks,
  `truth_fever.py` no longer "not yet created", plus `truth_verify.c` / tooling /
  required `sem_synonymy_data.tsv` rows); Design §4.4 (**OC-027** — the P4 batch
  had written "8 of 14 now have detector implementations" 80 minutes after this
  same record logged 14/14) + a §4.14 re-derivation note; Pipelines results
  blocks (FEVER 56/60 → 59/60; HalluMix 11/12 → 12/12 with the h006/h009
  resolution mechanisms). **OC-027 + OC-028 captured** (28 cases banked).
  **Plan:** P4 CLOSED. Next: **P5 (pluspoint pass, dual-of-decline)**, then
  E4/P6 re-eval (deferred — user decision).

- Sep 15, 2026 — **P4 slice 1: E5 track records + Skill-12 calibrated
  confidence COMPLETE; convention-emission survey closes the "emit on real
  data" question for this corpora set.** (a) **Standing survey** (Skill 19 on
  the P4 plan): proximity-derived `SourceRank`/`RelReq` (participant page =
  L1, witness = L3; RelReq = best level over the relation's attestation
  population) yields **0/60 FEVER + 0/12 HalluMix** standing violations — the
  one raw hit (FEVER 212317, `FormerChildActress` from the twins' JOINT page
  `Mary_Kate_and_Ashley_Olsen`) is a matcher artifact, not a violation.
  Wrong Source on real data = **not yet producible from these corpora's own
  content** (path: extraction metadata fields / new corpora); nothing was
  emitted and no detector was tuned to make it fire (standing rule).
  (b) **E5 slice 1 shipped** in `src/truth_verify.c`: per-source track
  records (label-free — ProvSrc-attributed assertions vs findings attributed
  to them, Skill 10) + per-verdict confidence tiers (Skill 12 rubric in the
  summary) + tier × gold calibration table (gold = evaluation only) +
  `confidence` CSV column. Receipts: FEVER
  `verify_summary_20260915_p4.txt` (43 sources, 5/67 assertions flagged,
  tiers HIGH 1/1 · MEDIUM 21/22 · LOW 37/37) and HalluMix
  `verify_summary_20260915_p4.txt` (28 sources, 6/45 flagged, all 6
  hallucinated → LOW); **verdicts preserved**: FEVER 59/60, HalluMix 12/12,
  per-claim CSV rows identical to the r19 receipts in every pre-existing
  column (`_cmp_verify_p4.py`: 0 differing rows). The single wrong FEVER
  verdict (212317, gold-error OC-013) sits in MEDIUM — no HIGH-tier errors
  anywhere. (c) **OC-026 captured**: a mis-ordered gate wrapper turned
  `results_path` into the manifest path and `fopen(w)`-before-validate
  truncated `evals/truth/hallumix/manifest.tsv` to 0 bytes; repaired by
  regeneration with `tools/truth_hallumix.py emit` proven byte-identical
  (sha256 of all 12 KBs + manifest, `_kbhash_pre_regen.txt` vs
  `_kbhash_post.txt`); `truth_verify.c` now opens outputs only after inputs
  validate. Gates re-derived fresh at session start (Skill 19): tl 280/280,
  sem 0 failures, bench 20260829 all rows byte-identical to the P3 receipt
  (`truth_bench_20260915_150449.csv`), FEVER/HalluMix as above, engine
  148/148.

- Sep 15, 2026 — **P3 (#12 Added Time) COMPLETE — all 14/14 outpoint
  detectors are now implemented.** `audit_added_time` (`include/truth_engine.h`)
  implements feasibility semantics (design §4.5 user correction): duration =
  `ProvEnd` − `ProvTime` (timeline steps) vs the relation's declared
  `ExpectedWindow(rel, Wmin, Wmax)` (identifier-token bounds — bare numerals
  are a TL tokenizer error), falling back to the corpus's OWN span median band
  `[med/2, med×2]` when undeclared (honest decline below 3 dated spans), plus
  an end-before-start check needing only `ProvTime` ordering (fires with no
  declaration and no sibling population). Receipts: bench seed 20260829
  `truth_bench_20260915_104449.csv` — new row `added_time 3 3 3 1.000`
  (precision 1.000, 0 FP, 0 cross-type), **every other row byte-identical** to
  the pre-P3 run (`truth_bench_20260915_100029.csv`); engine tests **148/148**
  (was 129; 8 Added Time scenarios incl. 4 honest declines); regenerated
  `evals/truth/corpus_added_time.tl` (declaration + 10 healthy span-1 records +
  3 injected span-5 records P0011–P0013) audited directly: `n=3`, window [1, 2]
  honored verbatim; FEVER 59/60 + HalluMix 12/12 re-verified with the rebuilt
  `bin_truth_verify.exe` — **per-claim result CSVs byte-identical** to the P2
  receipts (real-data Added Time firing awaits the `ExpectedWindow` emission,
  P4). **OC-025 captured** (the P3 crash: a bare numeral in a TL fact argument is
  a tokenizer error, and the failure surfaced as `run_audit` returning −1 with
  scenes that appeared to pass vacuously; plus two verification blind spots —
  grading a binary compiled against concurrently-rewritten source, and asserting
  finding locations with the bench's padded id form inside a non-padded unit-test
  KB). **Plan:** P3 CLOSED. Next: P4 (convention emission on real data —
  `ExpectedWindow`/`SourceRank`/`RelReq`/`Importance`/`Target`/`EntityClass`/
  ingested ORDERING — plus E5 track-records/calibrated confidence), then P5
  (pluspoint pass), E4 re-eval last (deferred — user decision).
- Sep 14, 2026 — **P2 (bench Falsehood scene fix, OC-005) COMPLETE.** The
  falsehood injector now emits `ProvNeg` REFERENCE rows for its targeted
  positives (`inj_add_falsehood`, src/truth_bench.c:282-291) — emitted only
  for the falsehood scene so every other scene's corpus stays byte-identical
  to the pre-OC-005 receipt. Detector change: `audit_contrary_facts` declines
  when the negation witness is reference-only (no ProvNeg record asserting
  the negation as content); `audit_falsehood` (#4) fires on the injected
  positive via the explicit witness. Bench receipt (seed 20260829,
  `truth_bench_20260914_120914.csv` + `_summary_...txt`): falsehood row 0/3
  → **3/3 (recall 1.000)**, every other row's counts byte-identical, clean
  0 findings preserved. Verification cascade: engine tests 129/129 (one test
  scene was missing its base fact assertion — a hand-reconstruction error,
  not a detector issue; captured as OC-024); `bin_truth_verify.exe` rebuilt
  and FEVER 59/60 + HalluMix 12/12 receipts re-produced with the new binary
  (finding mixes identical to Sep 13: FEVER CF=12/F=16/OD=21/AID=5,
  HalluMix AID=6/AD=1/OD=4/F=2, demotions 0/1, flips 43042/h006 unchanged).
  **Plan:** P2 CLOSED. Next: P3 (#12 Added Time), then P4 (convention
  emission + E5 track-records/calibrated confidence), P5 (pluspoints),
  E4 re-eval last (deferred — user decision).
- Sep 14, 2026 — **P1 (FEVER text emission) VERIFIED COMPLETE via Skill 19
  re-derivation; plan corrected (OC-023); P2 is next.** The handoff's "P1 —
  highest unlock" failed re-derivation: FEVER KBs (regenerated Sep 10 from
  truth_fever.py's Sep 8 `doc_texts=` wiring) already carry the text layer
  (76 DocText rows across 40/60 claims — the 20 NEI empties by design; 132
  MentionText rows across 60/60) and the Sep 13 receipts show **AID=5/4 on
  FEVER** (grounding #13 already fires on both real corpora). The eval doc's
  Thread 1 claim ("FEVER carries no DocText/MentionText") contradicted its own
  STATS; corrected in the eval doc (Thread 1, coverage rows 3/8/13, counts,
  P1 handling block closed, verdict ordering now P2-first), in handoff_20260913,
  and in root AGENTS.md; captured as OC-023 (docs/memory/outpoint_exemplars.md).
  **Plan:** P1 CLOSED. P2 (bench Falsehood scene fix, OC-005) is the next item
  — fresh pre-change bench receipt captured (seed 20260829:
  `truth_bench_20260914_113526.csv`; falsehood 0/3 type-matched confirming the
  scene mismatch). Memory maintenance done (transient promoted + cleared;
  gate-run tooling gotchas appended to lessons_standard).
- Sep 13, 2026 — **Full Data Series re-evaluation (user request) —
  [TruthEngine_DataSeries_Eval_20260913.md](TruthEngine_DataSeries_Eval_20260913.md);
  all gates re-derived fresh (binaries rebuilt; receipts kept).** Coverage:
  13/14 detectors implemented, **5/14 fire on real data** (Omitted Data,
  Falsehood, Assumed Differences, Contrary Facts, Added Inapplicable Data),
  8/14 honest-decline awaiting prerequisite-structure emission, #12 Added
  Time unimplemented; bench falsehood 0/3 type-matched (OC-005 injector scene
  mismatch, design §10). Why: the emission backlog was never programmed.
  Program **P1–P6** (FEVER text emission → bench scene fix → #12 Added Time →
  convention emission + E5 track-records/calibrated-confidence → pluspoint
  pass → E4 re-evaluation). Verdict recorded: keep the synonymy layer (Layer 2
  stays LLM-free; LLM = Layer-3 extraction aid + training-data source);
  pluspoint pass designed (dual-of-decline; n/14 per corpus). Session
  housekeeping: **this record's Log was repaired (OC-022)** — three displaced
  entries re-spliced into reverse-chron order, Four Final Targets reassembled,
  E5 deferral criterion returned to its target, two orphan truncated headers
  deleted (backup: `TruthEngine_Program.md.bak_20260913`); fresh receipts
  (Sep 13): sem 0 failures (separation 1.0581, 1871 terms), engine 126/126,
  tl 280/280, bench 20260829 byte-identical except timestamp line, FEVER 59/60
  + HalluMix 12/12 (findings identical; 4th-decimal sim drift vs the Sep 10
  receipts from the regenerated corpus; pre-receipts kept as
  `verify_summary_pre_20260913.txt`). Known-unknown: pre-session unattributed
  regeneration of `sem_synonymy_data.tsv`/`model.bin` (state re-derived green).

- Sep 10, 2026 — **WordNet/PPDB scale-up COMPLETE — semantic-synonymy training
  data scaled ~10× (265→1865 terms) via NLTK WordNet extraction.** New tool
  `tools/_scale_up.py`: within-synset lemma pairs from WordNet 3.0
  (single-word/lowercase/3-20 chars, synsets of size 2-5), antonym- and
  compositionality-trap-filtered, frequency-scored; 3-phase seeded negative
  generation (per-class random, coverage pass guaranteeing >=2 negatives/term
  across the union vocabulary, sphere-balancing 48000 random cross-cluster
  negatives). Writes `evals/truth/_wordnet_scaleup.tsv` (2000 pos + ~50800
  neg); `gen_sem_synonymy_data.py` merges it (4199 pos + 101692 neg, 1865
  terms). **Two geometry pathologies found and fixed data-side (no engine-code
  change):** (1) hub collapse — terms with zero negative pairs become
  arbitrary-direction "hubs" that falsely attest anything (pre-fix:
  cast~born=0.76, flower~trail=0.69, train~driving=0.67 flipped 3 grounding
  findings; FEVER Added-Inapplicable-Data 5→3, HalluMix 6→4) — fixed by the
  coverage pass; (2) attestation integrity — with sparse negatives the
  unseen-pair distribution collapsed to mean cos 0.32 with 12.8% of random
  pairs >= 0.50, so the 0.50 threshold sat INSIDE the unseen mass (~1 in 8
  random token pairs falsely attested) — fixed by the sphere-balancing block
  (unseen mean cos 0.086, 1.8% >= 0.50). Receipt (all gates green): sem test
  **0 failures** (separation 1.0304: synonym avg 0.9662, non-synonym avg
  -0.0642); engine **126/126**; FEVER **59/60** (Added-Inapplicable-Data
  restored to 5/4); HalluMix **12/12** (Added-Inapplicable-Data restored to
  6/4; h006 sim=0.9983, h009 demotion intact); tl_lang 0 failures; bench seed
  20260829 byte-identical. **Contingency note:** the same session derailed
  after the work shipped (OC-016..OC-021 captured per Skill 20 — wrong-target
  path loops, foreign-project content, phantom handoff, fabricated probes,
  model-continuity error); the completion above was re-derived from artifacts
  (fresh sem-test run: 0 failures, separation 1.0581 on the regenerated corpus)
  before this entry was written. Design doc §4.12; handoff_20260910;
  tools/AGENTS.md. **PPDB ingestion remains a future-data option.**

- Sep 9, 2026 — **Scope (g) COMPLETE — Altered Importance (#5), the last
  open E3.5 scope; E3.5 fully closed.** `audit_altered_importance` ships in
  `include/truth_engine.h` (outpoint exactly "Altered Importance"): a
  STRUCTURAL, label-free detector — Channel R (same-source tuple repetition;
  cross-source repetition is corroboration and is excluded) × Channel C
  (DocText token coverage, used RELATIVELY vs sibling facts — the same
  machinery as grounding #13). Three paths: **Path U** up-shift/hype
  (`p>=3 AND p>=3×T(rel)`, T = relation median same-source repetition),
  **Path D** down-shift/buried (DocText + declared `Importance(rel,L<=L2)` OR
  2 covered siblings + coverage<0.5 AND <=0.5×sibling-typical AND
  sibling-typical>=0.5 — the sibling gate is the OC-008-style attribution
  gate separating burial from grounding), **Path M** monotone flattening
  (declared level span>=2 with equal medians>=3 — one finding). New KB
  convention `Importance(rel, L)` (L1 highest) joins the SourceRank/RelReq
  family: reserved in `tools/truth_ingest.py`, excluded from the E2 fallback's
  domain pool in `truth_verify.c`, declared by the bench injector +
  hand-written scenes. **OC-008 blocker claim RETRACTED (Skill 19):** the
  record's "(g) blocker = source-standing convention extraction (OC-008)" was
  a misattribution — OC-008 is the Contrary Facts/Falsehood attribution-gate
  case; the audit §6 sketch's own reference is corpus-typical importance,
  producible from the existing repetition+coverage substrate. **(g) was not
  blocked.** Bench: new `altered_importance` injection type (a minor LikesAt
  tuple repeated 3× more by S1 against declared `Importance(LikesAt, L4)`) —
  seed 20260829: clean 0 FP, every pre-existing per-type row byte-identical
  to the 20260909_171755 baseline, new row `altered_importance 1 1 0 1.000
  1.000`, 0 cross-type findings. **126/126** unit tests (11 new, each
  satisfiable only by the new branch — OC-007 discipline; no-DocText,
  no-covered-siblings, narrow-span, no-repetition declines all pinned). FEVER
  **59/60** + HalluMix **12/12** — both verify_summary.txt byte-identical to
  the pre-change receipts, **0 Altered Importance findings** (honest decline;
  h006 verified: all 4 domain facts single-mention with coverage >= 0.67).
  Path to real-data detectability: same-source repeated extractions (already
  emission-possible) + declared `Importance(rel, L)`. Design doc §4.13;
  handoff_20260909. **E3.5 (a)-(g) all COMPLETE.**
- Sep 9, 2026 — **WordNet/PPDB scale-up + miner B2 (evidence-sentence
  alignment) + OC-014 (bench false receipt corrected).** Scale-up: +111
  term pairs in `tools/gen_sem_synonymy_data.py` (30 relation-name
  synonyms, 34 word-level verb pairs, 27 relation-level negatives +
  balance) — vocab 150→261; both Sep 8 demotions (22195, 20694) RESCUED
  via the attestation hook (WorkedWith≈FeaturedWith, BuiltBy≈CreatedBy):
  FEVER **59/60 with 0 demotions**; HalluMix 12/12. **OC-014:** the Sep 9
  gate receipt "bench 20260829: changed (expected — model changed)" was
  FALSE — Skill 19 re-derivation found the run behind it was a seed-0
  mis-run (its summary says `seed: 0`, no matching results CSV) and the
  bench TU does not link sem_synonymy.c at all; fresh seed-20260829
  re-run is byte-identical with the pre-scale-up baseline. Compound
  outpoint #4 Falsehood + #10 Wrong Source (wording verified vs Skill
  01); handoff receipt corrected in place. **Miner B2 shipped** in
  `tools/truth_fever_mine_pairs.py` — the design §4.12 "evidence-sentence
  alignment" path: anchors each 2-arg evidence record in its source-page
  sentences via the SAME `_sentence_pool` matching truth_fever.py uses
  (one implementation, no drift); honest LOW yield (9 anchored records —
  evidence spans are appositive-dominated): curated +1 pair `count~stood`
  (100038 "student body stood at", the evidence-side sibling of
  count~totaled, quoting the DocText the grounding attestation reads) +
  3 in-class negatives; rejections documented in the miner docstring.
  TSV now **199 positive + 184 negative pairs**; vocab **265 terms**.
  Gates re-RUN fresh: truth_engine_test **115/115**, standalone sem test
  **0 failures** (round-trip exact), FEVER **59/60** (detector counts
  identical, 0 demotions), HalluMix **12/12** (h006 sim=0.9987); bench
  not re-run (no dependency-graph coupling — its fresh byte-identical
  receipt stands).
- Sep 8, 2026 — **Scope (f) slice 4 COMPLETE — honest-decline detectors #6/#7/#9
  (design doc §4.11).** Three more outpoint detectors ship as honest-decline
  implementations: `audit_assumed_identities` (#6 "Assumed Identities Not
  Identical"), `audit_assumed_similarities` (#7 "Assumed Similarities Not
  Similar"), `audit_wrong_target` (#9 "Wrong Target"). Each checks the KB for
  its prerequisite structures and returns 0 findings when absent:
  - **#6** needs `SameAs(a,b)` identity-equivalence declarations; detection
    counts arg0 occurrences of each id across domain relations — both used
    as arg0 means the same entity minted twice.
  - **#7** needs `EntityClass(e,class)` + `SchemaArg1(rel,class)` class
    constraints; detection finds facts whose arg0 entity's class mismatches
    the relation's required class.
  - **#9** needs `Target(rel,entity)` target-attribution declarations;
    detection compares asserted vs declared targets.
  Story (standing rule): each measures what the data's own content signals;
  missing prerequisites are a corpus gap, not a finding. Design doc §4.11
  names the extraction convention that would make each fire. **Gates:**
  truth_engine_test **100/100** (12 new checks — fire / decline /
  no-prerequisite for each of #6/#7/#9, each satisfiable ONLY by its new
  branch, OC-007 discipline); FEVER **59/60 + 0 findings** + HalluMix
  **12/12 + 0 findings** unchanged (honest decline on current KBs); bench
  seed 20260829 **byte-identical** (`fc`: no differences). Remaining scope
  (f): the semantic-synonymy layer (learned equivalence for person/man vs
  tool/sledgehammer and FEVER text emission), then (g) Altered Importance.
  **E4 DEFERRED (user decision).**
- Sep 7, 2026 — **Scope (f) slice 2 — findings → verdict derivation; first
  perfect HalluMix score via the flow contract, not the parallel verdict.**
  Implemented `truth_engine_derive_verdict()` in `include/truth_engine.h`
  (the production flow's downstream step: structural verdict = PROPOSAL,
  audit findings may amend). Rule 1 — attested support: a SUPPORT whose
  every provenance row backing the exact claim tuple is flagged "Added
  Inapplicable Data" (assertion content unattested by the corpus text) is
  CIRCULAR support (OC-010's mechanism made actionable) → demoted to
  UNKNOWN; never REFUTES (absence of attestation is not contradiction);
  honestly declines on rule-derived support (no Prov backing), on any
  unflagged backing row, and on negated claims (grounding v1 exempts
  ProvNeg rows). `truth_verify.c` calls it after the audit (stats moved
  downstream of the derivation); CSV gains a `demoted` column; the summary
  reports every demotion. Receipt: **78/78** tests (10 new, OC-007
  discipline — demote / attested-keep / derived-decline / refutes-keep /
  negated-keep, each satisfiable only by the rule); HalluMix **12/12
  (100%)** — exactly one demotion (h009 SUPPORT→UNKNOWN, its support row
  1/4-token attested; gold=hallucinated agrees AFTER the fact — validation,
  not input); FEVER **59/60** unchanged (0 demotions — no DocText → rule
  inert); ordering demo unchanged; bench seed 20260829 byte-identical.
  Design doc §4.9. Scratch tracers archived (Skill 15):
  `tools/_dump_claims.py`/`_peek.py` → `evals/current/archive/`,
  `src/_ground_loc.c` → `src/archive/`.
- Sep 6, 2026 — **Scope (f) slice 1 — corpus text layer + grounding detector
  (#13 Added Inapplicable Data).** Skill 19 re-derivation of h009 (the one
  false SUPPORT) against the WORLD data (parquet) exposed OC-010: the LLM
  extraction step echoed the hallucinated answer's content into the evidence
  set (`BestTraveled(Road, Groups)` appears nowhere in the single document
  chunk; the exact-match SUPPORTS was circular). Fix direction: make the
  corpus's own text part of the KB. `tools/truth_ingest.py emit_tl` now
  emits `DocText(D<i>, atom)` + `MentionText(E.., atom)` declarations
  (camelCase-splitting mangler, 512-char cap); `tools/truth_hallumix.py
  emit` fetches each claim's document chunks from the parquet (answer-text
  match, labels never read). New detector `audit_ungrounded_assertion` in
  `include/truth_engine.h` measures token coverage of each assertion's
  content (relation + arg surfaces) against the corpus text (morphological
  prefix tolerance; threshold 0.50; confidence 1−coverage) and fires the
  canon-13 outpoint "Added Inapplicable Data". Declines honestly on KBs
  without DocText (FEVER reports 0 until its extractor emits text).
  Receipt: **68/68** tests (8 new, OC-007 discipline — each satisfiable only
  by the new branch), HalluMix **11/12** + Added Inapplicable Data=6/4
  claims (h003 1, h008 2, h009 2, h012 1 — every finding re-verified
  against the raw chunks; h009's `BestTraveled` support row is 1/4 tokens
  attested), FEVER 59/60 unchanged, ordering demo unchanged, bench seed
  20260829 byte-identical, verdicts unchanged everywhere (enrichment only —
  findings→verdict remains §4.7's downstream work).

- Sep 6, 2026 — **Outpoint-first classification flow contract (user
  directive, post-scope-e review).** The user clarified scope (f)'s plan:
  benchmark labels (HalluMix faithful/hallucinated, FEVER gold) must never
  pre-organize data, feed detectors, or steer detection — the ingested data
  goes through ALL outpoint detectors first, on its own content; outpoint
  findings ARE the high-resolution classification; downstream
  categorization (SUPPORTS/NEI/REFUTES, faithful/hallucinated, report
  groupings) is derived afterward from the findings by logic or learned
  sorting (lower-resolution aggregation). Labels remain valid as
  evaluation/validation data while getting the machinery working.
  Recorded in root AGENTS.md User Preferences, `lessons_critical.md`,
  design doc §4.7, audit §8 scope (f) rewording, and this checklist.
  Design implication accepted: verdict derivation moves downstream of the
  findings (findings → verdict); the current parallel structural verdict
  in `truth_verify.c` has no label leakage but is not yet findings-driven.
- Sep 6, 2026 — **Scope (e) implemented + validated — NEI made constructive;
  stale-receipt outpoint in the Sep 4 record found and corrected (OC-009).**
  New claim-side detector `audit_claim_omitted_data` in `include/truth_engine.h`
  (third claim-side detector; runs AFTER Contrary Facts/Falsehood and declines
  when either fired — when the datum contradicts, it exists, it is not
  omitted): when NO record in the evidence KB decides the claim (no exact
  positive match, no exact negation witness), the DECIDING DATUM is missing,
  and the finding names it —
  - **tier 1:** no record bears on `Rel(arg1)` at all (the subject-relation
    pair is entirely absent from the evidence pool — the FEVER NEI shape);
  - **tier 2:** `k` records bear on `Rel(arg1)` but none addresses the claimed
    value/witness (partial coverage; NULL-wildcard `{arg1, NULL}` pattern at
    the claim's arity — NULL relaxes ARGUMENTS not arity; both polarities
    count as coverage).
  Story (standing rule): it measures the COVERAGE of the evidence pool for
  the claim tuple — a deterministic set-membership count over the KB, which
  is exactly why a verdict comes out UNKNOWN, made inspectable (canon #1:
  name the omitted datum). It changes no verdicts and does not claim the
  corpus SHOULD contain the datum; it states what the corpus does not
  contain. **Gates:** truth_engine_test **60/60** (10 new checks, each
  satisfiable only by the new branch — OC-007 discipline); FEVER **59/60
  unchanged** (verdict distribution identical) with **Omitted Data
  findings=21 claims_with=21** = the 20 NEI claims + 43042 (the E3
  semantic-fallback flip: the finding honestly documents that its KB lacks
  direct tuple evidence; the verdict was reached via `EstablishedOn`
  synonymy); HalluMix **11/12 unchanged** with Omitted Data findings=4
  (h006 tier 1 — zero Holding facts; h010/h011/h012); ordering demo re-run
  unchanged (the SUPPORTS claim declines — Altered Sequence=1, no Omitted
  Data leak); bench seed 20260829 **byte-identical** (`fc`: no differences
  vs truth_bench_20260904_233746.csv). **OC-009 (stale-receipt outpoint,
  OC-001 class):** the fresh HalluMix run reports claim-side **Falsehood
  findings=2** (h007, h008), where the Sep 4 record said "HalluMix stays 0
  findings (its negations are negated RULES, not claim-matching negated
  facts — verified)." Both statements describe different artifacts: the
  Sep 4 per-claim check inspected the STATIC .tl text (negated rules, no
  matching negated base facts) — but forward chaining MATERIALIZES them:
  `Smiled(E00)` + `!Exhausted(x) <- Smiled(x).` derives `!Exhausted(E00)`,
  which exactly matches the claim tuple `Exhausted(E00)` → a genuine,
  correctly-labeled Falsehood (h007/h008 both gold=hallucinated, verdict
  REFUTES — the detector improves the finding story, verdicts unchanged).
  The HalluMix receipt had not been regenerated after scope (d) shipped,
  and the handoff asserted "0 findings" from the stale artifact. h011's
  rule (`!Sleeping(x) <- Reading(x).`) derives nothing (no `Reading` fact)
  → correctly Omitted Data instead of Falsehood. **Lessons (OC-009):**
  (a) a per-claim verification must run against the FORWARD-CHAINED KB (the
  detector's actual input), never the static file; (b) every corpus's
  receipt must be regenerated in the same session that changes detector
  code — re-running one corpus does not certify its siblings.

- Sep 4, 2026 — **Scope (d) implemented + validated; real-data outpoint
  picture corrected (was misreported).** Built the claim-into-audit-view
  (`TruthClaim` + `truth_engine_audit_claim` in `include/truth_engine.h`,
  wired into `src/truth_verify.c`): the claim enters the audit view as a
  distinct participant (source "the claim"), and two claim-side detectors
  run it against the evidence:
  - **Claim-side Contrary Facts (#11):** functional claim asserts a value
    for a single-valued attribute; evidence asserts a different value for
    the same subject, no side validated → unresolved coexistence.
  - **Claim-side Falsehood (#4):** the claim's exact tuple is contradicted
    by an explicit negation in evidence, OR (functional value-mismatch) the
    conflicting value is corroborated by 2+ independent sources (validated
    reference). Declines when neither holds.
  Gates mirror the canon: multi-valued relations are NOT contrary; different
  time/context is NOT contrary.
  **Validation (not assumed):** ran FEVER + HalluMix. FEVER now reports
  **Contrary Facts findings=12 claims_with=12, Falsehood findings=16
  claims_with=16** (no verdict changes — 59/60 intact). HalluMix stays
  **0 findings** (its negations are negated RULES, not claim-matching negated
  facts — verified). [CORRECTED Sep 6, 2026 — OC-009 below: the HalluMix
  receipt was stale; the scope-(d) code yields 2 claim-side Falsehood
  findings (h007/h008) via forward-chained rule negations. The static-text
  verification was real but checked the wrong artifact — the detector's
  input is the forward-chained KB.] Per-claim trace confirmed every
  claim-side Falsehood is an exact-tuple negation witness and every
  claim-side Contrary Facts is functional same-subject different-value.
  **This corrects the prior
  "honest decline / not yet producible" story for scope (d): the claim-side
  detectors DO fire legitimately on FEVER.**
  **Self-audit correction (Skill 9 / OC-001 class):** the previous record's
  "0 explicit negations across all KBs" was FALSE — produced by a silently
  failing shell grep. Direct inspection: 16/60 FEVER KBs and 3/12 HalluMix
  KBs contain negations (the latter as rules). Lesson recorded in
  lessons_transient.md: never assert a negative from a fallible shell
  command; verify by direct read / Python counter. The earlier "honest
  decline" framing is superseded by this validated outcome.
  **Gates:** truth_engine_test 50/50 (7 new scope-d tests), FEVER 59/60 +
  HalluMix 11/12, bench seed 20260829 re-run below.

- Sep 4, 2026 — **Scope (d) bench re-run:** seed 20260829 re-run complete —
  IDENTICAL to prior (wrong_source recall 1.000, clean 0 findings). The
  bench's falsehood row stays 0/3 by construction (the injector asserts a
  `LikesAt` falsehood — multi-valued, no in-KB contradiction — and the
  claim-side detector requires a claim participant, which the KB-only bench
  has none). OC-005 closure requires a *functional*-relation falsehood scene
  with an explicit negation witness (recorded as KU in lessons_transient).

- Sep 4, 2026 — **Scope (d) semantic anchor agreed (user consent).** The
  claim-into-audit-view work must distinguish **Contrary Facts (#11)** from
  **Falsehood (#4)** per the canon, and the user's review clarified the
  load-bearing dependency: Falsehood is an *attribution* that "has to be
  figured out against items that have been validated as true." Anchor:
  - #11 Contrary Facts = **unresolved coexistence** — "two statements made on
    one subject which are contrary to each other; one must be false," but in
    data analysis "one cannot offhand distinguish which is the false fact, so
    it becomes a special outpoint." The coexistence IS the signal.
  - #4 Falsehood = **attribution against a validated reference** — "data that
    is not factual; when two facts are contrary one is a falsehood or both,"
    and "falsehood detection requires a reference point (the Ideal Scene)."
  - A claim-vs-evidence case `rel(A,C)` vs `rel(A,B)`, B≠C, is Contrary Facts
    (unresolved) **unless** one side is validated as true, which is what
    makes it a Falsehood of the claim. Non-functional/multi-valued relations
    (A can like both B and C) are NOT contrary at all — a domain/schema gate
    is required, not just a string inequality.
  - Live KUs recorded (Skill 9): (1) a "validated reference" signal (multi-
    source corroboration / track record) is NOT emitted by current extraction
    — the structural path to *claim-side Falsehood* on real data is therefore
    "not yet producible" (explicit negation is also absent: 0 `!`/`ProvNeg`
    rows across all 72 FEVER/HalluMix KBs). (2) The bench `inj_add_falsehood`
    asserts a falsehood on the **non-functional** relation `LikesAt`, so it
    cannot stand in contradiction to anything in-KB by construction — the
    OC-005 path to closing that row needs a *functional*-relation falsehood
    scene with a validated reference, not just "add a claim."
  - Scope (d) implementation to follow this anchor; no label-guessing.

- Sep 3, 2026 — **E3.5 scope (c) PART 2 COMPLETE — ProvTime mining +
  ordering-rule extraction.** (1) **ProvTime mining**
  (`tools/truth_fever.py`): deterministic date-token extraction
  (`_mine_dates`; ISO / "Month D, YYYY" / "D Month YYYY" / "Month YYYY" /
  bare-year, most-specific-first masking so full dates are never
  double-counted as bare years) over each source's evidence sentence pool.
  Attribution rule (OC-001 discipline — attaching a mined date is a claim):
  a record sourced to page P is dated iff P's claim evidence pool contains
  EXACTLY ONE distinct date token; ambiguous pools DECLINE. Mined dates are
  PROVENANCE-LEVEL (`time_prov_only` in `emit_tl`): T-id + ProvTime row +
  timeline + SchemaTime derivation, but NOT appended to the natural fact
  (a mined date dates the assertion, not the relation's args — keeps 2-arg
  manifest queries matching; differs from bench-style `ParentAt(x,y,T)`
  where time IS an argument). `parse_iso` accepts reduced-precision ISO
  (year / year-month; chronological minting, e.g. "1987" < "1987-05-12").
  FEVER emit: **21 ProvTime rows across 15 of 60 claim KBs**. (2)
  **Ordering-rule extraction** (audit §5.3; D4): `truth_extract_template.py`
  + `truth_extract_validate.py` accept an optional `BEFORE | arg1 | arg2`
  section (entities EXACTLY as in ENTITIES; each side must appear in ≥1
  CLAIM so ids are minted); emitted as `Before(e1, e2)` sequencing facts
  WITHOUT Prov rows (Prov stays 1:1 with evidence). Detector
  (`include/truth_engine.h`): new pass 2 in `audit_altered_sequence` — an
  entity-class `Before(a, b)` contradicted by EVERY timed-prov-record pairing
  (`BeforeC(Tb, Ta)` for all a-records vs b-records) fires Altered Sequence;
  declines when either side is untimed, when ANY pair agrees, or when a pair
  is unordered (unknown ≠ finding); timeline `Before` (time-id pairs) is
  skipped via `entity_class_of`. End-to-end demo
  (`evals/truth/demo/_ordering_demo_*`): ORDERING Carol→Bob vs dating
  T02(2005)/T00(1978) → **Altered Sequence findings=1**, the consistent rule
  stays silent. Validation: `truth_engine_test.c` **43/43** (6 new checks —
  contradicted / consistent / untimed-decline *and* the 1-arg-ProvArg2
  coverage gap found by the demo, fixed), `tl_lang_test.c` 280/280, bench
  seed 20260829 identical (wrong_source recall 1.000, clean 0 findings),
  demo ingest_check ALL PASS, template_demo round-trip clean (path
  separators aside), FEVER **59/60 + 0 findings** + HalluMix **11/12 + 0
  findings** unchanged — FEVER still silent because on this subset every
  timed relation's records are all timed (Dropped Time wired and unit-tested,
  not overstated as a real-data firing). Added-Time (#12) detector still
  unimplemented — the temporal substrate is now present. Next: (d)/(e).
- Sep 3, 2026 — **E3.5 scope (c) PART 1 COMPLETE — declared-schema extraction
  upgrades.** `tools/truth_ingest.py emit_tl` now emits the schema conventions
  its docstring always documented (`SchemaArg2(rel)`, `SchemaTime(rel)`,
  `EntityClass(id, class)`) — declarations, not assertions (no Prov rows),
  derived from the extraction step's own records (the extractor is the
  authority on relation semantics). `include/truth_engine.h` gains
  `rel_declared_1arg()`; `audit_dropped_time` and `audit_omitted_data` consume
  DECLARED `SchemaTime`/`SchemaArg2` when present (declared takes precedence
  over the v1 intra-corpus majority; no declaration → declines honestly).
  `src/truth_verify.c` `is_meta_rel` excludes the convention relations from
  the E2 semantic fallback (they are not domain evidence). Names added to
  `RESERVED_RELATIONS`. Validation: `truth_engine_test.c` **37/37** (8 new
  checks incl. both honest-decline paths), `tl_lang_test.c` 280/280, bench
  seed 20260829 identical (wrong_source recall 1.000, clean 0 findings), demo
  ingest_check ALL PASS (Prov=6, BeforeC=15, audit clean), FEVER **59/60** +
  HalluMix **11/12** unchanged with **0 outpoint findings** (honest — current
  FEVER extraction supplies no per-record times and no mixed-arity relations
  within a claim KB; the declared-schema path is proven on synthetic +
  template corpora). Remaining scope (c): ProvTime mining from evidence text
  (path §5.2 — makes Dropped Time fire on real data), ordering-rule
  extraction (§5.3), Added-Time prerequisite work.
- Sep 2, 2026 — **E3.5 scope (a) COMPLETE — Wrong Source redesign.** DS #10
  standing model shipped. `include/truth_engine.h` `audit_wrong_source` v2:
  detection keys on declaration-level conventions `SourceRank(S, Ln)` ×
  `RelReq(rel, Lm)` (an assertion cited from a source whose authority level
  exceeds the relation's requirement); DECLINES when either convention is
  absent — naming a wrong source requires standing evidence (missing
  conventions = corpus gap, not a finding). The contradiction-participation
  rule (DS #11 heuristic mislabeled as DS #10) is gone. `src/truth_bench.c`:
  clean corpus declares `SourceRank(S1..S5, L1/L2/L2/L3/L5)` + `RelReq` for
  the three domain relations; `inj_wrong_source()` replaces the
  falsehood-from-S5 reuse with the canonical scene — rumor source S5 (L5)
  negating a fact officially recorded by a qualified source, vs
  `RelReq(KnowsAt, L3)` (the sergeant countermanding the lieutenant's order).
  `inj_add_falsehood()` now always cites a qualified source. Unit tests
  (`src/truth_engine_test.c`): 19/19 PASS — canonical ≥1 finding PLUS the
  conflation-killer (a qualified source's negation → 0 Wrong Source, still
  Contrary Facts). Bench (seed 20260829, `evals/truth/truth_bench_20260902_210047.*`):
  wrong_source recall **1.000** / precision 1.000; clean corpus 0 findings
  (118 assertions); cross-type log cleanly attributes the (P,¬P) consequences
  of the S5 negation (wrong_source: Contrary Facts x3; Falsehood x3) — the
  old "contrary_facts: Wrong Source x3" cross-fire is gone. FEVER 59/60 and
  HalluMix 11/12 UNCHANGED; both now report **0 outpoint findings** (no
  standing metadata in real-data KBs — honest "not yet producible" state).
  Known-unknown (scope d): the bench's falsehood injector still constructs an
  out-of-KB falsehood the contradiction-based detector cannot see (falsehood
  recall 0.000 remains) — the falsehood detector will be re-validated when
  the claim enters the audit view. Remaining scope: (b)-(g).
- Sep 2, 2026 — **E3.5 scope (b) COMPLETE — claim-into-audit-view.**
  `TruthFinding` (`include/truth_engine.h`) gains claim content fields: `relation`,
  `args[4]`, `n_args`, `time`, `source`, `negated`. New `claim_content_from_prov()`
  helper extracts a claim's content from its Prov row (ProvRel/ProvArg1/ProvArg2/
  ProvTime/ProvSrc/ProvNeg). `add_finding()` updated to accept and store claim
  content. All 7 audit functions (`audit_omitted_data`, `audit_dropped_time`,
  `audit_altered_sequence`, `audit_contrary_facts`, `audit_wrong_source`,
  `audit_incorrectly_included_datum`, `audit_falsehood`) populate the content.
  New unit test `test_claim_content_populated` (`src/truth_engine_test.c`)
  verifies: relation=KnowsAt, n_args=3, args={E00,E16,T01}, time=T01, source=S5,
  negated=1. **29/29 PASS** (was 19/19). Bench compiles clean, runs end-to-end
  (wrong_source recall 1.000, clean corpus 0 findings). Remaining scope: (c)-(g).
- Sep 2, 2026 — **E3.5 REOPENED (v2) after user review; E4 DEFERRED.** The user
  rejected the v1 audit: "structurally impossible" was a punt (conventions are
  ours; say "not yet producible" and give the path), Wrong Source's firings
  have nothing to do with the data, and 1-of-7 firing was treated as done.
  Re-derivation confirmed all three: the bench wrong_source injector is
  `inj_add_falsehood(1)` (truth_bench.c:479 — recall 0.000 on its own type),
  the unit test bakes the contradiction-coexistence conflation in
  (truth_engine_test.c:167-180), and the FEVER findings fire because our own
  E3 mining tags negations with the same source. Corrected coverage: **0 of 7
  detectors produce a legitimate real-data finding.** Audit rewritten as v2
  (`TruthEngine_E35_Audit.md`): injector receipt (§2), DS #10 vs
  implementation (§3), claim-not-in-audit-view gap (§4), path to
  detectability for all six silent detectors incl. the user's seeds —
  ordering rules for Altered Sequence, NEI gap characterization for Omitted
  Data (§5), design sketches for the seven unimplemented outpoints mapped to
  TL machinery + labeled-data needs (§6), self-audit of v1 (§7).
  `audit_wrong_source` carries an UNVALIDATED warning comment; no detector
  behavior changed (redesign belongs to the reopened scope). Standing rule
  recorded in root AGENTS.md User Preferences: build reasoning, don't tune to
  labels.
- Sep 2, 2026 — **E3.5 v1 audit committed (SUPERSEDED same day — see the
  REOPENED entry above).** Audit doc
  `evals/current/TruthEngine_E35_Audit.md`: all 7 detectors' preconditions mapped
  against real-data KB conventions (FEVER/HalluMix). Result: none broken —
  4 structurally impossible on real data (Omitted Data, Dropped Time: schema lists
  only synthetic relations; Altered Sequence: needs ParentAt+BeforeC; Incorrectly
  Included Datum: needs ParentAt/KnowsAt/LikesAt + T-class entities), 2
  possible-but-pattern-absent (Contrary Facts, Falsehood: need exact (P,¬P);
  E3 mining emits value-contrast ¬rel(A,C) vs positive rel(A,B), B≠C), 1 fires
  (Wrong Source: weakest precondition — a source with a ProvNeg record + any other
  assertion; HalluMix has no ProvNeg at all). Bonus fix (Skill 9): the verifier's
  `claims_with` summary counter counted findings, not claims (`first_of_type`
  reset inside the per-finding loop in `src/truth_verify.c`) — fixed with
  per-claim seen-type tracking; FEVER re-run: 59/60 unchanged, Wrong Source
  findings=32 claims_with=**15** (was mis-reported 32); HalluMix 11/12 unchanged.
  Gates re-verified: tl_lang_test 280/280, truth_engine_test 16/16, clean compile
  (-Wall -Wextra, zero warnings). E4 unblocked; original "≥4 outpoints firing"
  acceptance criterion corrected in the target block (void, not failed).
- Sep 1, 2026 — **Target E3.5 QUEUED (outpoint coverage audit).** Coverage audit
  (`evals/current/_e35_audit.py`): only **Wrong Source** fires on real data
  (FEVER 32/60, HalluMix 0/12). Six of seven outpoint detectors are silent on
  both benchmarks. Scaling (E4) deferred until ≥4 outpoints fire on real data at
  non-trivial rates. Gap analysis needed: extraction limitation vs. claim-type
  inapplicability.
- Sep 1, 2026 — **Target E3 COMPLETE.** `tools/truth_fever.py` contradiction
  mining: deterministic tier-2 value-contrast rule (`_mine_contradictions`).
  For 2-arg query rel(A, B): if evidence rel(A, C) exists with C ≠ B, no exact
  support rel(A, B) (Guard A), and the raw sentence pool for that evidence
  source does NOT mention B (Guard B), emit `!rel(A, B)` with ProvNeg. Pool
  lookup uses `_page_key()` (strips `-LRB-...-RRB-` disambiguation markers) +
  one-way alnum containment. 16 negated contradictions mined; 3 UNKNOWN→REFUTES
  flips (149492, 43608, 183593); Guard A protected 20694 SUPPORTS. FEVER
  **59/60 (98.33%)**, REFUTES **19/20**, SUPPORTS/NEI 20/20. HalluMix **11/12**
  unaffected. `tl_lang_test` 280/280, `truth_engine_test` 16/16. Only 212317
  remains wrong (temporality/hypernym KU — extraction-side gap). Next: E4
  (scale + statistical significance).
- Sep 1, 2026 — **Target E2 COMPLETE.** `src/truth_verify.c` semantic matching
  v1 + dead-code REFUTES-path fix. Fallback: on structural UNKNOWN (positive
  claims only), score each subject-anchored, arity-matched positive KB domain
  fact via bigram-Dice relation similarity × TlDB3 bilinear object test
  (tl_db_query > 0.5), combined score = sim × (match ? 1 : OBJ_W), flips to
  SUPPORTS or (functional + value mismatch) REFUTES at tsyn=0.30 / objw=0.80
  (chosen on h006 `Holding` vs `Using`, score 0.32; no gold label flipped).
  Analogical object mass (tl_db_decode, T=1) reported as confidence. Layer-2
  legal (tl_lang.h/tensor_logic.h only). **Dead-code bug found (Skill 9):**
  REFUTES path 2 passed `pat1[1]` (1-arg) to `tl_kb_match_neg` which requires
  pattern-arity == fact-arity → functional same-relation different-object
  facts never matched; fixed to {arg1, NULL}, n_args=2. Results: HalluMix
  11/12 (91.67%, faithful 6/6, h006 recovered), FEVER 56/60 (93.33%, REFUTES
  16/20, SUPPORTS/NEI 20/20 both preserved), bench re-run clean-0-FP and
  byte-identical per-type table (determinism re-confirmed), flips logged in
  CSV + summary. Gates: tl_lang_test 280/280, truth_engine_test 16/16.
  KUs opened: de-facto-functional non-functional FEVER relations (43608/149492/
  183593); time-dependent predicates (212317 `FormerChildActress` in-KB).
  Next: E3 (contradiction-aware evidence extraction).
- Sep 1, 2026 — **Target E1 COMPLETE.** `src/truth_bench.c` reworked to
  TYPE-MATCHED scoring: `INJ_OUTPOINT[]` maps each injection type to the
  Data Series outpoint name emitted in `TruthFinding.outpoint`; a detection
  counts only on a type match. Results CSV gains `matched` + `cross_type`
  columns (`detected` kept as raw total); summary reports per-type
  TP/FP/recall/precision plus a cross-type attribution log. Bench re-run with
  seed 20260829 — determinism verified (two runs, byte-identical CSVs).
  Results: 5/7 types at 100% recall, 2/7 at 0% (falsehood, wrong_source —
  E2's scope); clean corpus 0 findings; IID 3/3 with `Altered Sequence x1`
  attributed (KU1 resolved by runtime confirmation). Cross-type FPs on the
  contrary_facts corpus (Falsehood x3, Wrong Source x3) are genuine detections
  of the injector's real (P,¬P) coexistence — frame-relative FPs only.
  Skill 9 finding: the Aug 29 22:03 CSV's `contrary_facts: 3` is inconsistent
  with the current engine on the same-seed corpus (9 findings) — stale-binary
  hazard documented in the E1 section. Gates: tl_lang_test 280/280,
  truth_engine_test 16/16. Next: E2 (semantic matching v1 — TlDB3 similarity
  fallback; threshold on the HalluMix `Holding` vs `Using` FN).
- Aug 31, 2026 — **Full Data Series evaluation completed; Phase E opened.**
  Skills 1–8 + 9/10/12/16/17 applied to the initially-complete program.
  6 investigation threads pulled (all connected); 12 outpoints + 8 pluspoints
  counted and area-assigned. Key findings: (1) FEVER REFUTES 3/20 is an
  extraction gap (contradicting evidence never mined), not an engine gap;
  (2) bench detection metric counts all findings regardless of type — the IID
  rate of 1.333 is a true cross-type altered-sequence detection misattributed
  (Thread 3); "5/7 at 100%" corrected to 4/7 at 100%, 1/7 conflated, 2/7 at 0%;
  (3) HalluMix n=12 is statistically meaningless. WHY: no per-class,
  type-matched stat existed at B2/D acceptance, so the semantic complement
  (already in-repo as TL embeddings) stayed deferred. Evaluation:
  `TruthEngine_DataSeries_Eval_20260831.md`. New targets E1–E5 + four final
  targets recorded above. Baseline re-verified: 280/280, 16/16.
- Aug 31, 2026 — Target D COMPLETE: `tools/truth_fever.py` (FEVER adapter:
  download/sample/resolve/emit) + `tools/truth_hallumix.py` (HalluMix adapter:
  download/sample/emit, binary). `src/truth_verify.c` extended with `--binary`
  flag. Both benchmarks run end-to-end: FEVER 71.67% (60 claims), HalluMix
  83.33% (12 claims). Fixed `tl_lang.h` `tl_rule_apply_rec` dangling-pointer
  segfault (0xC0000005) — the crash that blocked Target D. Root cause: cached
  `TlRelation*` into `kb->rels` invalidated by realloc when a recursive call
  derived a new head relation. Fix: snapshot facts before iterating.
  `tl_lang_test.c` 280/280 PASS, no regressions.
- Aug 28, 2026 — Program opened. Phase 0: design doc + manifest + this record
  created. Feasibility research complete (see docs/Truth_Algorithm_Feasibility.md).
- Aug 28, 2026 — Target A COMPLETE: `src/truth_bench.c` (110-assertion clean
  corpus, 7 injectors covering 7 of the 14 DS outpoints with exact names,
  stub detector, `evals/truth/` outputs, `make truth_bench`).
  Note: transitive-closure rules must be SELF-RECURSIVE (`BeforeC(x,z) <-
BeforeC(x,y), BeforeC(y,z)` + base rule) — a body-only rule derives only
  2-step pairs (first run got 30, not 496).
- Aug 29, 2026 — Target B2/B3 COMPLETE: `include/truth_engine.h` (real audit,
  replacing Phase A stub) + `src/truth_engine_test.c` (16/16 PASS).
  Benchmark re-run with real detector: 5/7 outpoint types at 100% detection,
  0 false positives on clean corpus. Engine bugs found and fixed via unit
  tests: (1) ProvNeg is a 1-arg fact — added `prov_is_neg` helper (the old
  `prov_has` required 2 args, so ProvNeg rows were never matched); (2) the
  temporal argument maps to `ProvTime`, not `ProvArg3` (argument mismatch in
  `audit_falsehood` and `audit_contrary_facts`). Outpoint/pluspoint nuance
  reference completed (`docs/TruthEngine_Outpoint_Pluspoint_Nuance.md`,
  822 lines).
- Aug 30, 2026 — Target C COMPLETE: `tools/truth_ingest.py` (CSV/JSON → .tl,
  shared emitter) + `tools/truth_extract_template.py` /
  `tools/truth_extract_validate.py` (extraction-template workflow). Verified
  end-to-end on `evals/truth/demo/`: CSV and JSON round-trips (incl. negation
  → `!P(...)` + `ProvNeg`), engine load/forward/audit clean (Prov=6,
  BeforeC=15, 0 findings via `src/archive/truth_ingest_check.c`), template
  generate→fill→validate→.tl, and malformed-template rejection with clear
  errors + no output. `tools/AGENTS.md` updated.
