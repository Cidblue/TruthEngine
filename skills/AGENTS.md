# skills/ — Data Series Evaluation Skills

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


## Purpose

Contains the complete Data Series evaluation methodology encoded as composable skills for consistent expert evaluation. These skills enable an Expert Scientology Data Evaluator to perform well-investigated, thorough evaluations that produce booming areas.

## Ownership

- `01_outpoint_recognition.md` — Skill: Recognize the 14 types of illogical data (outpoints)
- `02_pluspoint_recognition.md` — Skill: Recognize logical data and what is going right (14 pluspoints)
- `03_ideal_scene_formulation.md` — Skill: Define what should be there (the Ideal Scene)
- `04_data_and_situation_analysis.md` — Skill: Core evaluation cycle — collect data, find outpoints, identify the situation
- `05_investigation_and_string_pulling.md` — Skill: Investigatory procedure, narrowing the target, Who-Where finding, date coincidence
- `06_the_why.md` — Skill: Find the real reason that opens the door to handling
- `07_evaluation_writing_and_programming.md` — Skill: Write formal evaluations, programs, targets, and handling
- `08_evaluation_review_and_correction.md` — Skill: Check evaluations, debug, apply final targets, review
- `09_self_audit_and_known_unknowns.md` — Skill: Continuous self-audit of own data quality, Metadata Inventory, and Known-Unknown Logging. Operating meta-cognitive layer applied during any work.
- `10_source_credibility_assessment.md` — Skill: Systematic evaluation of source credibility across 5 factors (Proximity, Competence, Motive, Consistency, Track Record). Expands the SOURCE dimension of Skill 9.
- `11_temporal_reasoning.md` — Skill: Handling time-related metadata — dropped time, added time, altered sequence, timeline construction, date coincidence. Expands the TIME and SEQUENCE dimensions of Skill 9.
- `12_confidence_calibration.md` — Skill: Assigning and adjusting confidence levels to conclusions based on metadata quality. Operationalizes the CONFIDENCE field of the Known-Unknown Log.
- `13_pattern_detection_across_known_unknowns.md` — Skill: Analyzing the Known-Unknown Log for patterns — clustering gaps by dimension, source, outpoint type, and impact to find the situation in the agent's own unknown territory.
- `14_token-saver-SKILL.md` — Skill: Reduce AI token consumption and avoid usage limits. Operational/meta skill (not part of the Data Series evaluation sequence) — keep context lean, batch questions, carry accepted answers, prefer excerpts over full files, suggest clean threads. Applies on every turn and when the user asks to save tokens.
- `15_session_closeout_archiving.md` — Skill: Automatically archive generated files that are no longer needed at session closeout, into the appropriate `archive/` subfolder of their parent directory. Runs alongside the DOX pass. Conservative by default — never archives files still in use or planned for future use. Operational/meta skill (not part of the Data Series evaluation sequence).
- `16_scientific_method.md` — Skill: The complete Scientific Method (8 steps: observe, research, hypothesize, test, collect, analyze, conclude, communicate) as a cycle. Used whenever testing/verifying any hypothesis — including test failures, unexpected behavior, and new territory. NOT part of the Data Series evaluation sequence; it operationalizes the TEST step that the eval skills reason about.
- `17_pull_the_thread_on.md` — Skill: Trace a single causal chain to its end state (connected, disconnected, or looped) before picking up the next thread. Discipline: one thread at a time, never abandoned early. Used during investigations and debugging to force linear depth past the symptom. NOT part of the Data Series evaluation sequence; it is the execution technique behind Skill 5's "pull strings".
- `18_evidence_anchored_verdicts.md` — Skill: Anchor every narrative verdict ("works/done/complete/correct/impossible") to evidence at the time it is written — receipt (quoted artifact that demonstrates the claim) + strongest counter-evidence + mandatory KUs. Includes per-verdict-type checklists ("detector works" ⇒ quote injector + unit test + recall>0 on own type; "impossible" ⇒ name the component outside our control, else restate as not-yet-producible + path). NOT part of the Data Series evaluation sequence; born from the E3.5 v2 review (OC-001/002/003 in `docs/memory/outpoint_exemplars.md`).
- `19_adversarial_rederivation.md` — Skill: At session start, re-derive the 1-2 most load-bearing claims of the previous session from their artifacts (not from the handoff summary) in fresh context — re-run/re-quote receipts, search for contrary evidence, log KUs and adjust the plan on failure. Separates author and auditor in time (the author fills document gaps from memory of intentions; fresh context cannot). NOT part of the Data Series evaluation sequence.
- `20_outpoint_case_capture.md` — Skill: Capture outpoints found in the project's own work (self-audit or user-forced) as context-rich labeled cases in `docs/memory/outpoint_exemplars.md` — future training data for the TruthEngine's outpoint detectors (including structurally computable ones, per user directive). Format, sufficiency bar (re-derivable wrongness), pluspoint-corpus deferral note. NOT part of the Data Series evaluation sequence.
- `21_chat_log_survey.md` — Skill: Mine the saved Cline/Claude-Dev chat stores (modern `~/.cline/data/sessions/`, legacy claude-dev `tasks/`) for model attribution, session continuity, and outpoint/pluspoint candidates — via the read-only `tools/chat_survey.py` CLI (survey → attribute → read → scan candidates → curate → capture per Skill 20). Carries the store paths, format quirks, false-positive modes, and receipt-citation rules (session_id + msg_id). NOT part of the Data Series evaluation sequence; born from the Sep 10, 2026 multi-model confusion (solar pro 4 / longcat / glm derailments, OC-016→021).
- `22_skill_system_map.md` — Skill: Maps Data Series skills 1–21 to ai_hero_skills groups and to TruthEngine project functions. Resolves OC-ORG-03 (21 vs 27 skill count contradiction) and OC-ORG-09 (no mapping document between skill systems). Reference/cross-reference document; NOT part of the Data Series evaluation sequence.
- `23_checklist_program.md` — Skill: Turn any approved plan of action into a structured program checklist, keep it updated as work proceeds, and work through that sequence of actions without getting distracted by tangents. Runs alongside any other Program; can create new mini-Programs as needed; may use concept-cycle-mapper for step decomposition. NOT part of the Data Series evaluation sequence.

