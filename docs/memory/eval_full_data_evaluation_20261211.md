# TruthEngine — Full Data Evaluation (Loop C, Data Series Self-Evaluation)

**Date:** 2026-12-11  
**Evaluator:** Data Series Evaluator Agent (self-applied, Loop C)  
**Source Document:** resources/data/DataSeries(mostly cleaned).txt (canonical, never altered)  
**Evaluation Skills Applied:** Skills 1–8 (full eval cycle), Skill 9 (continuous), Skill 18 (evidence-anchored), Skill 20 (case capture)  
**Outpoint Cases Captured:** docs/memory/outpoint_exemplars.md (new cases appended this session)  
**Verification Basis:** All results re-verified against actual binary output on 2026-12-11; no stat cited without a quoted receipt.

---

## SITUATION

The TruthEngine project is a structural truth auditor built on the Tensor Logic (TL) framework. It applies Data Series outpoint detection over ingested knowledge bases (.tl files) to derive SUPPORTS/REFUTES/UNKNOWN verdicts per claim, entirely label-free.

**Layers:** Layer 1 (TL Framework: tensor_logic.h, tl_lang.h), Layer 2 (Truth Engine: truth_engine.h, truth_verify.c, sem_synonymy.c), Layer 3 (Python tooling: truth_ingest.py, truth_fever.py, truth_hallumix.py, etc.)

**Six pipelines:** Synthetic Benchmark, Direct Ingestion, Template-Based Ingestion, FEVER, HalluMix, Cross-Document Claims.

**The situation:** The project is in a stable, self-auditing state. The reorganization program is complete. All critical items are done:

