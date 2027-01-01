# TruthEngine — Current Status (Single Source of Truth)

**Date:** 2027-01-01  
**Status:** Program PRODUCTION TARGETS COMPLETE — Address Sonnet 5.5 Architecture Critique (docs/memory/program_sonnet_critique_20261214.md): Targets 1-13 complete  
**Ready for new evaluation/program/checklist:** YES — Sonnet critique production targets 1-13 complete; parked upgrade program still has Targets 3-4 pending

**Current stats (verified 2026-12-31):**
- Engine acceptance tests: **340/340** (`bin_truth_engine_test.exe`, run 2026-12-31)
- Semantic-synonymy tests: **0 failures, 202 terms**, separation 1.0439 (`bin_sem_synonymy_test.exe`)
- FEVER: **23/60 (38.33%)** — blind extraction; SUPPORTS 1/20, REFUTES 2/20, NOT ENOUGH INFO 20/20; receipt `evals/truth/fever/verify_summary.txt` (run 2026-12-31)
- HalluMix: **11/12 (91.67%)** — receipt `evals/truth/hallumix/verify_summary.txt` (generated before Target 3; its summary still shows 1871 terms)
- Bench: all 9 injection types type-matched; clean corpus 0 findings
- Baseline comparison (Target 10): off-the-shelf NLI baseline on the 60 dev claims 39/60 (65.00%, Wilson [52.4, 75.8]) vs symbolic engine 23/60 (38.33%, [27.1, 51.0]); held-out 512-claim split 291/512 (56.84%, [52.5, 61.1]). Report: `docs/memory/eval_target10_baseline_20270101.md`. Symbolic held-out score: not yet producible (no extraction backend).
- Historical note: FEVER **58/60 (96.67%)** was the label-aware extraction baseline. Targets 1 and 4 made extraction blind and re-verified FEVER at 23/60. Do not cite 58/60 as current.

**Latest evaluation (2026-12-14):** Full Data Series re-evaluation of Sophontic vs TruthEngine completed. Stats at that time: FEVER 58/60 (label-aware baseline, since superseded), HalluMix 11/12, engine tests 340/340. Upgrade program created with 4 terminable targets (Target 1 = end-to-end SHA-256 verification script; Target 2 = convention declarations auto-generation in pipeline). Targets 1-2 COMPLETE. Targets 3-4 PARKED pending Sonnet critique response.

**Active program (docs/memory/program_sonnet_critique_20261214.md):** 13 targets: Targets 1-13 COMPLETE (extraction blindness, RNG bug, synonym leakage, NEI vacuum, Wrong Target artifact, confidence tier calibration, verdict derivation + buffers, header bug, docs drift, baseline comparison, detector marginal contribution, complementary layer evaluation, relation+modifier schema restructure). Open ingestion issues tracked as OC-ORG-28 (manual patch invalidates reproducibility), OC-ORG-29 (LLM extraction vs deterministic parsing); OC-ORG-30 (multi-word relation names brittle) resolved by Target 13.

**Parked program (docs/memory/program_truth_engine_upgrade_20261214.md):** Sophontic-inspired upgrade program. Targets 1-2 COMPLETE. Targets 3-4 (negative control backends, constructive impostor separation) PENDING — will resume after Sonnet critique program completes.

**Outpoint corpus:** 47 cases (OC-ME-001–013, OC-ORG-01–37) in docs/memory/outpoint_exemplars.md. OC-ORG-21 through OC-ORG-27 from Sonnet critique findings; OC-ORG-31 through OC-ORG-33 from Target 6/7 work; OC-ORG-34 from Target 9 docs drift work; OC-ORG-35 from Target 10 baseline comparison (no held-out symbolic score yet); OC-ORG-36 from Target 11 acceptance rule (no detector cut; parked only); OC-ORG-37 from Target 12 LLM baseline dependency.

---

## Executive Summary

The TruthEngine project is in a **stable, self-auditing state**. The build is green, engine tests pass 340/340 (verified 2026-12-31), sem_synonymy tests pass 0 failures (202 terms), FEVER is 23/60 (38.33%) under blind extraction, HalluMix is 11/12 (91.67%), and the bench detects all 9 injection types with clean corpus 0 FP. The Sonnet critique response program: targets 1-13 are complete. The reorganization program (Program_Reorganization.md) is complete. 47 outpoint cases are captured in docs/memory/outpoint_exemplars.md.

