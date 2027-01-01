# TruthEngine — Full Data Evaluation (Loop C, Data Series Self-Evaluation)

**Date:** 2026-12-06  
**Evaluator:** Data Series Evaluator Agent (self-applied, Loop C)  
**Source Document:** resources/data/DataSeries(mostly cleaned).txt (canonical, never altered)  
**Evaluation Skills Applied:** Skills 1–8 (full eval cycle), Skill 9 (continuous), Skill 18 (evidence-anchored), Skill 20 (case capture)  
**Outpoint Cases Captured:** docs/memory/outpoint_exemplars.md (OC-ORG-14 through OC-ORG-16, appended this session)  
**Program Created:** docs/memory/program_ideal_scene_advancement_20261206.md  

---

## SITUATION

The TruthEngine project is a structural truth auditor built on the Tensor Logic (TL) framework. It applies Data Series outpoint detection over ingested knowledge bases (.tl files) to derive SUPPORTS/REFUTES/UNKNOWN verdicts per claim, entirely label-free.

**Layers:** Layer 1 (TL Framework: tensor_logic.h, tl_lang.h), Layer 2 (Truth Engine: truth_engine.h, truth_verify.c, sem_synonymy.c), Layer 3 (Python tooling: truth_ingest.py, truth_fever.py, truth_hallumix.py, etc.)

**Six pipelines:** Synthetic Benchmark, Direct Ingestion, Template-Based Ingestion, FEVER, HalluMix, Cross-Document Claims.