- `ai_hero_skills/` — AI Hero Skills adapted from https://www.aihero.dev/skills for the C stack. Organized into six groups in numbered subfolders (01-getting-started, 02-main-flow, 03-shaping, 04-engineering, 05-productivity, 06-reference). All 27 skill slots are filled (no placeholders remain). See `skills/ai_hero_skills/AGENTS.md` for the full list and the main-session sequence (02.1 → 2.6).

## Local Contracts

- Skills are listed in the order they are used in the evaluation cycle, but any skill may be revisited as needed.
- Skills 1–8 form the standard evaluation sequence. Skill 9 operates as a continuous background process alongside any of the other skills. Skills 10–13 are specialized expansions of specific dimensions from Skill 9 (source credibility, temporal reasoning, confidence calibration, pattern detection across known-unknowns), used as needed when those dimensions are critical. Skill 9 is the core module; Skills 10–13 are its labeled expansion modules.
- Skill 14 (token-saver) is an operational/meta skill, NOT part of the Data Series evaluation sequence. It applies on every turn (Level 1 habits) and when the user asks to save tokens (Level 2/3).
- Skill 15 (session-closeout archiving) is an operational/meta skill, NOT part of the Data Series evaluation sequence. It runs at session closeout alongside the DOX pass.
- Skill 17 ("Pull the Thread") is merged into Skill 5's "pull strings" investigation technique — they are the same skill. Skill 5's investigation phase covers thread-tracing discipline.
- Skills 20–23 are operational/meta skills, NOT part of the Data Series evaluation sequence: 20 (outpoint case capture) + 21 (chat-log survey) are paired; 22 (skill-system map) maps skill systems to project functions; 23 (program checklist) tracks execution of approved plans.
- Each skill references the Data Series policy letters (DS 1–51) from which it is derived.
- Skills are composable: a full evaluation uses all skills in sequence; a quick debug may use only a subset.
- The evaluation cycle is: Observe → Know Ideal Scene → Spot Outpoints/Pluspoints → Data Analysis → Situation Analysis → Find the Why → Program Handling → Execute → Review. Skill 9 runs throughout.
- No skill document may contradict the Data Series source material.
- Skills are used by the Data Series Evaluator Agent at `docs/agents/data-series-evaluator-agent/`.

## Work Guidance

- An evaluator should master each skill in sequence before attempting a full evaluation.
- Speed comes from fluency in outpoint recognition (Skill 1) — this is the bottleneck.
- When stuck, check: (a) misunderstood words, (b) outpoints in own thinking, (c) lack of familiarity with the scene, (d) O/Ws on the area.
- The test of a correct evaluation is: Did stats recover? Did the existing scene move toward the Ideal Scene?

## Verification

- Each skill document contains its own verification criteria.
- A full evaluation using all 8 skills should produce: Situation, Data, Stats, Why, Ideal Scene, and Handling with terminable targets.
- The evaluation is complete only when the 4 Final Targets (verify dones, check situation, check Ideal Scene, reevaluate or commend) are executed.

## Child DOX Index

No child AGENTS.md files yet. This directory is flat.
