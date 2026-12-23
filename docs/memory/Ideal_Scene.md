# Ideal Scene — TruthEngine Project

**Date:** 2026-11-30
**Created:** 2026-11-30 (derived from TruthEngine_Meta_Evaluation.md IDEAL SCENE section)
**Revised:** 2026-12-06
**Status:** Living document — updated as the project evolves per Data Series Skill 3

---

## Purpose

This document holds the Ideal Scene for the TruthEngine project itself — what the project should look like as a self-auditing structural truth auditor. It is referenced by every Data Series self-evaluation (Loop C in Harness-Loop-Graph.md) so that evaluations measure against a stable north star rather than re-deriving the Ideal Scene each time.

---

## Ideal Scene

The TruthEngine project should be a self-auditing structural truth auditor that:

1. **Applies all 14 outpoint detectors to its own documentation, processes, and code** — every skill, doc, and tool is audited for outpoints using the same standards applied to external data.

2. **Maintains docs/memory/outpoint_exemplars.md** — an append-only corpus of outpoint cases found in the project's own work, per Skill 20, with re-derivable wrongness for each case.

3. **Has docs/agents/data-series-evaluator-agent/** — the operational home for the Data Series Evaluator Agent, referenced in skills/AGENTS.md line 44.

4. **Has docs/SampleInputs/** — source input files referenced by the design doc (Time_article_text.txt, US_Constitution_text.txt) for grounding detector testing.

5. **Has archive/** — receipt storage directory referenced throughout the design doc and program record.

6. **Has consistent, non-contradictory statistics** — a single authoritative source for engine test counts, pluspoint coverage, detection rates, etc., verified against actual binary output.

7. **Tracks time metadata on all artifacts** — every skill, doc, and corpus carries creation/revision dates, enabling Dropped Time and Added Time detection on the project's own processes.

8. **Emits all convention declarations for its own corpora** — SourceRank, RelReq, SameAs, Target, ExpectedWindow, EntityClass, SlotClass — so all 14 detectors can fire on real project data, not just decline honestly.

9. **Has a Harness-Loop-Graph.md** — documenting the harnesses (build.bat, test harnesses), loops (session start cycle, evaluation cycle, build-test-verify loop), and graphs (knowledge graph, dependency graph, timeline graph) that constitute the project's operational structure.

10. **Applies the four final targets (DS 31) to every project evaluation** — verify dones, check situation, check Ideal Scene, reevaluate or commend.

11. **Maintains a single skill-system map** — `skills/AGENTS.md` (or `skills/22_skill_system_map.md`) maps Data Series skills 1–21 to ai_hero_skills groups and to project functions, with no contradictory skill counts between docs.

12. **Keeps the project root free of stray artifacts** — build logs, test outputs, debug scripts, and one-off migrations live in `archive/build-artifacts/` or are deleted; no duplicated directory taxonomies at root.

---

## Statistic for the Ideal Scene

Primary: "Outpoint cases captured in docs/memory/outpoint_exemplars.md per session" — a count that should increase as self-audit finds issues, then stabilize at 0 new cases per session as the project approaches its Ideal Scene.

Secondary: "Contradictory stat counts across project documents" — should be 0; every shared metric (engine test count, skill count, accuracy) has a single authoritative source verified against actual binary output.

---

## How This Document Is Used

- **Before each self-evaluation:** Review this Ideal Scene to establish what "should be there" before analyzing the current situation.
- **During evaluation:** Compare the current state against each of the 12 points above; any gap is an outpoint.
- **After evaluation:** If the project's understanding of what should be there has changed, update this document and record the revision date above.
- **Progress tracking:** The outpoint case count in docs/memory/outpoint_exemplars.md should trend toward 0 new cases per session as the project approaches the Ideal Scene.

---

## Revision History

| Date | Change | Reason |
|------|--------|--------|
| 2026-11-30 | Initial creation | Extracted from TruthEngine_Meta_Evaluation.md IDEAL SCENE section (lines 132-157) as a standalone living document |
| 2026-12-03 | Expanded to 12 points | Added point 11 (single skill-system map) and point 12 (root free of stray artifacts); added secondary statistic for contradictory stat counts |
| 2026-12-05 | Points 7 and 8 attained | Time metadata headers added to all 24 src/*.c, include/*.h, tools/*.py files; convention declarations (SourceRank, RelReq, Target, ExpectedWindow) present in all 10 .tl corpora; SameAs vacuously satisfied |
| 2026-12-06 | Points 6, 10 attained; point 8 advanced | Full data evaluation (Loop C) reconciled FEVER stat to 58/60 (matches binary receipt) and HalluMix stat to 11/12 (matches binary receipt) — point 6 now attained; Four Final Targets (DS 31) applied as Target 4 of the Ideal Scene Advancement program — point 10 now attained; FEVER convention declarations emitted (Wrong Target #9 fires; pluspoint coverage 3/14 → 4/14) — point 8 advanced (FEVER done; HalluMix pending) |
| 2026-12-11 | Point 8 advanced — HalluMix convention declarations added (SourceRank, RelReq, Target to all 12 KB files; Wrong Target #9 fires; Correct Source pluspoint present; pluspoint coverage 2/14 vs 1/14); pipeline patched (truth_hallumix.py, truth_fever.py support --declarations for future extractions); SameAs and ExpectedWindow evaluated honestly |

---

**End of Ideal_Scene.md**