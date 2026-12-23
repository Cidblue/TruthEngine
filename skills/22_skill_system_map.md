# Skill System Map — Data Series ↔ ai_hero_skills ↔ TruthEngine Project

**Date:** 2026-12-03
**Purpose:** Maps Data Series evaluation skills 1–21 to ai_hero_skills groups and to project functions. Resolves OC-ORG-03 (21 vs 27 skill count contradiction) and OC-ORG-09 (no mapping document between skill systems).

**Standard:** Every outpoint found in the project's own work is captured per Skill 20 into `docs/memory/outpoint_exemplars.md` (append-only; sufficiency bar = re-derivable wrongness).

## 1. Data Series Skills 1–21 (Evaluation Sequence)

| DS # | Skill Name | Role | Primary Artifact |
|------|-----------|------|-----------------|
| 1 | Outpoint Recognition | Find illogical data | `skills/01_outpoint_recognition.md`; detectors #1–#14 in `truth_engine.h` |
| 2 | Pluspoint Recognition | Find what's going right | `skills/02_pluspoint_recognition.md`; pluspoint layer (P5) scope marks |
| 3 | Ideal Scene Formulation | Define what should be there | `docs/memory/Ideal_Scene.md`; project Ideal Scene (12 points) |
| 4 | Data & Situation Analysis | Core evaluation cycle | `skills/04_data_and_situation_analysis.md`; `truth_verify.c` audit + verdict |
| 5 | Investigation | Narrow target, Who-Where, date coincidence | `skills/05_investigation_and_string_pulling.md`; cross-doc bridge rules |
| 6 | The Why | Real reason for handling; test: "does this open the door?" | `skills/06_the_why.md`; finding→verdict basis (`basis` column) |
| 7 | Evaluation Writing & Programming | Write handling + terminable targets + Four Final Targets | `skills/07_evaluation_writing_and_programming.md`; `truth_verify.c` runner |
| 8 | Review & Correction | Check and debug evaluations | `skills/08_evaluation_review_and_correction.md`; `truth_grade_check.py` |
| 9 | Self Audit (continuous) | Meta-cognitive layer; Known-Unknown Log; outpoint_exemplars.md | `skills/09_self_audit_and_known_unknowns.md`; continuous background |
| 10 | Source Credibility Assessment | 5 factors: Proximity, Competence, Motive, Consistency, Track Record | `skills/10_source_credibility_assessment.md`; E5 track records |
| 11 | Temporal Reasoning | Time metadata, date coincidence, timeline construction | `skills/11_temporal_reasoning.md`; `ProvTime`, `Before` chain, `SourceTime` |
| 12 | Confidence Calibration | Assign LOW/MEDIUM/HIGH tier per verdict | `skills/12_confidence_calibration.md`; Skill-12 tiers (LOW/MEDIUM/HIGH) |
| 13 | Pattern Detection Across Known Unknowns | Analyze KU log for patterns — clustering gaps by dimension, source, outpoint type | `skills/13_pattern_detection_across_known_unknowns.md`; `outpoint_exemplars.md` clustering |
| 14 | Token Saver (meta/ops) | Reduce AI token consumption; keep context lean | `skills/14_token-saver-SKILL.md`; Level 1/2/3 habits every turn |
| 15 | Session Closeout (meta/ops) | Archive superseded files; run alongside DOX pass | `skills/15_session_closeout_archiving.md`; `archive/` receipt storage |
| 16 | Scientific Method | 8-step cycle: observe, research, hypothesize, test, collect, analyze, conclude | `skills/16_scientific_method.md`; hypothesis→test→conclude on detector changes |
| 17 | Pull the Thread | Trace a single causal chain to its end state | `skills/17_pull_the_thread_on.md`; same as Skill 18's "pull strings" technique |
| 18 | Evidence-Anchored Verdicts | Anchor verdict to evidence + counter-evidence + mandatory KUs | `skills/18_evidence_anchored_verdicts.md`; `--grades` JSONL, `basis`/`detail` fields |
| 19 | Adversarial Re-derivation | At session start, re-derive 1-2 most load-bearing claims from artifacts | `skills/19_adversarial_rederivation.md`; Skill 19 session start requirement |
| 20 | Outpoint Case Capture | Capture outpoints as labeled cases in `docs/memory/outpoint_exemplars.md` | `skills/20_outpoint_case_capture.md`; OC-ME-XXXX cases; re-derivable wrongness |
| 21 | Chat Log Survey | Mine saved Cline/Claude-Dev chat stores for model attribution, continuity, outpoint candidates | `skills/21_chat_log_survey.md`; `tools/chat_survey.py`; session_id + msg_id |

## 2. ai_hero_skills (27 Skills, 6 Groups)

