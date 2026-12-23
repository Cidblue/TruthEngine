# Program Reorganization — TruthEngine File Structure & Skill Consolidation

**Date:** 2026-12-03
**Status:** In progress
**Purpose:** Single authoritative checklist for consolidating the TruthEngine project's file structure, skill coverage, processes/harnesses, and Ideal Scene. Kept updated until every target is complete.

**Standard:** Every outpoint found in the project's own work is captured per Skill 20 into `docs/memory/outpoint_exemplars.md` (append-only; sufficiency bar = re-derivable wrongness).

---

## Ideal Scene (target state)

See `docs/memory/Ideal_Scene.md` (12 points). The reorganization moves the project toward all 12 points.

---

## Outpoint cases captured in this reorganization

| ID | Outpoint | Status | Location |
|----|----------|--------|----------|
| OC-ORG-01 | #1 Omitted Data / #8 Assumed Differences Not Different | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-02 | #1 Omitted Data / #13 Added Inapplicable Data | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-03 | #11 Contrary Facts | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-04 | #11 Contrary Facts / #1 Omitted Data | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-05 | #1 Omitted Data | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-06 | #3 Dropped Time | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-07 | #9 Wrong Target / #7 Assumed Similarities Not Similar | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-08 | #1 Omitted Data | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-09 | #1 Omitted Data | Captured | docs/memory/outpoint_exemplars.md |
| OC-ORG-10 | #1 Omitted Data | Captured | docs/memory/outpoint_exemplars.md |

---

## Checklist (terminable targets per DS 31)

### Phase 1 — Structural cleanup (file system)

- [x] Remove empty root group dirs `01-getting-started`…`06-reference` (AI agent placeholders, no content)
- [x] Delete stray root artifacts: `build_err.txt`, `build_out.txt`, `test_full.txt`, `test_out.txt`, `test_output.txt`, `test_results.txt`, `truth_verify_debug.log`, `verify_out.txt`, `dir` (empty file), `fix_c.py` (stale migration script)
- [x] Rename `resources/data/Harness-Loop-Graph.md` → `Harness-Loop-Graph-Essay.md` (disambiguate from `docs/Harness-Loop-Graph.md`)
- [ ] Verify no remaining empty or duplicate directories at project root
- [ ] Verify `build.bat` still produces all four binaries after cleanup

### Phase 2 — Eval directory structure

- [x] Create `evals/current/` directory
- [x] Copy `evals/truth/TruthEngine_Program.md` → `evals/current/TruthEngine_Program.md` (canonical program record)
- [x] Create `evals/truth/hallumix/kb/` (mirrors `evals/truth/fever/kb/` structure)
- [ ] Add `evals/truth/hallumix/manifest.tsv` placeholder (consistent with fever/)
- [ ] Add `evals/truth/hallumix/verify_results.csv` + `verify_summary.txt` placeholders
- [ ] Update `docs/TruthEngine_Manifest.md` to reference `evals/current/TruthEngine_Program.md`

### Phase 3 — Documentation consolidation

- [x] Fix root `AGENTS.md` skill count: 21 → 27 (ai_hero_skills)
- [ ] Update `docs/memory/Ideal_Scene.md` from 10 → 12 points (add skill-system map + root cleanliness)
- [ ] Create `docs/OPERATIONS.md` — single operator map of all harnesses, loops, graphs, and pipelines
- [ ] Create `CLAUDE.md` at root — one-page operator quick-start (build command, session start skills, where Ideal Scene lives)
- [ ] Verify `docs/TruthEngine_Pipelines.md` quick-reference table is promoted as the single "which pipeline when" summary

### Phase 4 — Skill coverage

- [ ] Create `skills/22_skill_system_map.md` — maps Data Series skills 1–21 ↔ ai_hero_skills groups ↔ project functions (fixes OC-ORG-03, OC-ORG-09)
- [ ] Reorganize Skill 9 as core + modules 10–13 (labeling only in `skills/AGENTS.md`; no content change to skills 10–13)
- [ ] Add ai_hero-style Ideal Scene skill (`01-getting-started/01.3-ideal-scene.md` or fold into `01.2 ask-matt`)
- [ ] Merge Skill 17 "Pull the Thread" into Skill 5's technique (they are the same; keep one)
- [ ] Consider merging Skills 14+15 (Session Ops) and 18+19 (Verified Claims) and 20+21 (Outpoint Discovery & Capture) — label-only, no content loss

### Phase 5 — Verification & closeout

- [ ] Run `build.bat` → all four binaries build without errors
- [ ] Run `bin_truth_engine_test.exe` → all tests pass (authoritative count)
- [ ] Run `bin_truth_verify.exe` on FEVER + HalluMix → accuracy maintained
- [ ] Update authoritative engine-test count in `AGENTS.md` and `evals/current/TruthEngine_Program.md` if changed
- [ ] Four Final Targets (DS 31): verify dones, check situation, check Ideal Scene, reevaluate or commend

---

## Notes

- Layer 1/2/3 dependency rule must be preserved by every change (design doc §2).
- `resources/data/DataSeries(mostly cleaned).txt` is never altered.
- Outpoints/pluspoints #1–#14 are never merged — each pair is its own scale.
- Detectors are never tuned to benchmark labels; labels are evaluation data only.
- Nothing is "structurally impossible" — say "not yet producible" and identify the path.

---

## Revision History

| Date | Change |
|------|--------|
| 2026-12-03 | Created program document; Phase 1 complete (dirs removed, files deleted, essay renamed); Phase 2 in progress |