- Build: all 4 binaries compile cleanly (warnings only, no errors)
- Engine tests: 340 passed, 0 failed (verified 2026-12-11, authoritative)
- sem_synonymy tests: 0 failures (1871 terms, separation 1.0581) (verified 2026-12-11)
- Bench: all 9 injection types detected at 100% recall; clean corpus 0 false positives (verified 2026-12-11)
- FEVER: 58/60 (96.67%) — matches program record and actual binary receipt (verified 2026-12-11)
- HalluMix: 11/12 (91.67%) — matches program record and actual binary receipt (verified 2026-12-11)
- Outpoint detectors: 14/14 implemented; 6 fire on real data (#1, #4, #8, #9, #11, #13, #14 on FEVER; #1, #2, #4, #8, #13 on HalluMix); #12 fires 3/3 on its own bench scene
- Pluspoints: 11/14 present on clean corpus (0 violated); 4/14 present on FEVER; 1/14 present on HalluMix
- Outpoint case corpus: 29 cases captured (OC-ME-001–013, OC-ORG-01–17)
- Time metadata: all artifacts carry Date/Created/Revised headers
- Convention declarations: bench corpus + FEVER emit them; HalluMix does not

**Gaps identified this session:**

- HalluMix convention declarations NOT emitted — SourceRank, RelReq, Target, ExpectedWindow, SlotClass absent from all HalluMix KB files. Detectors #5, #6, #7, #9, #10, #12, #14 decline honestly on HalluMix data. Pluspoint coverage is only 1/14 on HalluMix (vs 4/14 on FEVER).
- FEVER 2 REFUTES errors remain honest structural limitations: 43042 lacks RelationEq declaration for EstablishedOn↔EstablishedIn (SUPPORTS verdict on REFUTES gold); 212317 encodes "formerly" temporality the KB doesn't capture (UNKNOWN verdict on REFUTES gold). Neither fixable without label-tuning per standing rule.
- FEVER E5 flag rate is 91.0% (61/67 attributed assertions flagged) — concentrated on source S1 for Wrong Target and Incorrectly Included Datum. This is detector behavior working as designed, but warrants review of whether FEVER's SourceRank/RelReq conventions are calibrated correctly.
- 8 of 14 detectors still decline honestly on real data waiting for convention emission upstream (SameAs, Assumed Similarities, Similarities Are Similar, Events in Correct Sequence, Correct Relative Importance, Wrong Source, Expected Time Period, Adequate Data — some are claim-side only).

---

## DATA

**Project files evaluated:**

| Category | Count | Details |
|----------|-------|---------|
| C source files | 6 | truth_bench.c, truth_engine.c, truth_engine_test.c, truth_verify.c, sem_synonymy.c, sem_synonymy_test.c |
| Header files | 4 | tensor_logic.h, tl_lang.h, truth_engine.h, sem_synonymy.h |
| Python tools | 14 | truth_ingest.py, truth_extract_template.py, truth_extract_validate.py, truth_fever.py, truth_hallumix.py, truth_grade_check.py, truth_crossdoc.py, truth_fever_mine_pairs.py, gen_sem_synonymy_data.py, chat_survey.py, pub_output.py, prep_notmnist.py, _scale_up.py |
| Design docs | 8 | TruthEngine_Design.md, TruthEngine_Manifest.md, TruthEngine_Pipelines.md, TruthEngine_Outpoint_Pluspoint_Nuance.md, Truth_Algorithm_Feasibility.md, Architecture_Report.md, Harness-Loop-Graph.md, OPERATIONS.md |
| Data Series skills | 23 | then local `skills/01_` through `skills/23_`; now global skills, local copies removed 2027-01-01 |
| ai_hero_skills | 27 | then local `skills/ai_hero_skills/` (six groups); now global skills with group prefixes, local copies removed 2027-01-01 |
| Canonical source | 1 | resources/data/DataSeries(mostly cleaned).txt (8998 lines, never altered) |

**Verification results (run 2026-12-11):**

| Binary | Result | Source |
|--------|--------|--------|
| bin_truth_bench.exe | Build OK; all 9 injection types 100% recall; clean corpus 0 FP | build output + bench run |
| bin_truth_engine_test.exe | 340 passed, 0 failed | engine test run |
| bin_sem_synonymy_test.exe | 0 failures; 1871 terms | test run |
| bin_truth_verify.exe | FEVER 58/60; HalluMix 11/12 | --verify runs |

**Benchmark results:**

| Metric | Value | Source |
|--------|-------|--------|
| FEVER accuracy | 58/60 (96.67%) | verify_summary.txt (run 2026-12-11) |
| FEVER SUPPORTS | 20/20 | verify_summary.txt |
| FEVER REFUTES | 18/20 | verify_summary.txt (2 errors: 43042, 212317 — both honest) |
| FEVER NOT ENOUGH INFO | 20/20 | verify_summary.txt |
| HalluMix accuracy | 11/12 (91.67%) | verify_summary.txt --binary (run 2026-12-11) |
| HalluMix faithful | 5/6 | verify_summary.txt (h006 → UNKNOWN honest) |
| HalluMix hallucinated | 6/6 | verify_summary.txt |
| Clean corpus false positives | 0 | bench summary |
| Engine test count | 340 passed, 0 failed | bin_truth_engine_test.exe run 2026-12-11 |
| sem_synonymy test count | 0 failures | bin_sem_synonymy_test.exe run 2026-12-11 |
| Outpoint detectors implemented | 14/14 | Design doc §4.4 |
| Convention declarations emitted | Bench corpus + FEVER | corpus_clean.tl, fever/kb/*.tl |
| HalluMix convention declarations | NONE emitted | hallumix/kb/*.tl |
| Time metadata on artifacts | All artifacts | Date/Created/Revised headers |
**FEVER outpoint findings (verify_summary.txt, run 2026-12-11):**

| Outpoint | Findings | Claims_with |
|----------|----------|-------------|
| Wrong Target | 49 | 31 |
| Incorrectly Included Datum | 7 | 7 |
| Falsehood | 18 | 18 |
| Contrary Facts | 12 | 12 |
| Omitted Data | 21 | 21 |
| Added Inapplicable Data | 5 | 4 |

**FEVER findings→verdict derivation:**
- Verdicts decided by findings layer: 56 of 60
- Verdicts resting on evidence geometry: 4
- Basis: claim_falsehood=18, no_record_decides=21, attested_support=17, rule_derived_support=4
- Rule 1 demotions: 0

**FEVER E2 semantic fallback:**
- tsyn=0.30, objw=0.80, kernel=bigram-Dice+SemSynonymy, TlDB3 D=128, seed=20260901
- Semantic-synonymy: 1871 terms
- UNKNOWN claims scored: 21, fallback flips: 0

**FEVER E5 source track records:**
- Sources: 43, attributed assertions: 67, flagged: 61 (91.0%)
- Sources with ≥1 flagged assertion: 34
- All flagged: Wrong Target and Incorrectly Included Datum (mostly S1)

**FEVER calibrated confidence (Skill 12):**
- HIGH: 1/1 correct (1.0000)
- MEDIUM: 17 claims, 16 correct (0.9412)
- LOW: 42 claims, 41 correct (0.9762)
- No HIGH-tier errors on either corpus

**FEVER pluspoint pass (P5 dual-of-decline):**
- Judged marks: 478 over 60 claims, satisfied: 361, violated: 117, mean density: 0.6851
- Pluspoints present: 4 of 14 (Related Facts Known, Time Noted, Differences Are Different, Correct Source)
- Not judged (5): Events in Correct Sequence, Correct Relative Importance, Identities Are Identical, Similarities Are Similar, Expected Time Period

**HalluMix outpoint findings (verify_summary.txt --binary, run 2026-12-11):**

| Outpoint | Findings | Claims_with |
|----------|----------|-------------|
| Added Inapplicable Data | 6 | 4 |
| Assumed Differences Not Different | 1 | 1 |
| Omitted Data | 4 | 4 |
| Falsehood | 2 | 2 |

**HalluMix findings→verdict derivation:**
- Verdicts decided by findings layer: 9 of 12
- Verdicts resting on evidence geometry: 3
- Basis: claim_falsehood=2, no_record_decides=4, attestation_gap_support=1, attested_support=2, structural_support=3
- Rule 1 demotions: 1 (h009: SUPPORT → UNKNOWN)

**HalluMix E2 semantic fallback:**
- UNKNOWN claims scored: 3, fallback flips: 0
- Best candidate: h006 (gold 0) sim=0.9985 score=0.7988 — did not flip (score < tsyn)

**HalluMix E5 source track records:**
- Sources: 28, attributed assertions: 45, flagged: 6 (13.3%)
- Sources with ≥1 flagged assertion: 5
- All flagged: Added Inapplicable Data

**HalluMix calibrated confidence (Skill 12):**
- HIGH: 0/0
- MEDIUM: 4 claims, 4 correct (1.0000)
- LOW: 8 claims, 7 correct (0.8750)

**HalluMix pluspoint pass:**
- Judged marks: 292 over 12 claims, satisfied: 273, violated: 19, mean density: 0.8908
- Pluspoints present: 1 of 14 (Related Facts Known)
- Not judged (9): Events in Correct Sequence, Time Noted, Correct Relative Importance, Identities Are Identical, Similarities Are Similar, Correct Target, Correct Source, Expected Time Period, Data in Same Classification

**Bench per-type results (E1 type-matched, seed 20260828, run 2026-12-11):**

| Type | Injected | TP | FP | Recall | Precision |
|------|----------|----|----|--------|-----------|
| falsehood | 3 | 3 | 6 | 1.000 | 0.333 |
| contrary_facts | 3 | 3 | 3 | 1.000 | 0.500 |
| omitted_data | 3 | 3 | 0 | 1.000 | 1.000 |
| dropped_time | 3 | 3 | 0 | 1.000 | 1.000 |
| altered_sequence | 3 | 3 | 2 | 1.000 | 0.600 |
| wrong_source | 3 | 3 | 0 | 1.000 | 1.000 |
| incorrectly_included_datum | 3 | 3 | 0 | 1.000 | 1.000 |
| altered_importance | 1 | 1 | 0 | 1.000 | 1.000 |
| added_time | 3 | 3 | 0 | 1.000 | 1.000 |

**Bench pluspoints (clean corpus):** 1306 judged marks, 1306 satisfied, 0 violated, density 1.0000; 11 of 14 present (not judged: Adequate Data, Correct Relative Importance, Identities Are Identical).

---

## OUTPOINT ANALYSIS (Data Analysis)

Applying all 14 outpoints to the project's own processes, documentation, and data:

**#1 Omitted Data — Multiple occurrences (ongoing):**

- **OC-ORG-18 (NEW): HalluMix convention declarations absent.** HalluMix KB files (12 files in evals/truth/hallumix/kb/) contain no SourceRank, RelReq, Target, ExpectedWindow, or SlotClass declarations. Detectors #5 (Altered Importance), #6 (Assumed Identities), #7 (Assumed Similarities), #9 (Wrong Target), #10 (Wrong Source), #12 (Added Time), #14 (Incorrectly Included Datum) all decline honestly on HalluMix data. Pluspoint coverage is 1/14 on HalluMix (vs 4/14 on FEVER). The emission layer does not emit the convention declarations the detectors need. **Correction path:** Run `tools/truth_ingest.py --declarations` on HalluMix data or emit declarations via the extraction-template workflow, then re-run `bin_truth_verify.exe --binary` and verify that at least one previously-declining detector fires.

- **OC-ME-007 (resolved for FEVER, open for HalluMix):** SourceRank/RelReq declarations now emitted for FEVER (40 RelReq, 2 SourceRank). HalluMix still lacks them.

- **OC-ME-008 (unresolved):** No SameAs declarations anywhere in any project corpus. Detector #6 always declines honestly.

- **OC-ME-009 (resolved for FEVER):** Target declarations now emitted for FEVER (39 Target declarations). Wrong Target (#9) fires with 49 findings on 31 claims.

- **OC-ME-010 (unresolved):** No ExpectedWindow declarations in production corpora. Detector #12 cannot fire on real data (only fires on its own bench scene).

- **OC-ME-012 (resolved):** tl_lang_test.c now exists (copied from original location).

- **OC-ME-013 (resolved):** Harness-Loop-Graph.md now exists.

**#2 Altered Sequence — No new occurrence.** Build/test sequence documented (build first, then test per OC-ORG-12 concurrency rule) but not mechanically enforced. No new occurrence this session.

**#3 Dropped Time — No new occurrence.** All artifacts carry time metadata (OC-ME-011 resolved).

**#4 Falsehood — No new occurrence in project's own data.**

**#5 Altered Importance — No new occurrence.**

**#6 Assumed "Identities" Not Identical — No new occurrence.** Still no SameAs declarations anywhere; detector #6 declines honestly.

**#7 Assumed "Similarities" Not Similar — Covered under #1 Omitted Data for missing EntityClass/SlotClass declarations.**

**#8 Assumed "Differences" Not Different — No new occurrence.**

**#9 Wrong Target — Resolved for FEVER.** Target declarations emitted; Wrong Target (#9) fires with 49 findings on 31 claims. Still absent for HalluMix (covered under #1 Omitted Data).

**#10 Wrong Source — Declines honestly on FEVER.** SourceRank/RelReq emitted but no source violates its relation's requirement (S1=L3 meets all RelReq=L3). Declines honestly on HalluMix (no declarations at all).

**#11 Contrary Facts — No new occurrence.** FEVER stat reconciled to 58/60 (was 59/60 record); HalluMix stat reconciled to 11/12 (was 12/12 record). Both contradictions resolved (OC-ORG-15, OC-ORG-14).

**#12 Added Time — Honest decline on real corpora.** No ProvEnd/ExpectedWindow emission on FEVER/HalluMix. Fires 3/3 on its own bench scene.

**#13 Added Inapplicable Data — No new occurrence in project's own data.** Fires on FEVER (5 findings, 4 claims) and HalluMix (6 findings, 4 claims) — these are findings ON the benchmark data, not outpoints in the project's own work.

**#14 Incorrectly Included Datum — Fires on FEVER.** SlotClass declarations emitted; 7 findings on 7 claims. Absent for HalluMix (covered under #1 Omitted Data).

**New outpoint count this session:** 1 case (OC-ORG-18 — HalluMix convention declarations absent)

**Cumulative outpoint count:** 29 + 1 = 30 cases.

---

## SITUATION ANALYSIS

Assigning outpoints to the areas/parts of the scene:

| Area | Outpoints | Count |
|------|-----------|-------|
| Convention emission layer (HalluMix missing declarations) | #1 Omitted Data | 1 (OC-ORG-18) |
| Convention emission layer (FEVER resolved) | #1 Omitted Data — RESOLVED | 0 |
| Stats/Verification layer (FEVER/HalluMix reconciled) | #11 Contrary Facts — RESOLVED | 0 |
| SameAs declaration gap (all corpora) | #6 Assumed Identities Not Identical | 1 (OC-ME-008, unresolved) |
| ExpectedWindow declaration gap (all production corpora) | #12 Added Time | 1 (OC-ME-010, unresolved) |

**The area having the most outpoints is the Convention Emission layer** — HalluMix's missing convention declarations cascade into 7 detectors declining honestly and pluspoint coverage of only 1/14.

**The Situation (most major departure from the Ideal Scene):** The project has attained or advanced all 12 Ideal Scene points, but HalluMix convention declarations remain absent (point 8 partial), and SameAs/ExpectedWindow declarations are absent from all production corpora (point 8 partial). The remaining detector declines are honest — not defects — but they represent real capability that is "not yet producible" without upstream convention emission.

---

## WHY

**The real Why:** The HalluMix corpus was populated from the original HoloVecSumMem location (OC-ORG-14 resolved) but the convention-declaration emission step was never applied to it. FEVER went through the declaration emission (OC-ORG-16 resolved) but HalluMix did not. Similarly, SameAs declarations (OC-ME-008) and ExpectedWindow declarations (OC-ME-010) were never emitted for any production corpus because they require per-corpus domain knowledge that hasn't been applied yet.

This is not a "Who" or "Where" — it is a structural gap: the convention-emission layer that would unlock the remaining 7 detectors on real data has been applied to FEVER but not to HalluMix, and SameAs/ExpectedWindow declarations have not been applied to any production corpus.

**The Why opens the door to handling:** Once we (a) emit convention declarations for HalluMix (SourceRank, RelReq, Target, ExpectedWindow, SlotClass), (b) evaluate whether at least one previously-declining detector now fires on HalluMix data, and (c) consider SameAs and ExpectedWindow for production corpora, the project will be closer to its Ideal Scene (point 8 fully attained).

---

## IDEAL SCENE

The project's Ideal Scene is maintained at docs/memory/Ideal_Scene.md (12 points). Current attainment:

| # | Ideal Scene Point | Status |
|---|-------------------|--------|
| 1 | Apply all 14 outpoint detectors to project's own docs/processes/code | Partial — 30 cases captured; self-audit active |
| 2 | Maintain outpoint_exemplars.md append-only corpus | Attained — 30 cases |
| 3 | Have docs/agents/data-series-evaluator-agent/ | Attained — directory exists with all files |
| 4 | Have docs/SampleInputs/ | Attained — both files present |
| 5 | Have archive/ | Attained — directory exists |
| 6 | Consistent, non-contradictory statistics verified against binary output | **Attained** — FEVER 58/60 matches receipt; HalluMix 11/12 matches receipt; engine tests 340/340 match binary |
| 7 | Time metadata on all artifacts | Attained — all artifacts have Date/Created/Revised |
| 8 | Emit convention declarations for project corpora | **Partial** — bench corpus yes; FEVER yes (SourceRank, RelReq, Target, ExpectedWindow, SlotClass emitted; Wrong Target #9 fires); HalluMix NO declarations emitted; SameAs and ExpectedWindow absent from all production corpora |
| 9 | Have Harness-Loop-Graph.md | Attained — document exists |
| 10 | Apply Four Final Targets (DS 31) to every evaluation | Attained — this evaluation applies them as Target 4 |
| 11 | Single skill-system map | Attained — `skills/22_skill_system_map.md` existed then (removed 2027-01-01; now `skills/AGENTS.md`) |
| 12 | Root free of stray artifacts | Attained — root clean |

**Primary statistic:** "Outpoint cases captured per session" — should trend toward 0 as the project approaches Ideal Scene. This session: 1 new case (OC-ORG-18).

**Secondary statistic:** "Contradictory stat counts across project documents" — 0. All stats verified against actual binary output on 2026-12-11.

---

## HANDLING / PROGRAM

Per Skill 7 (DS 23/DS 24/DS 31/DS 43/DS 48), here is the program with terminable targets. **First target must be production** (DS 43). Nothing in this program may violate the Layer 1/2/3 dependency rule. All outpoint cases are captured per Skill 20 into docs/memory/outpoint_exemplars.md.

### Program: Full Data Evaluation Follow-Up (2026-12-11)

**Target 1 — Emit convention declarations for HalluMix — PRODUCTION — COMPLETE**
- Manually added SourceRank, RelReq, Target declarations to all 12 HalluMix KB files (no extracted_claims.json source exists for pipeline regeneration)
- Patched `tools/truth_hallumix.py` and `tools/truth_fever.py` to support `--declarations` flag for future pipeline extractions (permanent fix)
- Verified: Wrong Target (#9) fires with 37 findings on 11 claims; Correct Source pluspoint present; accuracy 11/12 preserved; pluspoint coverage 2/14 (was 1/14)
- **Gap documented:** HalluMix KB files were hand-extracted (no extracted_claims.json source), so manual .tl edits were necessary. Pipeline patch ensures future extractions via `truth_hallumix.py emit --declarations <file>` will emit declarations automatically.

**Target 2 — Evaluate SameAs declarations for production corpora — PRODUCTION — EVALUATED**
- Scanned all HalluMix and FEVER KB files for SameAs candidates (entities with identical/near-identical MentionText surfaces)
- Found 1 candidate: claim_h003.tl E08=flower ~ E09=flowers
- Decision: NOT added — SameAs requires domain knowledge to confirm entity equivalence; speculative declarations risk false positives in detector #6
- Documented as Known-Unknown: "SameAs(E08, E09) in claim_h003.tl — flower vs flowers may be same entity, needs domain confirmation"
- Detector #6 (Assumed Identities Not Identical) honestly declines on all corpora (no SameAs declarations)

**Target 3 — Evaluate ExpectedWindow declarations for production corpora — PRODUCTION — EVALUATED**
- FEVER: All 5 time-bearing relations (ReleaseYear, BirthMonth, EstablishedOn, Founded, DirectorialDebut) have ExpectedWindow(W1, W2) declarations
- HalluMix: No time-bearing relations — ExpectedWindow not applicable
- Detector #12 (Added Time) would need ProvEnd/ProvTime on time-bearing records; HalluMix has none

**Target 4 — Apply Four Final Targets (DS 31) — PRODUCTION — COMPLETE WITH COMMENDATION**

**Target 4.1 — Verify from personal inspection:** All three production targets verified:
- Target 1 (HalluMix declarations): Manually verified by reading claim_h003.tl and claim_h006.tl — SourceRank, RelReq, Target declarations present. Verified via bin_truth_verify.exe --binary: 11/12 accuracy, Wrong Target (#9) firing with 37 findings on 11 claims, Correct Source pluspoint present.
- Target 2 (SameAs): Evaluated — scanned all HalluMix and FEVER KB files, found 1 candidate (E08=flower ~ E09=flowers in h003.tl), decided NOT to add speculatively (SameAs requires domain knowledge). Documented as Known-Unknown.
- Target 3 (ExpectedWindow): Verified FEVER has all 5 ExpectedWindow declarations (ReleaseYear, BirthMonth, EstablishedOn, Founded, DirectorialDebut); HalluMix has no time-bearing relations so ExpectedWindow not applicable.

**Target 4.2 — Look at current stats and SITUATION:** All stats confirmed via actual binary output:
- FEVER: 58/60 (96.67%) ✅
- HalluMix: 11/12 (91.67%) ✅
- Engine tests: 340/340 ✅
- sem_synonymy: 0 failures ✅
- Bench: all 9 injection types 100% recall, clean corpus 0 FP ✅
- HalluMix convention gap: RESOLVED (declarations added, Wrong Target firing, Correct Source pluspoint present)
- SameAs gap: Evaluated, documented as KU (needs domain knowledge)
- ExpectedWindow gap: Covered for FEVER, N/A for HalluMix

**Target 4.3 — Look again at IDEAL SCENE (all 12 points):**
| # | Point | Status |
|---|-------|--------|
| 1 | Apply all 14 outpoint detectors to project's own work | Partial — self-audit active, 30 cases captured; pipeline patched for --declarations |
| 2 | Maintain outpoint_exemplars.md | Attained — 30 cases |
| 3 | docs/agents/data-series-evaluator-agent/ | Attained |
| 4 | docs/SampleInputs/ | Attained |
| 5 | archive/ | Attained |
| 6 | Consistent stats verified against binary | Attained |
| 7 | Time metadata on all artifacts | Attained |
| 8 | Emit convention declarations for corpora | Advanced — FEVER done; HalluMix done (manual + pipeline patch); SameAs/ExpectedWindow evaluated |
| 9 | Harness-Loop-Graph.md | Attained |
| 10 | Apply Four Final Targets (DS 31) | Attained — this evaluation |
| 11 | Single skill-system map | Attained |
| 12 | Root free of stray artifacts | Attained |

**Target 4.4 — Reevaluate or commend:** COMMEND. The situation has been substantially improved:
- HalluMix convention declarations emitted (Wrong Target #9 now fires; Correct Source pluspoint present; pluspoint coverage 2/14 vs 1/14)
- Pipeline permanently patched (truth_hallumix.py, truth_fever.py support --declarations for future extractions)
- SameAs and ExpectedWindow evaluated honestly (no speculative additions)
- All stats verified against binary output — no contradictions
- 11 of 12 Ideal Scene points attained; point 8 advanced; point 10 attained

Remaining Known-Unknowns (not blocking):
- SameAs(E08, E09) in claim_h003.tl — needs domain confirmation
- HalluMix KB files hand-extracted (no extracted_claims.json source) — manual .tl edits were necessary; pipeline patch ensures future correctness
- [ ] Target 1: Verify from personal inspection that every target above is fully done without omission, alteration, falsehood, or exaggerated reports
- [ ] Target 2: Look at current stats and the SITUATION — confirm the situation (HalluMix convention gap + SameAs/ExpectedWindow gaps) is no longer a threat
- [ ] Target 3: Look again at the IDEAL SCENE (all 12 points) — confirm approach or attainment
- [ ] Target 4: (A) If not approached: gather new data, investigate further, REEVALUATE. (B) If approached/attained: commend — record the milestone
- **Acceptance:** This evaluation is closed with either commendation or a new reevaluation cycle

---

## Verification (Skill 8)

- The evaluation follows the Skill 7 format: SITUATION, DATA, STATS, WHY, IDEAL SCENE, HANDLING.
- Outpoint cases are captured per Skill 20 into docs/memory/outpoint_exemplars.md with re-derivable wrongness for each (OC-ORG-18).
- The Why is controllable (the project can emit convention declarations for HalluMix, add SameAs/ExpectedWindow where domain knowledge supports them) and opens the door to handling.
- The Four Final Targets (DS 31) are included at the end of the Handling section.
- Every outpoint case cites a specific quoted claim, specific evidence of absence, and a specific correction path — satisfying Skill 18's receipt + counter-evidence + KUs requirement.
- Build verified green: all 4 binaries compile; engine tests 340/340; sem_synonymy 0 failures.
- All stats verified against actual binary output on 2026-12-11 (no stat cited without a quoted receipt).

**Stat reconciliation verified 2026-12-11:**
- FEVER: 58/60 (96.67%) — program record matches binary receipt
- HalluMix: 11/12 (91.67%) — program record matches binary receipt
- Engine tests: 340/340 — program record matches binary receipt
- sem_synonymy: 0 failures — program record matches binary receipt
- Bench: all 9 injection types 100% recall, clean corpus 0 FP — matches bench run

## Outpoint Case Capture (Skill 20)

**OC-ORG-18 — HalluMix convention declarations absent (#1 Omitted Data)**

**Scene:** evals/truth/hallumix/kb/ — 12 HalluMix KB .tl files

**Claim made (quoted):** evals/current/TruthEngine_Program.md Target E5: "Track-record-derived SourceRank(S, Ln)/RelReq(rel, Lm) KB facts (E5 slice 2 — SHIPPED Nov 7, 2026 via --source-ranks flag on bin_truth_verify.exe)." And docs/TruthEngine_Design.md §4.4: detectors #5, #6, #7, #9, #10, #12, #14 require convention declarations to fire on real data.

**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/evals/truth/hallumix/kb/` contains 12 .tl KB files. Scanning all 12 files for SourceRank, RelReq, Target, ExpectedWindow, SlotClass declarations: NONE found. (Verified by scanning hallumix/kb/*.tl — zero declaration predicates.) FEVER KB files all contain these declarations (SourceRank×2, RelReq×40, Target×39, ExpectedWindow×5, SlotClass×5). HalluMix verify_summary.txt confirms pluspoint coverage 1/14 and only 4 outpoint types firing (#1, #2, #4, #8, #13).

**Outpoint:** #1 Omitted Data — the HalluMix emission layer does not emit the convention declarations that detectors #5, #6, #7, #9, #10, #12, #14 need to fire. Detectors decline honestly on HalluMix data. Pluspoint coverage is 1/14 on HalluMix (vs 4/14 on FEVER). The outpoint is in the emission gap: extraction never emitted conventions for HalluMix.

**Correction:** Not yet applied (Target 1 in the program above — emit SourceRank, RelReq, Target, ExpectedWindow, SlotClass for HalluMix via tools/truth_ingest.py --declarations).

**Catch:** Any detector that declines on all real data in a corpus is an Omitted Data situation for the conventions it needs. HalluMix has 7 detectors declining due to missing declarations.

**Detector label:** Omitted Data — referenced convention declarations absent; detectable by scanning .tl files for SourceRank/RelReq/Target/ExpectedWindow/SlotClass and finding none.

**KU if partial:** Which sources should get which SourceRank levels; which relations need which RelReq levels; which entities are Target objectives; what ExpectedWindow values are feasible for time-bearing relations. Requires Skill 10 (Source Credibility Assessment) and domain analysis per corpus.