| Group # | Skill # | Skill Name | Role | Project Function |
|---------|---------|-----------|------|-----------------|
| 1 — Getting Started | 1.1 | /setup-matt-pocock-skills | Configure skill writes into `docs/agent/`; add issue-tracker, domain, triage-labels | Project structure; group dirs at root previously placed here (now removed) |
| | 1.2 | /ask-matt | Align on idea before committing; focused C decision | Project setup; analogous to Skill 3 (Ideal Scene) starting point |
| 2 — Main Flow (sequential: 2.1 → 2.6) | 2.1 | /grill-with-docs | Establish domain language before C implementation | Project entry point; establishes context before analysis |
| | 2.2 | /to-spec | Define what's wanted; translate requirements into specs | Project planning; analogous to Skill 4 (Data/Situation Analysis) |
| | 2.3 | /to-tickets | Break project into units; create trackers | Project management; analogous to Skill 5 (Investigation) narrowing |
| | 2.4 | /implement | Write the code; apply opaque pointers, static analysis | Project execution; analogous to Skill 7 (Program Handling) |
| | 2.5 | /code-review | Enforce C coding standards; verify correctness | Project quality; analogous to Skill 8 (Review & Correction) |
| | 2.6 | /retro | Ratchet up automated checks after each session | Project improvement; analogous to Loop B step 5 (grade check) |
| 3 — Shaping | 3.1 | /wayfinder | Chart the project as a map of decisions before implementation | Project planning; analogous to Skill 3 (Ideal Scene) |
| | 3.2 | /prototype | Build a minimal working version; test with fake data | Project execution; analogous to Bench harness (`bin_truth_bench.exe`) |
| | 3.3 | /research | Look up unfamiliar concepts; gather domain knowledge | Project execution; analogous to Skills 10–11 (Source Credibility, Temporal) |
| 4 — Engineering | 4.1 | /improve-codebase-architecture | Organize C code into deep modules; enforce separation of concerns | Project structure; analogous to Skill 9 (Self Audit) continuous improvement |
| | 4.2 | /diagnosing-bugs | Systematically find and diagnose bugs in C code | Project debugging; analogous to Skill 5 (Investigation) + Skill 6 (The Why) |
| | 4.3 | /triage | Prioritize which bugs to fix first; decide what to defer | Project prioritization; analogous to Situation Analysis (Skill 4) |
| | 4.4 | /wizard | Apply advanced patterns; code generation; meta-programming | Project enhancement; analogous to new detector addition |
| | 4.5 | /implement-spec | Translate spec into working C code; follow coding standards | Project implementation; analogous to Skill 7 (Program Handling) |
| 5 — Productivity | 5.1 | /grill-me | Quick alignment on specific C decision; existing project | Project decisions; analogous to Skill 19 (Re-derivation) quick alignment |
| | 5.2 | /handoff | Document what's been done; pass to another developer | Project handout; analogous to Loop D (Outpoint Case Capture) closeout |
| | 5.3 | /to-questionnaire | Translate task into questionnaire format | Project planning; analogous to Skill 4 (Data Analysis) structure |
| | 5.4 | /teach | When encountering unfamiliar C concepts or patterns | Project onboarding; analogous to Skill 9 (Self Audit) for newcomers |
| | 5.5 | /wait-what | Pause and reconsider when stuck; don't assume the Why | Project discipline; analogous to Skill 6 (The Why) test |
| | 5.6 | /writing-for-agents | Write content that AI agents can process | Project documentation; analogous to all Skill writing docs |
| 6 — Reference | 6.1 | /pr | Pull request workflow; code review checklists | Project governance; analogous to Skill 8 (Review) enforcement |
| | 6.2 | /codebase-design | Document codebase design; ADRs (Architecture Decision Records) | Project architecture; analogous to Design docs + Ideal Scene |
| | 6.3 | /domain-modeling | Create C-specific glossaries and ADRs | Project modeling; analogous to Skill 2 (Pluspoint) + Skill 10 (Source) |
| | 6.4 | /grilling | Structured questioning technique | Project investigation; analogous to Skill 5's "pull strings" / "grill" |
| | 6.5 | /tdd | Test-driven development; write tests before code | Project quality; analogous to Skill 12 (Confidence Calibration) + unit tests |

**Note:** The Data Series skills 1–8 form a fixed evaluation sequence. Skills 9–21 are operational/meta skills (NOT part of the Data Series evaluation sequence per `skills/AGENTS.md` line 44). The ai_hero_skills serve a delivery/building purpose, not evaluation. There is no 1:1 mapping, but ~60% of DS skills 10–21 have functional analogues in ai_hero_skills. The gap (DS Skill 3 equivalent, DS Skills 1–3, ai_hero 01.1/03.3/04.4/04.5/05.4/05.5/05.6/06.1/06.2/06.4/06.5) is documented in this map.


# Skill System Map — Data Series ↔ ai_hero_skills ↔ TruthEngine Project

**Date:** 2026-12-03
**Purpose:** Maps Data Series evaluation skills 1–21 to ai_hero_skills groups and to project functions. Resolves OC-ORG-03 (21 vs 27 skill count contradiction) and OC-ORG-09 (no mapping document between skill systems).

**Standard:** Every outpoint found in the project's own work is captured per Skill 20 into `docs/memory/outpoint_exemplars.md` (append-only; sufficiency bar = re-derivable wrongness).