**Upgrade program targets (docs/memory/program_truth_engine_upgrade_20261214.md):**
- Target 1 — End-to-end SHA-256 verification script: COMPLETE (`tools/truth_verify_chain.py`, verified on FEVER + HalluMix)
- Target 2 — Convention declarations auto-generation in pipeline: COMPLETE (`auto_generate_declarations()` in truth_ingest.py, applied to truth_fever.py + truth_hallumix.py; HalluMix pluspoint coverage 2/14 → 4/14, accuracy preserved 11/12)
- Target 3 — Negative control backends: PENDING
- Target 4 — Constructive impostor separation: PENDING (deferrable)

**Pipeline fix:** `tools/truth_ingest.py` auto-generates convention declarations from ingested data when `--declarations` is not provided. `Target` auto-generation was removed by Target 5, so Target declarations now require an explicit declarations file.

---

## What's Complete

| Item | Status | Evidence |
|------|--------|----------|
| Build — all 4 binaries | ✅ | `build.bat` produces all binaries without errors |
| Engine tests | ✅ | 340 passed, 0 failed (run 2026-12-31) |
| sem_synonymy tests | ✅ | 0 failures (202 terms after RNG fix and leakage removal) |
| Time metadata headers | ✅ | All `src/*.c`, `include/*.h`, `tools/*.py` have Date/Created/Revised |
| Convention declarations | ✅ | Bench corpus + FEVER + HalluMix emitted declarations; Target auto-generation removed (Target 5) |
| Contradictory stats resolved | ✅ | Current stats block above; engine 340/340, sem 202 terms, FEVER 23/60 (blind), HalluMix 11/12 |
| Stray artifacts | ✅ | `src/chat.txt`, `src/truth_engine.c_old`, `test_output.txt` removed; bench files stay untracked in `evals/truth/` |
| docs/OPERATIONS.md | ✅ | Single operator map; updated with concurrency rule + runtime warning |
| Outpoint corpus | ✅ | 46 cases (OC-ME-001–013, OC-ORG-01–36) in docs/memory/outpoint_exemplars.md |
| Detector marginal contribution (Target 11) | ✅ | 5 of 14 outpoints active on FEVER + HalluMix; 9 parked (not cut) with reason and path; report `docs/memory/eval_target11_detectors_20270101.md` |
| Complementary layer evaluation (Target 12) | ✅ | LLM baseline 29/60, NLI 39/60, symbolic 23/60; decision KEEP as complementary audit layer; report `docs/memory/eval_target12_complementary_20270101.md` |
| Baseline comparison (Target 10) | ✅ | NLI baseline dev60 39/60 vs symbolic 23/60; held-out 291/512; report `docs/memory/eval_target10_baseline_20270101.md` |
| Ideal Scene (12 pts) | ✅ | All points attained or have honest-decline paths |
| docs/Harness-Loop-Graph.md | ✅ | Harnesses, loops, graphs documented |
| docs/SampleInputs/ | ✅ | Time_article_text.txt + US_Constitution_text.txt present |
| docs/agents/ | ✅ | Data Series Evaluator Agent operational home |
| archive/ | ✅ | Receipt storage present |

---

## What's Open (Minor / Deferrable)

These items remain from the reorganization checklist but are **not blocking** and can be addressed in a future session:

| # | Item | Status | Why not blocking |
|---|------|--------|------------------|
| 1 | Verify no empty/duplicate dirs at root | Open | Root verified clean visually |
| 2 | hallumix/manifest.tsv placeholder | Addressed | Program Target 2 (resolve HalluMix benchmark gap) |
| 3 | hallumix/verify_results.csv + summary | Addressed | Program Target 2 (resolve HalluMix benchmark gap) |
| 4 | Update docs/TruthEngine_Manifest.md to reference evals/current | Open | Manifest already references evals/current as canonical |
| 5 | Verify Pipelines.md quick-reference | Open | CLAUDE.md already has pipeline quick-reference |
| 6 | Create skills/22_skill_system_map.md | Addressed | Program Target 5 (deferrable) |
| 7 | Reorganize Skill 9 into core + modules | Open | Skill 9 functions as continuous background process |
| 8 | Add ai_hero-style Ideal Scene skill | Open | Ideal Scene exists as standalone doc |
| 9 | Merge Skill 17 into Skill 5 | Open | Both skills exist independently; no conflict |
| 10 | Consider merging Skills 14+15, 18+19, 20+21 | Open | Label-only consideration, no content loss risk |
| 11 | Run truth_verify on FEVER + HalluMix | Addressed | Program Targets 1–2 (reconcile FEVER stat + resolve HalluMix gap) |
| 12 | Four Final Targets (DS 31) | Addressed | Program Target 4 (apply DS 31 to this evaluation) |

---

## Can We Start a New Program/Checklist?

**YES.** The Sonnet critique production targets 1-13 are complete (Target 13 relation + modifier schema restructure done 2027-01-01). The parked upgrade program (`program_truth_engine_upgrade_20261214.md`) still has Targets 3-4 pending if you choose to resume it.