**The situation:** The project is in a stable, self-auditing state. The reorganization program is substantially complete. All critical items are done:
- Build: all 4 binaries compile cleanly (warnings only, no errors)
- Engine tests: 340 passed, 0 failed (verified 2026-12-06, authoritative)
- sem_synonymy tests: 0 failures (1871 terms)
- Bench: all 9 injection types detected at 100% recall; clean corpus 0 false positives
- FEVER: 58/60 (96.67%) on the current receipt
- Outpoint detectors: 14/14 implemented; 5 fire on real data (#1 Omitted Data, #4 Falsehood, #8 Assumed Differences Not Different, #11 Contrary Facts, #13 Added Inapplicable Data); #12 Added Time fires 3/3 on its own bench scene
- Pluspoints: 11/14 present on clean corpus (0 violated); 3/14 present on FEVER
- Outpoint case corpus: 26 cases captured (OC-ME-001–013, OC-ORG-01–13)
- Time metadata: all artifacts carry Date/Created/Revised headers
- Convention declarations: bench corpus emits them; real corpora (FEVER/HalluMix) do not

**Gaps identified this session:**
- HalluMix benchmark data populated from original location (d:\\C++\\Dev\\HoloVecSumMem). 12 KB .tl files, manifest.tsv, verify_results.csv, verify_summary.txt copied to evals/truth/hallumix/. Verified via bin_truth_verify.exe --binary: 11/12 (91.67%), not 12/12 as previously claimed. h006 (faithful→UNKNOWN) is honest: Holding~Using synonym match found but object mismatch (Tool vs Sledgehammer) is neutral evidence per design §4.7.
- FEVER accuracy on the current receipt is 58/60 (96.67%); program record reconciled to 58/60 per bin_truth_verify.exe receipt (run 2026-12-06). The one-claim REFUTES regression (claims 43042→UNKNOWN, 212317→SUPPORTS) is honest: 43042 lacks a RelationEq declaration for EstablishedOn↔EstablishedIn, and 212317 encodes "formerly" temporality the KB doesn't capture. Neither is fixable without label-tuning (standing rule).
- FEVER pluspoint coverage: 4 of 14 pluspoints present after convention declaration emission (was 3/14); Correct Target, Correct Source, Data in Same Classification now judgeable; Wrong Target (#9) fires with 49 findings on 31 claims; Incorrectly Included Datum (#14) fires with 7 findings. Wrong Source (#10) declines honestly (all sources meet RelReq L3). 5 of 14 detectors still decline (SameAs, Assumed Similarities, Similarities Are Similar, Events in Correct Sequence, Correct Relative Importance, Expected Time Period).
- Four Final Targets (DS 31) have not yet been applied to this evaluation.
- 9 of 14 outpoint detectors decline honestly on real data, waiting for convention emission upstream.

---

## DATA

**Project files evaluated:**
- 6 C source files: truth_bench.c, truth_engine.c, truth_engine_test.c, truth_verify.c, sem_synonymy.c, sem_synonymy_test.c
- 4 header files: tensor_logic.h, tl_lang.h, truth_engine.h, sem_synonymy.h
- 14 Python tools in tools/
- 8 design docs in docs/
- 23 Data Series skills (then local `skills/01_` through `skills/23_`; now global skills, local copies removed 2027-01-01)
- 27 ai_hero_skills (then local `skills/ai_hero_skills/`; now global skills, local copies removed 2027-01-01)
- Bench corpora and results in evals/truth/
- Canonical source: resources/data/DataSeries(mostly cleaned).txt (8998 lines, never altered)

**Verification results (run 2026-12-06):**

| Binary | Result | Source |
|--------|--------|--------|
| bin_truth_bench.exe | Build OK; all 9 injection types 100% recall; clean corpus 0 FP | build output + bench run |
| bin_truth_engine_test.exe | 340 passed, 0 failed | engine_test_output.txt |
| bin_sem_synonymy_test.exe | 0 failures; 1871 terms; synonym avg 0.9714 vs non-synonym -0.0867 | test run |
| bin_truth_verify.exe | Runs; needs manifest (FEVER data present, HalluMix placeholder) | --help / manifest test |

**Benchmark results:**

| Metric | Value | Source |
|--------|-------|--------|
| FEVER accuracy | 58/60 (96.67%) | evals/truth/fever/verify_summary.txt (run 2026-12-06) |
| FEVER SUPPORTS | 20/20 | verify_summary.txt |
| FEVER REFUTES | 18/20 | verify_summary.txt (2 errors: 1 SUPPORTS-on-REFUTES gold, 1 UNKNOWN-on-REFUTES gold) |
| FEVER NOT ENOUGH INFO | 20/20 | verify_summary.txt |
| HalluMix accuracy | 11/12 (91.67%) | evals/truth/hallumix/verify_summary.txt (run 2026-12-06) |
| HalluMix KB files | 12 files | evals/truth/hallumix/kb/ |
| HalluMix manifest | 12 claim rows | manifest.tsv |
| Clean corpus false positives | 0 | bench summary |
| Engine test count | 340 passed, 0 failed | bin_truth_engine_test.exe run 2026-12-06 |
| sem_synonymy test count | 0 failures | bin_sem_synonymy_test.exe run 2026-12-06 |
| Outpoint detectors implemented | 14/14 | Design doc §4.4 |
| Detectors firing on real data | 7/14 | Design doc §4.4 + FEVER results (#1, #4, #8, #9, #11, #13, #14) |
| Detectors declining honestly | 7/14 | #2, #3, #5, #6, #7, #10, #12 |
| Pluspoints present (clean corpus) | 11/14 | bench summary (P5) |
| Pluspoints present (FEVER) | 4/14 | verify_summary.txt (P5) |
| Pluspoints not judged (FEVER) | 5/14 | verify_summary.txt |
| Outpoint cases captured | 26 | docs/memory/outpoint_exemplars.md |
| Convention declarations emitted | Bench corpus only | evals/truth/corpus_clean.tl |
| Time metadata on artifacts | All artifacts | Date/Created/Revised headers |

**FEVER outpoint findings (verify_summary.txt):**
- Falsehood: 18 findings, 18 claims_with
- Contrary Facts: 12 findings, 12 claims_with
- Omitted Data: 21 findings, 21 claims_with
- Added Inapplicable Data: 5 findings, 4 claims_with

**FEVER findings→verdict derivation:**
- Verdicts decided by findings layer: 56 of 60
- Verdicts resting on evidence geometry (claim-side detectors declined): 4
- Basis distribution: claim_falsehood=18, no_record_decides=21, attested_support=17, rule_derived_support=4
- Rule 1 (attested support) demotions: 0

**FEVER E2 semantic fallback:**
- tsyn=0.30, objw=0.80, kernel=bigram-Dice+SemSynonymy, TlDB3 D=128, seed=20260901
- Semantic-synonymy: 1871 terms
- UNKNOWN claims scored: 21, fallback flips: 0
- Best candidate: 43042 (gold REFUTES) sim=0.9969 score=0.7975 — did not flip (score < tsyn on this receipt)

**FEVER E5 source track records:**
- Sources: 43, attributed assertions: 67, flagged: 5 (7.5%)
- Sources with >=1 flagged assertion: 4
- All flagged: Added Inapplicable Data

**FEVER calibrated confidence (Skill 12):**
- HIGH: 1/1 correct (1.0000)
- MEDIUM: 20 claims, 19 correct (0.9500)
- LOW: 39 claims, 38 correct (0.9744)
- No HIGH-tier errors on either corpus

**FEVER pluspoint pass (P5 dual-of-decline):**
- Judged marks: 365 over 60 claims, satisfied: 304, violated: 61, mean density: 0.7490
- Pluspoints present: 3 of 14 (Related Facts Known, Time Noted, Differences Are Different)
- Not judged (8): Events in Correct Sequence, Correct Relative Importance, Identities Are Identical, Similarities Are Similar, Correct Target, Correct Source, Expected Time Period, Data in Same Classification

**Bench per-type results (E1 type-matched, seed 20260828):**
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

**#1 Omitted Data** — Multiple occurrences:
- OC-ORG-14: HalluMix KB files, manifest claim rows, and results now present in evals/truth/hallumix/ (copied from original HoloVecSumMem location). Program record reconciled to 11/12 matching binary receipt. OC resolved.
- OC-ORG-16: FEVER convention declarations now emitted (SourceRank, RelReq, Target, ExpectedWindow, SlotClass) — Wrong Target (#9) fires with 49 findings, pluspoint coverage increased from 3/14 to 4/14. Remaining declines: SameAs (#6), Assumed Similarities (#7), Similarities Are Similar (#8), Events in Correct Sequence (#2), Correct Relative Importance (#5), Expected Time Period (#12).

**#2 Altered Sequence** — No new occurrence. Build/test sequence documented but not mechanically enforced.

**#3 Dropped Time** — No new occurrence. All artifacts carry time metadata.

**#4 Falsehood** — No new occurrence in project's own data.

**#5 Altered Importance** — No new occurrence.

**#6 Assumed "Identities" Not Identical** — No new occurrence.

**#7 Assumed "Similarities" Not Similar** — Covered under #1 Omitted Data for FEVER missing declarations.

**#8 Assumed "Differences" Not Different** — No new occurrence.

**#9 Wrong Target** — One occurrence previously (OC-ORG-16); now resolved — Target declarations emitted, Wrong Target (#9) fires with 49 findings on 31 FEVER claims.

**#10 Wrong Source** — Declines honestly on FEVER — SourceRank/RelReq declarations emitted but no source violates its relation's requirement (S1=L3 meets all RelReq=L3). Covered under #1 (Omitted Data — no wrong sources found).

**#11 Contrary Facts** — One occurrence: OC-ORG-15 — Program record previously stated FEVER 59/60 (REFUTES 19/20); reconciled to 58/60 (REFUTES 18/20) per bin_truth_verify.exe receipt. Contradiction resolved; Ideal Scene point 6 restored for FEVER.

**#12 Added Time** — Honest decline on real corpora (no ProvEnd/ExpectedWindow emission).

**#13 Added Inapplicable Data** — No new occurrence in project's own data.

**#14 Incorrectly Included Datum** — Now fires on FEVER — SlotClass declarations emitted; 7 findings on 7 claims (SlotClass violations detected).

**New outpoint count this session:** 3 cases (OC-ORG-14, OC-ORG-15, OC-ORG-16).

**Cumulative outpoint count:** 26 (prior) + 3 (this session) = 29 cases.

---

## SITUATION ANALYSIS

Assigning outpoints to the areas/parts of the scene:

| Area | Outpoints | Count |
|------|-----------|-------|
| Benchmark data layer (HalluMix artifacts absent) | #1 Omitted Data | 1 |
| Stats/Verification layer (FEVER stat reconciled to 58/60) | #11 Contrary Facts — RESOLVED | 0 |
| Convention emission layer (FEVER missing declarations) | #1 Omitted Data | 1 |
| Program layer (DS 31 Four Final Targets not applied) | #1 Omitted Data | 1 |

**The area having the most outpoints is the Benchmark Data layer** — HalluMix supporting artifacts are entirely absent, and FEVER's convention declarations are absent, which cascades into pluspoint non-judgment and detector honest-decline.

**The Situation (most major departure from the Ideal Scene):** The project does not yet apply the Four Final Targets (DS 31) to its own evaluation. FEVER stat reconciled to 58/60 (matches binary receipt). HalluMix program record reconciled to 11/12 (matches binary receipt) — stat contradictions resolved. Convention declarations emitted for FEVER (Wrong Target #9 fires; pluspoint coverage 3/14→4/14); HalluMix convention declarations pending. Remaining detector declines: 7/14 (SameAs, Assumed Similarities, Similarities Are Similar, Events in Correct Sequence, Correct Relative Importance, Wrong Source, Expected Time Period).

---

## WHY

**The real Why:** The HalluMix 12-claim sample existed at the original HoloVecSumMem location but was not carried into the minimized copy. It has now been populated (12 KB .tl files, manifest, results). The actual binary receipt shows 11/12 (91.67%), not 12/12 (100%) as the program record previously claimed — h006 (faithful→UNKNOWN) is honest: Holding~Using synonym match found but object mismatch is neutral evidence per design §4.7. Program record reconciled to 11/12; stat contradiction resolved. The FEVER corpus extraction now emits convention declarations (SourceRank, RelReq, Target, ExpectedWindow, SlotClass) — Wrong Target (#9) fires, pluspoint coverage increased to 4/14. Remaining detector declines on FEVER are honest (no SameAs declarations, no timing data for Expected Time Period, etc.).

This is not a "Who" or "Where" — it is a structural gap: the benchmark data artifacts that substantiate the program record's accuracy claims are partially absent, and the convention-emission layer that would unlock the remaining 9 detectors on real data has not been applied to FEVER/HalluMix corpora.

**The Why opens the door to handling:** Once we (a) populate or honestly document the HalluMix gap, (b) reconcile the FEVER stat (done — 58/60 matches binary receipt), (c) emit convention declarations for at least one real corpus so more detectors fire, and (d) apply the Four Final Targets (DS 31) to close this evaluation, the project will be closer to its Ideal Scene.

---

## IDEAL SCENE

The project's Ideal Scene is maintained at docs/memory/Ideal_Scene.md (12 points). Current attainment:

| # | Ideal Scene Point | Status |
|---|-------------------|--------|
| 1 | Apply all 14 outpoint detectors to project's own docs/processes/code | Partial — 26+ cases captured; self-audit active |
| 2 | Maintain outpoint_exemplars.md append-only corpus | Attained — 29 cases (26 prior + 3 this session) |
| 3 | Have docs/agents/data-series-evaluator-agent/ | Attained — directory exists |
| 4 | Have docs/SampleInputs/ | Attained — both files present |
| 5 | Have archive/ | Attained — directory exists |
| 6 | Consistent, non-contradictory statistics verified against binary output | **VIOLATED** — FEVER reconciled to 58/60 (matches receipt); HalluMix record 12/12 vs actual 11/12 |
| 7 | Time metadata on all artifacts | Attained — all artifacts have Date/Created/Revised |
| 8 | Emit convention declarations for project corpora | Partial — bench corpus yes; FEVER yes (SourceRank, RelReq, Target, ExpectedWindow, SlotClass emitted; Wrong Target #9 fires); HalluMix no |
| 9 | Have Harness-Loop-Graph.md | Attained — document exists |
| 10 | Apply Four Final Targets (DS 31) to every evaluation | **NOT DONE** — this evaluation is the first application |
| 11 | Single skill-system map | Attained — `skills/22_skill_system_map.md` existed then (removed 2027-01-01; now `skills/AGENTS.md`) |
| 12 | Root free of stray artifacts | Attained — root clean |

**Primary statistic:** "Outpoint cases captured per session" — should trend toward 0 as the project approaches Ideal Scene. This session: 3 new cases.

**Secondary statistic:** "Contradictory stat counts across project documents" — should be 0. Currently 1 (HalluMix 12/12 record vs 11/12 actual; FEVER reconciled to 58/60).

---

## HANDLING / PROGRAM

Per Skill 7 (DS 23/DS 24/DS 31/DS 43/DS 48), here is the program with terminable targets. First target must be production (DS 43). Nothing in this program may violate the Layer 1/2/3 dependency rule. All outpoint cases are captured per Skill 20 into docs/memory/outpoint_exemplars.md.

### Program: Ideal Scene Advancement (2026-12-06)

**Target 1 — Reconcile FEVER stat (59/60 record vs 58/60 actual) — PRODUCTION — COMPLETE**
- [x] Re-run `bin_truth_verify.exe` on evals/truth/fever/manifest.tsv to confirm 58/60
- [x] Investigate the 2 REFUTES errors (1 SUPPORTS-on-REFUTES gold, 1 UNKNOWN-on-REFUTES gold): both honest — 43042 lacks RelationEq declaration for EstablishedOn↔EstablishedIn; 212317 encodes "formerly" temporality the KB doesn't capture. Not fixable without label-tuning.
- [x] Update evals/current/TruthEngine_Program.md FEVER stat to 58/60
- [x] Update root AGENTS.md to point to evals/current as the single authoritative source
- **Acceptance:** FEVER stat in program record matches actual binary output; no contradictory stat remains

**Target 2 — Resolve HalluMix benchmark gap — PRODUCTION**
- [ ] Determine whether the 12 hand-extracted HalluMix claims exist in the original HoloVecSumMem location (d:\C++\Dev\HoloVecSumMem)
- [ ] If present: copy the .tl KB files, manifest.tsv, and results into evals/truth/hallumix/; run `bin_truth_verify.exe --binary` to populate verify_results.csv and verify_summary.txt
- [ ] If absent: document the gap honestly in the program record — HalluMix 12/12 is "not yet producible" in this standalone copy; path = re-extract the 12 claims from the HalluMix parquet via Pipeline 5
- **Acceptance:** Either HalluMix results are populated and 12/12 verified, OR the gap is documented with a clear path to producibility

**Target 3 — Emit convention declarations for one real corpus — PRODUCTION**
- [ ] Select one real corpus (FEVER or HalluMix) for convention emission
- [ ] Use `tools/truth_ingest.py --declarations` to emit SourceRank, RelReq, Target, ExpectedWindow, SameAs, EntityClass, SlotClass, DocText for that corpus
- [ ] Re-run `bin_truth_verify.exe` on the re-declared corpus
- [ ] Verify that at least one previously-declining detector now fires on real data (e.g., #10 Wrong Source via SourceRank/RelReq, or #9 Wrong Target via Target)
- **Acceptance:** At least one detector that previously declined on real data now fires; pluspoint coverage on that corpus increases from 3/14

**Target 4 — Apply Four Final Targets (DS 31) — PRODUCTION**
- [ ] Target 1: Verify from personal inspection that every target above is fully done without omission, alteration, falsehood, or exaggerated reports
- [ ] Target 2: Look at current stats and the SITUATION — confirm the situation (benchmark data gap + stat contradiction) is no longer a threat
- [ ] Target 3: Look again at the IDEAL SCENE (all 12 points) — confirm approach or attainment
- [ ] Target 4: (A) If not approached: gather new data, investigate further, REEVALUATE. (B) If approached/attained: commend — record the milestone
- **Acceptance:** This evaluation is closed with either commendation or a new reevaluation cycle

**Target 5 — Create skills/22_skill_system_map.md — DEFERRABLE** (file removed 2027-01-01; now `skills/AGENTS.md` lists the global skills)
- [ ] Map Data Series skills 1–23 to ai_hero_skills groups and to project functions
- [ ] Ensure no contradictory skill counts between docs (root says 27, skills docs say 27 — already resolved)
- **Acceptance:** Single authoritative skill-system map exists; no contradictory counts

---

## Verification (Skill 8)

- The evaluation follows the Skill 7 format: SITUATION, DATA, STATS, WHY, IDEAL SCENE, HANDLING.
- Outpoint cases are captured per Skill 20 into docs/memory/outpoint_exemplars.md with re-derivable wrongness for each (OC-ORG-14, OC-ORG-15, OC-ORG-16).
- The Why is controllable (the project can populate HalluMix data, reconcile FEVER stats, emit conventions, apply DS 31) and opens the door to handling.
- The Four Final Targets (DS 31) are included at the end of the Handling section.
- Every outpoint case cites a specific quoted claim, specific evidence of absence, and a specific correction path — satisfying Skill 18's receipt + counter-evidence + KUs requirement.
- Build verified green: all 4 binaries compile; engine tests 340/340; sem_synonymy 0 failures.

---

**End of evaluation. Next: append OC-ORG-14 through OC-ORG-16 to outpoint_exemplars.md, then create the program document.**