**Next step:** run the DS 31 closeout and archive the Sonnet critique program per DS 31 when you choose, or resume the parked upgrade program.

**When the program is complete:** move it to `archive/programs/` per DS 31.

---

## Where Each Document Lives

| Document | Location | Purpose |
|----------|----------|---------|
| Current status (this file) | `docs/memory/CURRENT_STATUS.md` | Single source of truth for session starts |
| Outpoint corpus | `docs/memory/outpoint_exemplars.md` | 47 re-derivable outpoint cases (append-only) |
| Target 12 complementary evaluation | `docs/memory/eval_target12_complementary_20270101.md` | LLM baseline vs symbolic layer; precision/recall deltas; keep decision |
| Target 11 detector evaluation | `docs/memory/eval_target11_detectors_20270101.md` | Per-detector real-data findings, leave-one-out accuracy delta, parked reasons/paths |
| Target 10 baseline evaluation | `docs/memory/eval_target10_baseline_20270101.md` | NLI baseline vs symbolic engine; held-out split; CIs, calibration, abstention |
| Full data evaluation | `docs/memory/eval_full_data_evaluation_20261211.md` | Loop C self-evaluation report (SITUATION, DATA, STATS, WHY, IDEAL SCENE, HANDLING) |
| Sonnet critique response program | `docs/memory/program_sonnet_critique_20261214.md` | 13-target program (Targets 1-9 complete, 10-12 pending, 13 deferred) |
| Ideal Scene Advancement program | `docs/memory/program_ideal_scene_advancement_20261206.md` | 5-target program (4 production, 1 deferrable) per DS 31 |
| Ideal Scene | `docs/memory/Ideal_Scene.md` | 12-point north star for the project |
| Program record | `evals/current/TruthEngine_Program.md` | Authoritative targets, status, stats |
| Operator map | `docs/OPERATIONS.md` | Harnesses, loops, graphs, pipelines, quick reference |
| Session quick-start | `CLAUDE.md` | One-page build + session start + which pipeline when |
| Session-start skills | `skills/09_*.md`, `skills/14_*.md` | Self-audit + token saver |
| Reorganized program (archived) | `archive/programs/Program_Reorganization.md` | Completed reorganization checklist |
| Ideal Scene Advancement program (archived) | `archive/programs/program_ideal_scene_advancement_20261206.md` | Closed program — 5 targets (4 production complete, 1 deferrable) |

---

## Revision History

| Date | Change |
|------|--------|
| 2026-12-06 | Updated — Ideal Scene Advancement program opened (docs/memory/program_ideal_scene_advancement_20261206.md); full Data Series self-evaluation completed (docs/memory/eval_full_data_evaluation_20261206.md); 4 new outpoint cases captured (OC-ORG-14 through OC-ORG-17, corpus now 29); engine tests re-verified 340/340 (run 2026-12-06); items 2, 3, 6, 11, 12 moved from Open to Addressed |
| 2026-12-06 | Target 1 complete — FEVER stat reconciled to 58/60 across program record (evals/current/ + evals/truth/ copies), fever/AGENTS.md, Meta_Evaluation.md STATS, Pipelines.md Pipeline 4, root AGENTS.md; both REFUTES errors confirmed honest (43042: missing RelationEq; 212317: temporality gap); not fixable without label-tuning |
| 2026-12-06 | Target 2 complete — HalluMix benchmark artifacts populated from d:\\C++\\Dev\\HoloVecSumMem (12 KB .tl files, manifest.tsv, verify_results.csv, verify_summary.txt); verified 11/12 via bin_truth_verify.exe --binary; program record reconciled to 11/12 |
| 2026-12-06 | Target 3 complete — FEVER convention declarations emitted (SourceRank×2, RelReq×40, Target×39, ExpectedWindow×5, SlotClass×5); Wrong Target #9 fires with 49 findings; pluspoint coverage 3/14 → 4/14 |
| 2026-12-06 | Target 4 complete — Four Final Targets (DS 31) applied; evaluation closed with commendation; Ideal Scene point 10 attained; all outpoint cases OC-ORG-14 through OC-ORG-17 marked RESOLVED |
| 2026-12-06 | Program CLOSED — Ideal Scene Advancement archived to archive/programs/program_ideal_scene_advancement_20261206.md; all PRODUCTION targets complete; CURRENT_STATUS.md updated to reflect closure; root ready for new evaluation/program/checklist |
| 2026-12-11 | Full Data Evaluation Follow-Up completed (docs/memory/eval_full_data_evaluation_20261211.md); all 4 program targets complete with commendation; HalluMix convention declarations added to all 12 KB files (Wrong Target #9 fires with 37 findings; Correct Source pluspoint present; accuracy 11/12 preserved; pluspoint coverage 2/14 vs 1/14); SameAs evaluated (1 candidate, not added speculatively; documented as KU); ExpectedWindow evaluated (FEVER covered, HalluMix N/A); pipeline patched (truth_hallumix.py, truth_fever.py support --declarations for future extractions); engine tests 340/340; sem_synonymy 0 failures; FEVER 58/60; HalluMix 11/12; 30 outpoint cases captured |
| 2026-12-14 | Sonnet 5.5 architecture critique received and analyzed; 12-target response program created (docs/memory/program_sonnet_critique_20261214.md); upgrade program (docs/memory/program_truth_engine_upgrade_20261214.md) PARKED with Targets 1-2 complete, Targets 3-4 pending; 7 new outpoint cases captured (OC-ORG-21 through OC-ORG-27, corpus now 40 cases); pipeline root-cause fix: auto_generate_declarations() added to truth_ingest.py, applied to truth_fever.py and truth_hallumix.py |
| 2026-12-31 | Target 7 complete — confidence-weighted Pass 1 in truth_engine_derive_verdict_ex() (rule order is tiebreak only); entity-name buffers widened 24→64 across truth_engine.h, truth_engine.c, truth_verify.c; documented in TruthEngine_Design.md §4.9a; engine tests 340/340, sem_synonymy 0 failures, FEVER 23/60 unchanged (claim 126963 gains one genuine Assumed Differences finding); OC-ORG-33 captured; committed faa9a5f |
| 2027-01-01 | Target 9 complete — docs drift fixed: current-state docs cite 340/340 engine tests, 202-term sem_synonymy, FEVER 23/60 (38.33%, blind extraction; 58/60 marked as superseded label-aware baseline), HalluMix 11/12; synonymy layer described as max(bigram-Dice, learned SemSynonymy); root AGENTS.md build/layout and manifest build recipe fixed; OC-ORG-34 captured; changes uncommitted pending user review |
| 2027-01-01 | Target 10 complete — baseline comparison experiment: off-the-shelf NLI baseline (DeBERTa-v3-mnli-fever-anli) vs symbolic on dev60 (39/60 vs 23/60, gap +26.7 pp, 95% CI [8.8, 42.3]); held-out 512-claim split (seed 20270101, dev 60 excluded) baseline 291/512 (56.84%, CI [52.5, 61.1]); ECE 0.37; abstention reported; receipts `evals/truth/fever/baseline/`; report `docs/memory/eval_target10_baseline_20270101.md`; tool `tools/fever_baseline.py`; OC-ORG-35 captured; docs check `tools/doc_check.py` added |
| 2027-01-01 | Target 11 complete — detector marginal contribution via `--disable` leave-one-out mask on FEVER + HalluMix; 5 of 14 outpoints active, 9 parked (not cut) with reason and path; only #13 Added Inapplicable Data changes accuracy (HalluMix +8.33 pp); acceptance amended (parked, not cut); receipts `evals/truth/detector_marginal/`; report `docs/memory/eval_target11_detectors_20270101.md`; tool `tools/detector_marginal.py`; OC-ORG-36 captured |
| 2027-01-01 | Target 12 complete — symbolic layer as complementary layer: LLM raw-evidence baseline (Qwen2.5-0.5B-Instruct) 29/60 (48.33%, CI [36.18, 60.69]), NLI baseline 39/60 (65.00%), symbolic 23/60 (38.33%); complement rules +0.00 / +1.67 pp; audit/provenance value documented; decision KEEP symbolic layer as complementary audit layer, not accuracy driver; receipts `evals/truth/fever/complementary/`; report `docs/memory/eval_target12_complementary_20270101.md`; tool `tools/complementary_eval.py`; OC-ORG-37 captured; production targets 1-12 complete |
| 2027-01-01 | Target 13 undeferred (relation + modifier schema restructure now pending); Target 12 declared the standing repeatable complementary-layer benchmark to re-run when detectors improve |
| 2027-01-01 | Target 13 complete — relation + modifier schema restructure: extraction JSON optional `modifier`; emit splits legacy names at first preposition (BornIn→Born+in, BornAt→Born+at) and emits predicate key Base__modifier; manifest carries rel + modifier columns; truth_verify matches base AND modifier pair; E2 compares modifier structurally and runs synonymy on base relation only; FEVER re-emitted 23/60 with identical verdicts; HalluMix legacy 11/12; engine 340/340; report `docs/memory/eval_target13_schema_20270101.md`; OC-ORG-30 resolved; production targets 1-13 complete |
