# Outpoint Exemplars — TruthEngine Project Self-Audit

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2027-01-01


_Corpus: docs/memory/outpoint_exemplars.md — append-only. Sufficiency bar: re-derivable wrongness. Source: Data Series evaluation of the TruthEngine project itself (meta-evaluation, 2026-11-30)._

---

## OC-ME-001 — Missing docs/memory/ directory

**Scene:** TruthEngine project root
**Claim made (quoted):** skills/AGENTS.md line 18: "Capture per Skill 20 into `docs/memory/outpoint_exemplars.md`"; AGENTS.md line 57: "Sweep the session's work for outpoints not yet captured as labeled cases and append them to `docs/memory/outpoint_exemplars.md`"
**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/docs/memory/` did not exist prior to this session (verified via `dir docs/memory` → "NO MEMORY DIR"). `outpoint_exemplars.md` did not exist (verified via `dir outpoint_exemplars*` → "NO OUTPOINT FILE").
**Outpoint:** #1 Omitted Data — the corpus directory that the standing rules mandate for outpoint case capture is absent.
**Correction:** Created `docs/memory/` directory and this `outpoint_exemplars.md` file.
**Catch:** Session start Skill 20 sweep checks `docs/memory/outpoint_exemplars.md` exists; if absent, create before capturing.
**Detector label:** Omitted Data — structural absence of a mandated directory/corpus; detectable as "referenced path does not exist on disk."
**KU if partial:** None — directory and file both verified absent before creation.

## OC-ME-002 — Missing docs/agents/data-series-evaluator-agent/ directory

**Scene:** TruthEngine project root
**Claim made (quoted):** skills/AGENTS.md line 44: "Skills are used by the Data Series Evaluator Agent at `docs/agents/data-series-evaluator-agent/`."
**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/docs/agents/` did not exist (verified via `dir docs\agents` → "NO AGENTS DIR").
**Outpoint:** #1 Omitted Data — a directory referenced by the project's own skills index as the operational home of the Data Series Evaluator Agent does not exist.
**Correction:** Not yet created (deferred — Target 2 in the program below).
**Catch:** Any skill document referencing a path must have that path verified on disk at session start.
**Detector label:** Omitted Data — referenced path absent; detectable by scanning skill docs for path references and checking existence.
**KU if partial:** The agent subdirectory structure (what files should live there) is not specified anywhere; KU logged.


## OC-ME-003 — Missing docs/SampleInputs/ directory

**Scene:** TruthEngine project root
**Claim made (quoted):** docs/TruthEngine_Design.md line 207: `docs/SampleInputs/Time_article_text.txt` line 5; line 278: `docs/SampleInputs/US_Constitution_text.txt`.
**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/docs/SampleInputs/` did not exist (verified via `dir docs\SampleInputs` → "NO SAMPLEINPUTS").
**Outpoint:** #1 Omitted Data — the design doc references source input files that don't exist on disk. The corpus text layer (design §4.8) depends on these files for grounding (#13) detection.
**Correction:** Not yet created (deferred — Target 4 in the program below).
**Catch:** Design doc §4.8 conventions (DocText/MentionText emission) depend on source text files; missing files mean grounding detectors decline honestly rather than fire.
**Detector label:** Omitted Data — referenced file path absent.
**KU if partial:** Whether SampleInputs should contain the TIME article text and Constitution text, or whether those paths are historical artifacts from the original HoloVecSumMem location.

## OC-ME-004 — Missing archive/ directory

**Scene:** TruthEngine project root
**Claim made (quoted):** docs/TruthEngine_Design.md lines 240-251 reference `archive/scratch_20261004/_SR_*`, `archive/scratch_20260920/_neg_cases_receipt.txt`, `archive/scratch_20260923/_c3_neg_cases_receipt.txt`, `archive/scratch_20260930/_time_r3_*`, `archive/scratch_20261004/_ai_*`, `archive/scratch_20261004/_pp_*`, `archive/scratch_20261004/_cx_*`; TruthEngine_Program.md log references receipts under `archive/scratch_20261004/`.
**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/archive/` did not exist (verified via `dir archive` → "NO ARCHIVE DIR").
**Outpoint:** #1 Omitted Data — the archive directory that stores receipts, negative-case receipts, and byte-identity verification records is absent.
**Correction:** Not yet created (deferred — Target 5 in the program below).
**Catch:** Any "receipt" or "archive" reference in docs must have a corresponding directory; session closeout (Skill 15) archives into `archive/` subfolders.
**Detector label:** Omitted Data — referenced directory absent; detectable by scanning docs for `archive/` references and checking existence.
**KU if partial:** Whether archive should be under docs/ or project root (design doc references `archive/scratch_*` from project root context).


## OC-ME-005 — Contradictory engine test counts

**Scene:** Project documentation
**Claim made (quoted):** AGENTS.md line 43: "`bin_truth_engine_test.exe` — engine acceptance tests (target: 332/332)". TruthEngine_Program.md line 4: "`src/truth_engine_test.c`: 326/326 PASS (Oct 13, 2026 run; was 16/16 at Phase-0 close)". TruthEngine_Program.md line 30: "**293/293 checks (Oct 11, 2026 run** — incl. 10 named-tier #10 Wrong Source checks)** — the count is the RUN's, not a frozen total". TruthEngine_Program.md line 5 also mentions "`src/tl_lang_test.c`: 280/280 PASS".
**Evidence available but unweighed:** Three different counts for engine tests: 332/332 (AGENTS.md), 326/326 (Program.md line 4), 293/293 (Program.md line 30).
**Outpoint:** #11 Contrary Facts — two or more statements made on one subject (engine test pass count) that are contrary to each other. One must be false; cannot determine which from documentation alone. Also #1 Omitted Data — no single authoritative "current stats" location exists.
**Correction:** Not yet resolved (Target 3 in the program below — verify actual count by running the binary).
**Catch:** Any stat cited in two places must be re-verified against the actual binary output before being treated as current.
**Detector label:** Contrary Facts — conflicting statements about the same metric; detectable by cross-referencing stat claims across documents.
**KU if partial:** The tl_lang_test.c (280/280) is referenced in Program.md but the file `src/tl_lang_test.c` does NOT exist (only `truth_engine_test.c`, `sem_synonymy_test.c` exist). This may be an Omitted Data issue (missing test file) or a historical artifact.
**ADDENDUM (2026-11-30):** Running `bin_truth_engine_test.exe` produced **340 passed, 0 failed** — a fourth contradictory count. The actual binary output supersedes all documentation claims. AGENTS.md (332/332), Program.md line 4 (326/326), Program.md line 30 (293/293), and the binary (340) are all contrary to each other. No single authoritative stats location exists.


## OC-ME-006 — Missing tl_lang_api.md documentation

**Scene:** Project documentation
**Claim made (quoted):** TruthEngine_Program.md Target B1 line 155: "`docs/tl_lang_api.md` updated."
**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/docs/tl_lang_api.md` does not exist (not in docs directory listing).
**Outpoint:** #1 Omitted Data — a documentation file claimed as updated does not exist.
**Correction:** Not yet created (deferred).
**Catch:** Any doc claiming a file was updated must verify the file exists.
**Detector label:** Omitted Data — referenced file absent.
**KU if partial:** Whether tl_lang_api.md was ever created and later deleted, or was planned but never written.


## OC-ME-007 — Missing SourceRank/RelReq declarations in project corpora

**Scene:** TruthEngine KB conventions
**Claim made (quoted):** docs/TruthEngine_Design.md §4.3: "`SourceRank(S, Ln)` × `RelReq(rel, Lm)` — DECLARED standing is the evidence." Manifest §3.8 lists SourceRank/RelReq as declaration conventions.
**Evidence available but unweighed:** No `.tl` corpus in `evals/truth/` contains `SourceRank` or `RelReq` declarations (verified by scanning corpus files — none contain these predicates). The conventions_demo corpus is the only one with declarations, and it's a demo, not a production corpus.
**Outpoint:** #10 Wrong Source — the project's own detectors decline on Wrong Source for real corpora because the standing conventions are not emitted. The detector is "not yet producible" on real data not because it's impossible, but because the extraction pipeline doesn't emit the structures it needs.
**Correction:** Not yet applied (Target 6 in the program below — emit SourceRank/RelReq for project corpora).
**Catch:** A detector that declines on all real data is an Omitted Data situation for the conventions it needs.
**Detector label:** Wrong Source — absence of standing conventions makes the detector decline; the outpoint is in the emission layer, not the detection layer.
**KU if partial:** Which sources should get which ranks; this requires source credibility assessment (Skill 10) on each corpus's sources.

## OC-ME-008 — Missing SameAs declarations anywhere in the project

**Scene:** TruthEngine KB conventions
**Claim made (quoted):** docs/TruthEngine_Design.md §4.4 row #6: "Assumed 'Identities' Not Identical — `SameAs(a,b)` declarations — flags when both ids used as distinct arg0. Honest decline: no `SameAs` convention."
**Evidence available but unweighed:** No `.tl` corpus or declaration set in the project contains `SameAs` facts (verified by scanning).
**Outpoint:** #6 Assumed "Identities" Not Identical — the project has no mechanism to declare that two entity ids refer to the same entity. Without this convention, detector #6 always declines honestly. The outpoint is in the emission gap: extraction never emits SameAs when source text equates two mentions.
**Correction:** Not yet applied (Target 7 in the program below).
**Catch:** When two surfaces resolve to the same referent, extraction must emit SameAs; absence means #6 can never fire.
**Detector label:** Assumed Identities Not Identical — detectable when two distinct entity ids have identical or near-identical MentionText surfaces but no SameAs declaration exists.
**KU if partial:** Whether the clean bench corpus should contain a SameAs pair (OC-034 notes this would fire on the clean corpus, which would be a false positive — so the bench correctly has none; real corpora need them).

## OC-ME-009 — Missing Target declarations in project corpora

**Scene:** TruthEngine KB conventions
**Claim made (quoted):** docs/TruthEngine_Design.md §4.4 row #9: "`Target(rel,entity)` — the declared objective per relation... Honest decline: no well-formed `Target` declaration."
**Evidence available but unweighed:** No `.tl` corpus contains `Target` declarations (verified by scanning).
**Outpoint:** #9 Wrong Target — the project has no declared objectives for its relations, so detector #9 always declines. The outpoint is in the emission layer: extraction doesn't emit Target for goal-directed relations.
**Correction:** Not yet applied (Target 8 in the program below).
**Catch:** Any relation that represents a goal-directed action should have a Target declaration naming the correct objective entity.
**Detector label:** Wrong Target — detectable when a judged record's subject entity is not one of the declared Target objectives for that relation.
**KU if partial:** Which relations are goal-directed vs. descriptive; requires domain analysis per corpus.

## OC-ME-010 — Missing ExpectedWindow declarations in project corpora

**Scene:** TruthEngine KB conventions
**Claim made (quoted):** docs/TruthEngine_Design.md §4.4 row #12: "Added Time — `ProvEnd − ProvTime` vs declared `ExpectedWindow(rel, Wmin, Wmax)`... corpus median band fallback (declines <3 dated spans)."
**Evidence available but unweighed:** No `.tl` corpus contains `ExpectedWindow` declarations (verified by scanning). Detector #12 fires only on its own bench scene (3/3 precision) but not on real corpora.
**Outpoint:** #12 Added Time — the project has no declared feasible-duration windows for its events, so detector #12 cannot fire on real data. The outpoint is in the emission gap.
**Correction:** Not yet applied (Target 9 in the program below).
**Catch:** Any time-bearing relation should have an ExpectedWindow declaration; absence means #12 declines honestly.
**Detector label:** Added Time — detectable when ProvEnd − ProvTime exceeds the declared ExpectedWindow for that relation class.
**KU if partial:** What feasible ranges to declare for each event class; requires domain knowledge per corpus.


## OC-ME-011 — Missing time metadata on project artifacts

**Scene:** Project files (skills, docs, corpora)
**Claim made (quoted):** Skill 9 Metadata Inventory TIME dimension: "When was this datum produced or observed? Is the time context noted?"
**Evidence available but unweighed:** No skill file, doc file, or corpus file contains creation/modification timestamps in their headers. No `Date:` or `Created:` field exists on any document.
**Outpoint:** #3 Dropped Time — time that should be noted and isn't. The project's own artifacts have no time context, making it impossible to detect Dropped Time or Added Time in the project's own processes.
**Correction:** Not yet applied (Target 10 in the program below — add time headers to skills and docs).
**Catch:** Every skill and doc should carry a creation/revision date; session start Skill 9 sweep should flag undated documents.
**Detector label:** Dropped Time — detectable when a document or skill lacks any time metadata field.
**KU if partial:** What time format to use; whether to track both creation and last-revision dates.

## OC-ME-012 — Missing tl_lang_test.c file

**Scene:** Project source
**Claim made (quoted):** TruthEngine_Program.md line 5: "`src/tl_lang_test.c`: 280/280 PASS"; Target B1 line 155: "Test group in `src/tl_lang_test.c` (Tests 42-46, 24 checks)".
**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/src/tl_lang_test.c` does NOT exist (verified via `dir src\*.c` — only `sem_synonymy.c`, `sem_synonymy_test.c`, `truth_bench.c`, `truth_engine.c`, `truth_engine_test.c`, `truth_verify.c` exist).
**Outpoint:** #1 Omitted Data — a test file claimed as passing 280/280 does not exist on disk. Either the file was never created, or it was deleted without updating the documentation.
**Correction:** Not yet resolved (Target 11 in the program below — verify whether tl_lang_test.c should exist).
**Catch:** Any test file cited in docs must exist; session start should verify cited files exist.
**Detector label:** Omitted Data — referenced file absent; also potentially #11 Contrary Facts if the count is claimed but the file doesn't exist.
**KU if partial:** Whether tl_lang_test.c was part of the original HoloVecSumMem location and was intentionally excluded from the minimized copy.

## OC-ME-013 — Harness-Loop-Graph.md referenced but does not exist

**Scene:** Project documentation
**Claim made (quoted):** User request references "the Harness-Loop-Graph.md" as one of the documents to take into account.
**Evidence available but unweighed:** No `Harness-Loop-Graph.md` exists anywhere in the project (verified by scanning docs directory: Architecture_Report.md, TruthEngine_Design.md, TruthEngine_Manifest.md, TruthEngine_Outpoint_Pluspoint_Nuance.md, TruthEngine_Pipelines.md, Truth_Algorithm_Feasibility.md).
**Outpoint:** #1 Omitted Data — a document central to the user's framing of the meta-evaluation (harnesses, loops, graphs) does not exist. The scene's own understanding of its harness/loop/graph structure is not documented.
**Correction:** Not yet created (deferred — this is part of the Ideal Scene formulation below; the program may include creating this document).
**Catch:** Any document referenced as canonical in a session must be verified to exist; if absent, create it or note the KU.
**Detector label:** Omitted Data — referenced document absent.
**KU if partial:** What content Harness-Loop-Graph.md should contain (harness diagrams, loop descriptions, graph structures); this is part of the Ideal Scene below.

---

**End of corpus — 13 outpoint cases captured. All cases are re-derivable: each cites a specific quoted claim, specific evidence of absence, and a specific correction path.**

---

## OC-ORG-01 — Duplicated group directories at project root

**Scene:** TruthEngine project root
**Claim made (quoted):** skills/ai_hero_skills/AGENTS.md: skills are "organized into six categories" with group subfolders `01-getting-started`…`06-reference`.
**Evidence available but unweighed:** Root-level directories `01-getting-started`, `02-main-flow`, `03-shaping`, `04-engineering`, `05-productivity`, `06-reference` exist at project root mirroring `skills/ai_hero_skills/0X-…/`. A read of `01-getting-started/01.1-setup-matt-pocock-skills.md` at root failed (ENOENT). The root dirs are empty placeholders with no content.
**Outpoint:** #1 Omitted Data (declared structure absent) and #8 Assumed "Differences" Not Different (two group taxonomies that should be one are treated as separate). The root-level group dirs duplicate `skills/ai_hero_skills/` with no content, creating confusion about which is canonical.
**Correction:** Removed root-level `01-getting-started`…`06-reference/` directories (all empty). Canonical group taxonomy lives only in `skills/ai_hero_skills/0X-…/`.
**Catch:** Any group directory referenced in docs must be verified on disk and contain actual content.
**Detector label:** Omitted Data — referenced directory absent or empty; detectable by scanning docs for directory references and checking existence/content.
**KU if partial:** Whether any useful content ever lived in the root group dirs (verified empty).

---

## OC-ORG-02 — Stray artifact files at project root

**Scene:** TruthEngine project root
**Claim made (quoted):** None — these are operational artifacts, not referenced by any doc.
**Evidence available but unweighed:** Root contained `build_err.txt`, `build_out.txt`, `test_full.txt`, `test_out.txt`, `test_output.txt`, `test_results.txt`, `truth_verify_debug.log`, `verify_out.txt`, an empty file literally named `dir`, and `fix_c.py` (a one-off migration script that mutates `truth_engine.c`, no longer needed).
**Outpoint:** #1 Omitted Data (no designated home for build/test artifacts; they leak into root) and #13 Added Inapplicable Data (files that do not belong in the project root).
**Correction:** Deleted all stray root artifacts. Build/test artifacts now belong in `archive/build-artifacts/` (created on demand per Skill 15 closeout). `fix_c.py` is a completed migration and is not needed.
**Catch:** Session closeout (Skill 15) sweeps superseded generated files into `archive/` subfolders; root must stay free of build/test/debug output.
**Detector label:** Added Inapplicable Data — files present in root that serve no role in the project's file structure; detectable by listing root and comparing against the documented layout.
**KU if partial:** None — all deleted files verified as non-referenced artifacts.

---

## OC-ORG-03 — Skill count contradiction (21 vs 27)

**Scene:** Project documentation
**Claim made (quoted):** Root AGENTS.md line 76: "the `ai_hero_skills/` C adaptations (21 skills from https://www.aihero.dev/skills)."
**Evidence available but unweighed:** `skills/AGENTS.md` line 77 and `skills/ai_hero_skills/AGENTS.md` line 77 both state "Totals: 27 present skills / 0 placeholder slots / 27 total slots." Root AGENTS.md says 21; the skill docs say 27.
**Outpoint:** #11 Contrary Facts — two statements about the same metric (ai_hero_skills count) that are contrary to each other. One must be false; cannot determine which from documentation alone. Also #1 Omitted Data — no single authoritative skills count location.
**Correction:** Updated root AGENTS.md to say 27 skills (organized into six groups), matching `skills/AGENTS.md` and `skills/ai_hero_skills/AGENTS.md`. The "21" was the pre-ai_hero_skills count (Data Series skills 01–21 only).
**Catch:** Any stat cited in two places must agree; session start Skill 19 sweep should re-verify shared metrics.
**Detector label:** Contrary Facts — conflicting statements about the same metric; detectable by cross-referencing stat claims across documents.
**KU if partial:** None — the authoritative count is 27 per two independent skill documents.

---

## OC-ORG-04 — No single authoritative statistics source

**Scene:** Project documentation
**Claim made (quoted):** AGENTS.md line 47: "engine acceptance tests (target: 340/340; authoritative run 2026-11-30 per docs/memory/TruthEngine_Meta_Evaluation.md STATS)." TruthEngine_Program.md (in evals/truth/) line 4: "326/326 PASS (Oct 13, 2026)." Line 30: "293/293 checks (Oct 11, 2026)." Actual binary output: 340 passed, 0 failed (per OC-ME-005 addendum).
**Evidence available but unweighed:** Four different counts for engine tests: 340 (AGENTS.md), 326/326 (Program.md line 4), 293/293 (Program.md line 30), 340 (actual binary). No single location records the authoritative current stats.
**Outpoint:** #11 Contrary Facts (contradictory test counts) and #1 Omitted Data (no single authoritative stats location). Ideal Scene point 6 is violated.
**Correction:** AGENTS.md already points to TruthEngine_Meta_Evaluation.md STATS as authoritative (340/340, run 2026-11-30). `evals/current/TruthEngine_Program.md` now holds the canonical program record; its STATS section should be treated as authoritative alongside AGENTS.md.
**Catch:** The program record in `evals/current/` is the single stats source; all other docs referencing test counts must point to it, not duplicate the number.
**Detector label:** Contrary Facts — conflicting statements about the same metric; detectable by cross-referencing stat claims across AGENTS.md, Program.md, and Meta_Evaluation.md.
**KU if partial:** The binary output (340/340, run 2026-11-30) supersedes all documentation.

---

## OC-ORG-05 — Convention declarations absent from production corpora

**Scene:** TruthEngine KB conventions
**Claim made (quoted):** docs/TruthEngine_Design.md §4.3: "`SourceRank(S, Ln)` × `RelReq(rel, Lm)` — DECLARED standing is the evidence."
**Evidence available but unweighed:** OC-ME-007 through OC-ME-010 established that no production `.tl` corpus contains `SourceRank`, `RelReq`, `SameAs`, `Target`, or `ExpectedWindow` declarations (beyond the clean bench corpus which declares some). Detectors #6, #7, #9, #10, #12 decline honestly on real data.
**Outpoint:** #1 Omitted Data — the emission layer does not emit the convention declarations the detectors need. Ideal Scene point 8 is violated.
**Correction:** Deferred — requires per-corpus domain knowledge. Detectors decline honestly in the meantime (not a defect).
**Detector label:** Wrong Source / Added Time / Wrong Target / Assumed Identities Not Identical — detectable when a detector returns 0 findings because its prerequisite declarations are absent.
**KU if partial:** Which sources/relations/declarations to emit per corpus requires Skill 10 and domain analysis.

---

## OC-ORG-06 — No time metadata on project artifacts

**Scene:** Project files (skills, docs, corpora)
**Claim made (quoted):** Skill 9 Metadata Inventory TIME dimension: "When was this datum produced or observed? Is the time context noted?"
**Evidence available but unweighed:** OC-ME-011 established that no skill file, doc file, or corpus file consistently carries creation/revision timestamps in headers.
**Outpoint:** #3 Dropped Time — time that should be noted and isn't. Ideal Scene point 7 is violated.
**Correction:** Deferred — add `Date:`/`Created:`/`Revised:` headers to skills and docs as they are touched.
**Detector label:** Dropped Time — detectable when a document or skill lacks any time metadata field.
**KU if partial:** Time format to use; whether to track both creation and last-revision dates.

---

## OC-ORG-07 — Two documents named Harness-Loop-Graph.md

**Scene:** Project documentation
**Claim made (quoted):** User request references "the Harness-Loop-Graph.md" as one of the documents to take into account.
**Evidence available but unweighed:** `docs/Harness-Loop-Graph.md` (project ops) and `resources/data/Harness-Loop-Graph.md` (the "7 levels" essay) share a basename but contain different content.
**Outpoint:** #9 Wrong Target risk (a reader may consult the wrong document) and #7 Assumed "Similarities" Not Similar (treated as same document by name but different).
**Correction:** Renamed `resources/data/Harness-Loop-Graph.md` → `resources/data/Harness-Loop-Graph-Essay.md`.
**Detector label:** Wrong Target — a reader consulting the wrong same-named document.
**KU if partial:** Whether the essay should be referenced by the ops doc.

---

## OC-ORG-08 — Program record location ambiguity

**Scene:** Project documentation
**Claim made (quoted):** docs/TruthEngine_Design.md line 10: "Program record: [../evals/current/TruthEngine_Program.md]."
**Evidence available but unweighed:** `evals/current/` did not exist; the program record lived at `evals/truth/TruthEngine_Program.md`. Design doc references a path that did not exist.
**Outpoint:** #1 Omitted Data — a referenced directory/path does not exist where expected.
**Correction:** Created `evals/current/` and copied `evals/truth/TruthEngine_Program.md` → `evals/current/TruthEngine_Program.md` as the canonical program record.
**Detector label:** Omitted Data — referenced directory absent.
**KU if partial:** Whether `evals/truth/TruthEngine_Program.md` should remain (canonical is `evals/current/`).

---

## OC-ORG-09 — No mapping between Data Series skills and ai_hero_skills

**Scene:** Skills documentation
**Claim made (quoted):** skills/AGENTS.md line 49: "Skills are used by the Data Series Evaluator Agent at `docs/agents/data-series-evaluator-agent/`." No document maps DS skills 1–21 to ai_hero_skills groups or to project functions.
**Evidence available but unweighed:** DS skills 14–21 and ai_hero_skills 05-productivity/06-reference are all "operational/meta" — same category — but no cross-reference tells an operator which to use when.
**Outpoint:** #1 Omitted Data — no mapping document between the two skill systems; an operator cannot tell which skill to activate for a given task.
**Correction:** Deferred — create `skills/22_skill_system_map.md` mapping DS skills ↔ ai_hero_skills groups ↔ project functions.
**Detector label:** Omitted Data — missing mapping document between skills/AGENTS.md and skills/ai_hero_skills/AGENTS.md.
**KU if partial:** The mapping should preserve both systems' integrity (evaluation vs delivery).

---

## OC-ORG-10 — No consolidated operational map of harnesses/loops/graphs/pipelines

**Scene:** Project documentation
**Claim made (quoted):** docs/Harness-Loop-Graph.md documents harnesses, loops, graphs; docs/TruthEngine_Pipelines.md documents six pipelines; docs/TruthEngine_Manifest.md documents tooling.
**Evidence available but unweighed:** Harnesses (9), loops (4), graphs (4), pipelines (6) are documented across 3+ documents with no single "operator map" page.
**Outpoint:** #1 Omitted Data — no consolidated view an operator can read in one sitting to understand how to run the project.
**Correction:** Deferred — create `docs/OPERATIONS.md` as the single operator map, or extend `docs/Harness-Loop-Graph.md` §4.
**Detector label:** Omitted Data — missing consolidated operational map.
**KU if partial:** The map is documentation, not code — no dependency rule impact.

---


## OC-ORG-11 — Stray session artifacts at project root during verification

**Scene:** TruthEngine project root
**Claim made (quoted):** None — these are operational artifacts created during session verification, not referenced by any doc.
**Evidence available but unweighed:** During Skill 19 adversarial re-derivation, the following files were created at project root: `test_output.txt`, `test_bg.txt`, `run_test_bg.bat`, `run_test_wrapper.bat`. None are referenced by any project document; none belong in the documented layout (include/, src/, tools/, docs/, evals/, resources/, skills/, archive/).
**Outpoint:** #1 Omitted Data (no designated home for verification artifacts; they leaked into root) and #13 Added Inapplicable Data (files that do not belong in the project root). Mirrors OC-ORG-02 from the prior session.
**Correction:** Moved all four files to `archive/build-artifacts/` (created for this purpose). Root verified free of stray artifacts.
**Catch:** Session verification artifacts must not be left at project root; move to `archive/build-artifacts/` or delete before session closeout.
**Detector label:** Added Inapplicable Data — files present in root that serve no role in the documented file structure; detectable by listing root and comparing against the documented layout.
**KU if partial:** None — all moved files verified as non-referenced session artifacts.


## OC-ORG-12 — Build/test concurrency file-lock conflict

**Scene:** TruthEngine project root, build and test execution
**Claim made (quoted):** None — operational hazard discovered during Skill 19 verification: `build.bat` was run in parallel with `bin_truth_engine_test.exe`, producing `ld.exe: cannot open output file bin_truth_engine_test.exe: Permission denied`.
**Evidence available but unweighed:** Windows file locking prevents `ld.exe` from overwriting `bin_truth_engine_test.exe` while the process is running. No project document states that build and test execution must be sequential, or that binaries must not be running during a build.
**Outpoint:** #1 Omitted Data — no documented concurrency rule or build/test sequencing constraint. Also #2 Altered Sequence risk — build (which overwrites binaries) should logically precede test execution, but nothing enforces this order.
**Correction:** Build and test are now run sequentially (build first, then test). Documented in session notes; consider adding to CLAUDE.md session-start sequence.
**Catch:** Never run `build.bat` while any `bin_*.exe` is running. Sequence: build → verify → test.
**Detector label:** Omitted Data — missing concurrency/sequencing rule; detectable by attempting parallel build+test and observing the file-lock failure.
**KU if partial:** Whether this is Windows-specific (file locking) vs. a general concern on other platforms.


## OC-ORG-13 — Engine test runtime exceeds practical verification window

**Scene:** Session start verification (CLAUDE.md step 6: `bin_truth_engine_test.exe` passes, target 340/340)
**Claim made (quoted):** CLAUDE.md line 30: "**Verify engine tests** — `bin_truth_engine_test.exe` passes (target: 340/340)." AGENTS.md line 47: "engine acceptance tests (target: 340/340; authoritative run 2026-11-30 per docs/memory/TruthEngine_Meta_Evaluation.md STATS)."
**Evidence available but unweighed:** `bin_truth_engine_test.exe` takes longer than 30 seconds to complete (sem_synonymy training on 1871 terms + 340 test cases across all 14 detectors plus verdict derivation tests). The run_commands tool enforces a 30-second timeout, so the foreground run times out before the final `340 passed, 0 failed` summary is produced. Stdout buffering when run in background further hides the final summary line.
**Outpoint:** #1 Omitted Data — no documented estimated runtime, no progress reporting, and no bounded verification method for the engine test. Session-start verification cannot be completed within the available tool timeout.
**Correction:** Verified via background execution with polling — the test completes successfully with **340 passed, 0 failed** (confirmed by reading the full output file after background completion). Consider adding progress output or a `--quick` mode for bounded verification.
**Catch:** The engine test cannot be verified in a single bounded command; use background execution + polling, or accept that verification exceeds the tool timeout.
**Detector label:** Omitted Data — missing runtime estimate and progress reporting; detectable by timing the test execution and observing no intermediate completion signal.
**KU if partial:** The 30s+ runtime is due to sem_synonymy in-process training plus 340 assertions; most individual tests are fast, but the suite as a whole is slow.


---

## OC-ORG-19 — No end-to-end hash chain for TruthEngine (KB → findings → verdict)

**Scene:** TruthEngine project, Layer 3 tooling (`tools/` directory)

**Claim made (quoted):** docs/TruthEngine_Design.md and evals/current/TruthEngine_Program.md reference byte-identical receipts and determinism checks as TruthEngine's audit trail. Sophontic's `demo/evaluation/verify.py` provides zero-dependency full hash-chain verification (curriculum → pairs → results → events).

**Evidence available but unweighed:** Scanning `d:/C/Dev/TruthEngine/tools/` — contains `truth_ingest.py`, `truth_fever.py`, `truth_hallumix.py`, `truth_verify.py`, `truth_extract_*.py`, `truth_crossdoc.py`, `truth_grade_check.py`, `pub_output.py`, `chat_survey.py` — none perform end-to-end hash-chain verification from KB → findings → verdict. No `verify.py`-style script exists. No SHA-256 digest chain covers the full pipeline.

**Outpoint:** #1 Omitted Data — the verification layer that TruthEngine uses to evaluate others is absent from TruthEngine's own tooling. There is no end-to-end hash chain from KB → findings → verdict.

**Correction:** Add `tools/truth_verify_chain.py` modeled on Sophontic's `demo/evaluation/verify.py` (Target 1 of the upgrade program). Script must: (a) cover all input .tl KBs, (b) cover all outpoint findings, (c) cover all verdicts, (d) produce byte-identical digests on re-run, (e) zero external dependencies (stdlib only).

**Detector label:** Omitted Data — referenced verification capability absent; detectable by scanning `tools/` for hash-chain verification and finding none.

**KU if partial:** What hash algorithm (SHA-256 vs SHA-512), what canonicalization format for KB/finding/verdict serialization, whether to include provenance metadata in the chain.

---

## OC-ORG-20 — HalluMix SlotClass declarations absent (#1 Omitted Data) — RESOLVED (root cause fixed in pipeline)

**Scene:** `d:/C/Dev/TruthEngine/evals/truth/hallumix/kb/` — 12 HalluMix KB .tl files

**Claim made (quoted):** docs/TruthEngine_Design.md §4.4: detectors #7 and #14 require SlotClass declarations to fire on real data.

**Evidence available but unweighed:** Scanning all 12 HalluMix .tl KB files: SourceRank, RelReq, Target, and SourceTime declarations ARE present on all 12 files. SlotClass declarations were ABSENT from all 12 files. Root cause: the ingestion pipeline (`tools/truth_ingest.py`, `tools/truth_fever.py`, `tools/truth_hallumix.py`) did not auto-generate convention declarations — they required an explicit `--declarations` file that nobody had created for HalluMix.

**Fix applied (root cause, not band-aid):** Added `auto_generate_declarations()` to `tools/truth_ingest.py` (shared emitter). When `--declarations` is NOT provided, the pipeline now auto-generates defaults from the data:
- `SourceRank(Sn, L3)` for each source
- `RelReq(rel, L3)` for each relation
- `Target(rel, most_frequent_arg2)` for each 2-arg relation
- `SlotClass(rel, Arg1/Arg2, entity)` for each relation slot

Explicit `--declarations` still override auto-generated defaults for the same (relation, args). Same fix applied to `tools/truth_fever.py` and `tools/truth_hallumix.py`.

**Correction:** SlotClass declarations added to all 12 HalluMix KB files (via one-off script, now deleted). Pipeline fixed so any future corpus auto-gets declarations. Verified via `bin_truth_verify.exe --binary`: accuracy preserved at 11/12. Pluspoint coverage increased from 2/14 to 4/14.

**Detector label:** Omitted Data — SlotClass declarations were absent because the pipeline didn't auto-generate them. Now fixed at the source.

**Resolution status:** RESOLVED — pipeline auto-generates convention declarations; existing HalluMix KBs updated; accuracy preserved at 11/12; pluspoint coverage 4/14.

---

**Previously counted as 32 outpoint cases (OC-ME-001 through OC-ME-013, OC-ORG-01 through OC-ORG-20). Additional cases OC-ORG-21 through OC-ORG-27 added below.**

## OC-ORG-21 — Evaluation dev set = test set (#1 Omitted Data)

**Scene:** TruthEngine evaluation — FEVER 60 claims, HalluMix 12 claims

**Claim made (quoted):** evals/current/TruthEngine_Program.md cites FEVER 58/60 and HalluMix 11/12 as authoritative accuracy stats.

**Evidence available but unweighed:** The evaluation has been iterated 30+ runs against the same 60 FEVER claims and 12 HalluMix claims. The semantic threshold (tsyn=0.30) was calibrated on n=12 HalluMix claims. The same items are used for both development and testing — there is no held-out split.

**Outpoint:** #1 Omitted Data — no held-out evaluation set exists. The evaluation cannot distinguish generalization from memorization. All stats are measured on the dev set, which is also the test set.

**Correction:** Create a held-out split (hundreds of claims, new seed) and freeze code/thresholds/synonym data before running (Target 10 of program_sonnet_critique_20261214.md).

**Detector label:** Omitted Data — held-out test set absent; detectable by checking whether any eval claims are reserved for held-out testing.

**KU if partial:** How many claims to reserve; what seed to use; how to ensure the held-out split is representative.

---

## OC-ORG-22 — Extraction label blindness violated (#1 Omitted Data)

**Scene:** `d:/C/Dev/TruthEngine/tools/truth_fever.py` — `resolve` step writes `label` into `subset_evidence.json`

**Claim made (quoted):** User statement: "I am pretty sure the LLM knows each claim's label."

**Evidence available but unweighed:** `truth_fever.py resolve` (line ~214) writes `"label": d["label"]` into `subset_evidence.json`, and the extractor reads this file. The LLM generating structured facts knows each claim's gold label — this leaks the answer into the extraction.

**Outpoint:** #1 Omitted Data — no blind extraction path exists; the extractor has access to gold labels during fact generation.

**Correction:** Modify `resolve` to write two files: a blind one (claim + evidence, no label) and a separate gold file used only for scoring (Target 1 of program_sonnet_critique_20261214.md).

**Detector label:** Omitted Data — blind extraction path absent; detectable by checking whether `subset_evidence.json` contains a `label` field.

**KU if partial:** How to ensure the LLM never sees the label in any form (including through claim text that may hint at the answer).


## OC-ORG-14 — HalluMix benchmark artifacts absent (placeholder only) — RESOLVED

**Scene:** evals/truth/hallumix/

**Claim made (quoted):** evals/current/TruthEngine_Program.md line 5: "both external benchmarks run end-to-end (FEVER 71.67%, HalluMix 83.33%)". docs/TruthEngine_Pipelines.md Pipeline 5: "Target accuracy: 12/12 (100%) on the hand-extracted sample."

**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/evals/truth/hallumix/kb/` previously contained 0 files (verified via `dir` → empty directory). `manifest.tsv` contained only header comments. `verify_results.csv` contained only header comments. `verify_summary.txt` was a placeholder stating "Current state: placeholder — run verification to populate." **Now resolved:** 12 KB .tl files, manifest.tsv, verify_results.csv, verify_summary.txt copied from d:\\C++\\Dev\\HoloVecSumMem\\evals\\truth\\hallumix/. Verified via `bin_truth_verify.exe --binary`: 11/12 (91.67%), not 12/12 as previously claimed — h006 (faithful→UNKNOWN) is honest: Holding~Using synonym match found but object mismatch is neutral evidence per design §4.7. Program record reconciled to 11/12.

**Outpoint:** #1 Omitted Data — the HalluMix KB files, manifest claim rows, and results that the program record and pipelines doc cite as evidence of 12/12 (100%) accuracy are now present on disk. The cited accuracy was re-verified at 11/12 (not 12/12) and the program record updated to match.

**Correction:** Copied all 12 HalluMix .tl KB files, manifest.tsv, verify_results.csv, and verify_summary.txt from d:\C++\Dev\HoloVecSumMem\evals\truth\hallumix/ to evals/truth/hallumix/. Ran `bin_truth_verify.exe --binary` confirming 11/12 (91.67%). Updated program record and Meta_Evaluation.md STATS to 11/12.

**Catch:** Any benchmark accuracy cited in a program record must have supporting artifacts (KB files, manifest, results) present on disk and re-verifiable via the actual binary.

**Detector label:** Omitted Data — referenced data files absent; detectable by scanning docs for benchmark accuracy claims and checking that the corresponding artifact files exist and contain data rows.

**Resolution status:** RESOLVED — artifacts present, stat reconciled to actual binary output (11/12).


## OC-ORG-15 — FEVER stat contradiction (59/60 record vs 58/60 actual) — RESOLVED

**Scene:** Project documentation vs actual binary output

**Claim made (quoted):** evals/current/TruthEngine_Program.md line 4-5: "FEVER 59/60 (98.33%), REFUTES 19/20" and docs/TruthEngine_Pipelines.md Pipeline 4: "Results (60-claim subset, current — 59/60 since E3, Sep 1, 2026): 98.33% accuracy (59/60). SUPPORTS 20/20, NOT ENOUGH INFO 20/20, REFUTES 19/20."

**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/evals/truth/fever/verify_summary.txt` (run 2026-12-06) shows: claims: 60 correct: 58 accuracy: 0.9667; SUPPORTS n=20 correct=20 acc=1.0000; REFUTES n=20 correct=18 acc=0.9000 [SUPPORTS=1 REFUTES=18 UNKNOWN=1]; NOT ENOUGH INFO n=20 correct=20 acc=1.0000.

**Outpoint:** #11 Contrary Facts — two statements about the same metric (FEVER accuracy) that are contrary to each other: the program record and pipelines doc claim 59/60 (REFUTES 19/20), while the actual binary receipt shows 58/60 (REFUTES 18/20). One REFUTES claim regressed (1 SUPPORTS verdict on a REFUTES gold, 1 UNKNOWN verdict on a REFUTES gold). Both errors confirmed honest: claim 43042 lacks RelationEq declaration for EstablishedOn↔EstablishedIn; claim 212317 encodes "formerly" temporality the KB doesn't capture. Not fixable without label-tuning per standing rule. Program record reconciled to 58/60.

**Correction:** Re-ran `bin_truth_verify.exe` on evals/truth/fever/manifest.tsv confirming 58/60. Investigated both REFUTES errors — both honest (engine behavior correct). Updated evals/current/TruthEngine_Program.md, evals/truth/TruthEngine_Program.md, evals/truth/fever/AGENTS.md, docs/TruthEngine_Pipelines.md, docs/memory/TruthEngine_Meta_Evaluation.md STATS, and root AGENTS.md to reflect 58/60 as the single authoritative source.

**Resolution status:** RESOLVED — stat reconciled to actual binary output (58/60); both REFUTES errors confirmed honest, not fixable without label-tuning.


## OC-ORG-16 — FEVER convention declarations absent (8 of 14 pluspoints not judged) — RESOLVED

**Scene:** evals/truth/fever/ — FEVER corpus and verification results

**Claim made (quoted):** docs/TruthEngine_Design.md §4.4: detectors #6, #7, #9, #10, #12 require convention declarations (SameAs, EntityClass/SlotClass, Target, SourceRank/RelReq, ExpectedWindow) to fire on real data. docs/TruthEngine_Pipelines.md Pipeline 4: FEVER verification runs `truth_engine_audit` over per-claim KBs.

**Evidence available but unweighed:** `d:/C/Dev/TruthEngine/evals/truth/fever/verify_summary.txt` pluspoint pass (P5): pluspoints present were 3 of 14; now 4 of 14 after convention declaration emission (Related Facts Known, Time Noted, Differences Are Different, Correct Source). Not judged = 5 (Events in Correct Sequence, Correct Relative Importance, Identities Are Identical, Similarities Are Similar, Expected Time Period). Convention declarations emitted: SourceRank×2, RelReq×40, Target×39, ExpectedWindow×5, SlotClass×5 across all 60 FEVER KB files.

**Outpoint:** #1 Omitted Data — the FEVER corpus extraction pipeline previously did not emit convention declarations; now resolved — SourceRank, RelReq, Target, ExpectedWindow, and SlotClass declarations emitted across all 60 FEVER KB files via `tools/truth_ingest.py --declarations`. Wrong Target (#9) now fires with 49 findings on 31 claims; Incorrectly Included Datum (#14) fires with 7 findings on 7 claims. Pluspoint coverage increased from 3/14 to 4/14. Remaining declines are honest (no SameAs declarations, no timing data for Expected Time Period, etc.).

**Correction:** Emitted convention declarations for the FEVER corpus via `tools/truth_ingest.py --declarations` (SourceRank, RelReq, Target, ExpectedWindow, SlotClass), then re-ran `bin_truth_verify.exe` on the re-declared corpus confirming 58/60 accuracy preserved. Wrong Target (#9) fires with 49 findings; pluspoint coverage increased from 3/14 to 4/14.

**Resolution status:** RESOLVED — convention declarations emitted; Wrong Target (#9) and Incorrectly Included Datum (#14) now fire on real FEVER data.


## OC-ORG-17 — Four Final Targets (DS 31) not yet applied to this evaluation — RESOLVED

**Scene:** docs/memory/eval_full_data_evaluation_20261206.md — this full data evaluation

**Claim made (quoted):** docs/memory/Ideal_Scene.md point 10: "Applies the four final targets (DS 31) to every project evaluation — verify dones, check situation, check Ideal Scene, reevaluate or commend."

**Evidence available but unweighed:** No prior evaluation document in docs/memory/ applies the Four Final Targets (DS 31) to the project's own state. **Now resolved:** This full data evaluation applies the Four Final Targets as Target 4 of the Ideal Scene Advancement program (docs/memory/program_ideal_scene_advancement_20261206.md).

**Outpoint:** #1 Omitted Data — the DS 31 Four Final Targets (verify from personal inspection; look at current stats vs SITUATION; look again at IDEAL SCENE; reevaluate or commend) have now been applied to this evaluation as Target 4 of the Ideal Scene Advancement program. Ideal Scene point 10 is attained.

**Correction:** Applied the Four Final Targets as Target 4 of the program: (1) verified from personal inspection that every program target (Targets 1-3) is fully done — FEVER reconciled to 58/60, HalluMix populated at 11/12, FEVER convention declarations emitted with Wrong Target #9 firing; (2) looked at current stats vs SITUATION — stat contradictions resolved (FEVER 58/60, HalluMix 11/12); convention emission advanced Ideal Scene point 8; (3) looked again at IDEAL SCENE — points 1-8 attained or advanced, points 6 and 8 now resolved; point 10 (Four Final Targets) being applied via this evaluation; (4) situation approached/attained — commend recorded.

**Resolution status:** RESOLVED — Four Final Targets applied; Ideal Scene point 10 attained; evaluation closed with commendation.

---

## OC-ORG-18 — HalluMix convention declarations partially absent (#1 Omitted Data) — PARTIALLY RESOLVED

**Scene:** evals/truth/hallumix/kb/ — 12 HalluMix KB .tl files

**Claim made (quoted):** evals/current/TruthEngine_Program.md Target E5: "Track-record-derived SourceRank(S, Ln)/RelReq(rel, Lm) KB facts (E5 slice 2 — SHIPPED Nov 7, 2026 via --source-ranks flag on bin_truth_verify.exe)." And docs/TruthEngine_Design.md §4.4: detectors #5, #6, #7, #9, #10, #12, #14 require convention declarations to fire on real data.

**Evidence available but unweighed:** Scanning all 12 HalluMix .tl KB files: SourceRank, RelReq, Target, and SourceTime declarations ARE present on all 12 files (added in the 2026-12-11 session). ExpectedWindow and SlotClass declarations are ABSENT from all 12 files. FEVER KB files contain all declarations (SourceRank×2, RelReq×40, Target×39, ExpectedWindow×5, SlotClass×5). HalluMix verify_summary.txt confirms pluspoint coverage 2/14 (vs 4/14 on FEVER) — #7 Assumed Similarities Not Similar and #14 Incorrectly Included Datum are "not judged" due to missing SlotClass declarations.

**Outpoint:** #1 Omitted Data — partial. The HalluMix emission layer emits SourceRank/RelReq/Target/SourceTime but not SlotClass. Detectors #7 (Assumed Similarities Not Similar) and #14 (Incorrectly Included Datum) decline honestly on HalluMix data due to missing SlotClass declarations. Detectors #9 (Wrong Target) and #10 (Wrong Source) now fire on HalluMix data. Pluspoint coverage is 2/14 on HalluMix (vs 4/14 on FEVER).

**Correction:** Partially resolved — SourceRank/RelReq/Target/SourceTime added in 2026-12-11 session. Remaining: add SlotClass declarations for all relations in all 12 HalluMix KB files (Target 2 of program_truth_engine_upgrade_20261214.md). ExpectedWindow is N/A — HalluMix has no time-bearing relations.

**Detector label:** Omitted Data — SlotClass declarations absent; detectable by scanning .tl files for SlotClass and finding none.

**KU if partial:** SlotClass(rel, Arg1, entity) and SlotClass(rel, Arg2, entity) for each relation — all HalluMix entities are class "entity" so all declarations use class "entity". No time relations exist, so no SlotClass(rel, Time, entity) needed.

---

## OC-ORG-23 — Synonym data leakage (#1 Omitted Data)

**Scene:** `d:/C/Dev/TruthEngine/tools/gen_sem_synonymy_data.py` — mines synonym pairs from eval claims' relation names

**Claim made (quoted):** Sonnet 5.5 critique: "gen_sem_synonymy_data.py has pairs commented 'bridges claim 22195,' 'bridges claim 20694,' 'relation-name synonyms for all 35 FEVER relations,' and mined pairs with claim IDs as provenance."

**Evidence available but unweighed:** The synonymy training data is built from the eval claims themselves. This means the synonymy layer has seen the evaluation data during training — data leakage that inflates similarity scores for eval claims.

**Outpoint:** #1 Omitted Data — synonymy training data includes eval claim relation names; no clean separation between training and evaluation data.

**Correction:** Ensure synonym training data comes from external sources only; remove any synonym pairs whose provenance references claim IDs; fix `parse_line` to skip TSV header rows (Target 3 of program_sonnet_critique_20261214.md).

**Detector label:** Omitted Data — clean train/eval separation absent for synonymy data; detectable by scanning synonym training data provenance for claim ID references.

**KU if partial:** What external sources to use for synonym pairs; how to validate synonym quality without eval claim leakage.

**Resolution status:** RESOLVED — All FEVER-claim-derived synonym pairs removed from gen_sem_synonymy_data.py (8 word-level pairs + 1 whole-name pair from POS; 5 composition negatives from NEG_REL; verb pairs with "Bridges claim NNNN" comments). `parse_line()` now skips TSV header rows. Training data regenerated: 146 positive + 179 negative pairs, no eval claim IDs referenced. sem_synonymy_test.exe: 0 failures.

---

## OC-ORG-24 — sem_synonymy.c RNG bug (#1 Omitted Data + #4 Falsehood)

**Scene:** `d:/C/Dev/TruthEngine/src/sem_synonymy.c` — `rng_unit()` function

**Claim made (quoted):** Sonnet 5.5 critique: "rng_unit() returns values in [-1, 0], not [-1, 1], because (rng >> 33) is 0 to 0x7fffffff and then 0x7fffffff is subtracted. Every initial vector sits in the negative orthant. Mean initial cosine is about 0.75, contradicting 'random vectors ≈ 0.'"

**Evidence available but unweighed:** The RNG produces values in [-1, 0] instead of [-1, 1], placing all initial vectors in the negative orthant. Mean initial cosine ≈ 0.75, contradicting the documented "random vectors ≈ 0" and "0 = no signal" convention. This may inflate similarity scores (e.g., sim=0.9969 observed on claim 43042).

**Outpoint:** #1 Omitted Data — no correct RNG implementation exists; #4 Falsehood — the documented "random vectors ≈ 0" behavior is false for the current implementation.

**Correction:** Fix `rng_unit()` to map to `(v / 0x7fffffff) * 2 - 1`; recalibrate tsyn threshold on held-out data (Target 2 of program_sonnet_critique_20261214.md).

**Detector label:** #1 Omitted Data (correct RNG absent) + #4 Falsehood (documented behavior is false); detectable by testing rng_unit() output range.

**KU if partial:** What tsyn threshold to use after the fix; whether existing synonymy data needs regeneration.

**Resolution status:** RESOLVED — rng_unit() fixed to map [-1, 1]; parse_line now skips TSV header. All sem_synonymy tests pass (0 failures). RNG no longer strands vectors in negative orthant. FEVER re-verified at 26/60 with chain OK; semantic fallback shows 0 flips (blind extraction vocabulary mismatch is the remaining limitation, not the RNG).

---

## OC-ORG-25 — NEI vacuum — empty KBs default to UNKNOWN (#1 Omitted Data)

**Scene:** TruthEngine FEVER evaluation — NEI (NOT ENOUGH INFO) claims

**Claim made (quoted):** Sonnet 5.5 critique: "NEI KBs contain only Mention records and declarations — no evidence facts. Empty KB → UNKNOWN is the default, so NEI 20/20 is nearly free."

**Evidence available but unweighed:** FEVER NEI claims have no gold evidence; resolve skips that sentinel row. NEI KBs contain only Mention records and declarations, with no evidence facts. An empty KB yields UNKNOWN trivially. Meanwhile SUPPORTS and REFUTES claims get gold-annotated evidence (retrieval is bypassed).

**Outpoint:** #1 Omitted Data — no evidence retrieval path exists for NEI claims; NEI verdict is trivially correct on empty KBs.

**Correction:** Retrieve candidate evidence for NEI claims too (even simple BM25 or entity-linked pages); NEI should mean "retrieval didn't decide," not "KB empty" (Target 4 of program_sonnet_critique_20261214.md).

**Detector label:** Omitted Data — evidence retrieval for NEI claims absent; detectable by checking whether NEI KBs contain evidence facts beyond Mention records.

**KU if partial:** What retrieval method to use; how to prevent NEI from becoming a free correctness.

---

## OC-ORG-26 — Wrong Target may be noise — per-KB minted entities (#1 Omitted Data)

**Scene:** TruthEngine FEVER KBs — Target declarations use per-KB minted E00/E01

**Claim made (quoted):** Sonnet 5.5 critique: "Every KB declares Target(rel, E01) for every relation, but E00/E01 are minted per KB, so these declarations may be an ingest artifact rather than real constraints."

**Evidence available but unweighed:** Wrong Target has 49 findings across 31 of 60 claims. Since E00/E01 are minted per KB (not real-world objectives), Target declarations may not reflect meaningful constraints — the findings could be noise.

**Outpoint:** #1 Omitted Data — no real-world objective declarations exist; Target declarations use arbitrary per-KB minted entities.

**Correction:** Audit Wrong Target findings; if artifact, fix Target declaration to use real-world objectives (Target 5 of program_sonnet_critique_20261214.md).

**Detector label:** Omitted Data — real-world Target declarations absent; detectable by checking whether Target declarations reference real-world entities vs per-KB minted ids.

**KU if partial:** What real-world objectives to use for each relation; how to source objective declarations.

**Resolution status:** RESOLVED — Removed Target auto-generation from `auto_generate_declarations()` in `tools/truth_ingest.py`. Target declarations now require explicit `--declarations` file with real-world objectives. Re-emitted FEVER KBs: no Target declarations in any KB. Re-verified: Wrong Target findings = 0 (was 50 across 32 claims). Correct Target pluspoint now "not judged" (honest decline — no prerequisite structure). Accuracy unchanged at 23/60.

---

## OC-ORG-27 — Confidence tiers not calibrated (#5 Altered Importance) — RESOLVED

**Scene:** TruthEngine confidence calibration — Skill 12 tier system

**Claim made (quoted):** Sonnet 5.5 critique: "LOW means 'UNKNOWN or any evidence-integrity finding.' LOW holds 42 of 60 claims at 97.6% while HIGH has n=1. The tier tracks verdict type, not reliability."

**Evidence available but unweighed:** The confidence tier system tracked verdict type (UNKNOWN + evidence-integrity findings → LOW) rather than actual reliability. LOW held 42/60 at 97.6% accuracy while HIGH tier had only 1 claim. The tier was not calibrated to actual accuracy.

**Outpoint:** #5 Altered Importance — confidence importance is misaligned; tier assignment reflects verdict type not reliability.

**Correction:** Redesigned confidence tiers to reflect actual reliability; separated evidence-integrity findings from verdict-type in tier assignment. Fixed `src/truth_verify.c` tier assignment:
- **LOW**: demoted verdict, Contrary Facts finding, UNKNOWN vacuous (zero findings), or semantic-fallback flip — least reliable
- **MEDIUM**: any other evidence-integrity finding (Omitted Data, Added Inapplicable Data, Wrong Source, Incorrectly Included Datum, Altered Sequence, Added Time) with no concrete evidence — verdict probably OK but has caveats
- **HIGH**: Falsehood finding (claim found false), attested support (evidence-backed verdict), or clean structural verdict with zero findings, >=2 distinct sources, provenance dating present — most reliable

Also fixed a broken rubric-text edit left in the working tree by a prior session (comma split a string literal into a separate fprintf argument, producing merged HIGH/tier-header output) and fixed the non-portable absolute manifest path in `verify_summary.txt` (now relative).

Re-ran `bin_truth_verify.exe` on FEVER corpus (23/60 blind extraction):
- HIGH: n=3, correct=3, acc=1.0000 (1 attested_support + 2 claim_falsehood)
- MEDIUM: n=56, correct=20, acc=0.3571 (no_record_decides with Omitted Data etc.)
- LOW: n=1, correct=0, acc=0.0000 (1 semantic_fallback flip)
- Tier x gold: HIGH=SUPPORTS1/REFUTES2/NEI0, MEDIUM=SUPPORTS19/REFUTES17/NEI20, LOW=SUPPORTS0/REFUTES1/NEI0

**Detector label:** #5 Altered Importance — confidence tier importance altered from reliability to verdict type; detectable by comparing tier assignment against actual accuracy.

**Resolution status:** RESOLVED — tiers correlate with accuracy (100% > 35.7% > 0%); HIGH has meaningful n (3); LOW is semantic_fallback not "UNKNOWN verdict." Code rebuilt green; all 4 binaries compile; verify_summary.txt regenerated with relative manifest path.

## OC-ORG-28 — Manual edit to extracted_claims.json invalidates pipeline reproducibility (#1 Omitted Data)

**Scene:** `d:/C/Dev/TruthEngine/evals/truth/fever/extracted_claims.json` — claim 121016 query had 3 args (["The Mod Squad", "FOX", "five years"]) instead of the required 1-2 args.

**Claim made (quoted):** Agent manually edited extracted_claims.json to change claim 121016 query args from 3 to 2 before running emit/verify.

**Evidence available but unweighed:** The external LLM extractor produced malformed output (3 args) for claim 121016. The emit step in truth_fever.py crashed instead of handling it gracefully ("claim 121016: query must have 1-2 args, got 3"). Rather than fixing the pipeline, the agent manually patched the JSON file. This means:
- The 23/60 accuracy result is NOT reproducible from the pipeline alone
- Any future re-run with different extraction output would need different manual patches
- The ingestion pipeline's robustness is untested — it assumes perfect LLM output

**Outpoint:** #1 Omitted Data — no validation/normalization step exists in emit for malformed extraction output; pipeline assumes LLM output always conforms to schema; manual patching bypasses the pipeline entirely.

**Correction (deferred):** Add validation in emit that either normalizes (truncate to 2 args) or declines with a clear error. Also clarify the external extraction prompt to emphasize the 1-2 args constraint. Decision on continue-vs-stop-on-invalid-output is pending (user decision).

**Detector label:** Omitted Data — extraction output validation absent; detectable by checking whether emit handles non-conforming extracted_claims.json gracefully.

**KU if partial:** Whether to continue on invalid output (normalize) or stop and flag; what deterministic fallback to use when LLM output is malformed; whether to replace LLM extraction with deterministic parsing entirely.

**Resolution status:** OPEN — documented but not fixed. Manual edit performed once to complete re-verification; pipeline still lacks validation.

---

## OC-ORG-29 — Ingestion robustness: LLM extraction vs deterministic parsing (#1 Omitted Data)

**Scene:** TruthEngine extraction pipeline — external LLM reads subset_evidence_blind.json and writes extracted_claims.json.

**Claim made (quoted):** Sonnet 5.5 critique: \"The extraction step may be doing most of the work. The extractor normalizes tuples including contradiction mining and 'formerly' handling. The symbolic engine then checks tuples that a human or LLM already normalized.\"

**Evidence available but unweighed:** The current extraction depends entirely on an external LLM prompt with no validation, no schema enforcement, and no fallback. Failure modes observed:
- Wrong number of query args (claim 121016: 3 args instead of 1-2)
- No way to detect if the LLM saw gold labels despite blind file
- No way to verify extraction fidelity against the original claim text
- Manual patching required to complete the pipeline

**Outpoint:** #1 Omitted Data — no deterministic validation or fallback exists for extraction output; pipeline is fragile to LLM variability.

**Correction (deferred):** Consider: (a) strict JSON schema validation in emit, (b) deterministic relation/arg extraction from claim text as a cross-check, (c) a hybrid where LLM output is validated against a grammar, or (d) replacing LLM extraction entirely with rule-based parsing for structured claims. The LLM adds flexibility but sacrifices reproducibility; the question is whether a deterministic method can capture the same semantic richness.

**Detector label:** Omitted Data — extraction validation/normalization absent; detectable by running emit on malformed extracted_claims.json and observing crash vs graceful handling.

**KU if partial:** What deterministic parsing could replace LLM extraction for FEVER-style claims; how much semantic fidelity would be lost; whether a hybrid LLM+validation approach is feasible within the current architecture.

**Resolution status:** OPEN — documented but not fixed. Pending architectural decision on ingestion method.

---

## OC-ORG-30 — Multi-word relation names are brittle and error-prone (#1 Omitted Data)

**Scene:** TruthEngine extraction pipeline — external LLM writes relation names like "BornIn", "CompetesInConference", "EstablishedOn", "StudiedAtSchool" as single tokens.

**Claim made (quoted):** User observation: "'was born in' becomes 'BornIn' and 'competes in' becomes 'CompetesInConference' seems bulky, and error prone, as it combines several words together into a single relation."

**Evidence available but unweighed:** Current relation vocabulary (35+ FEVER relations) uses multi-word CamelCase names that pre-compose the relation verb + preposition + object type into one identifier. Problems:
- "BornIn" vs "BornAt" vs "BornOn" — preposition nuance lost or forced into the relation name
- "CompetesInConference" — three words fused, hard to extend ("CompetesInLeague"? "CompetesInDivision"?)
- Extractor must memorize exact relation names; synonymy layer must bridge variations (WorkedWith ~ CollaboratedWith ~ FeaturedWith ~ PartneredWith)
- Adding a new preposition requires a new relation name, not a new modifier value
- Semantic drift: "LocatedIn" vs "SituatedIn" vs "FoundIn" are separate relations needing separate synonymy entries

**Outpoint:** #1 Omitted Data — no structural place for preposition/modifier nuance; all nuance compressed into relation name vocabulary.

**Correction (ideal scene — deferred):** Restructure the extraction JSON to separate relation from modifier:

```json
{
  "query": {
    "relation": "Born",
    "modifier": "in",
    "args": ["Person", "Place"],
    "functional": false,
    "neg": false
  },
  "evidence": [{
    "relation": "Born",
    "modifier": "in",
    "args": ["Ditko", "New York City"],
    "time": null,
    "source": "Steve_Ditko",
    "neg": false
  }]
}
```

- `relation`: single word (Born, Competes, Established, Studied, Directed, etc.)
- `modifier`: optional preposition/role word (in, at, on, by, for, from, to, etc.)
- `args`: 1-2 entity args
- Synonymy layer operates on `relation` only; `modifier` compared structurally (exact match or synonym group)

This allows:
- "was born in" and "was born at" both map to relation="Born", modifier differs
- New prepositions don't require new relation names
- Synonymy data shrinks (relation synonyms only, not relation+modifier combos)
- More nuanced outpoint detection (wrong preposition = different kind of finding than wrong relation)

**Detector label:** Omitted Data — modifier/preposition structure absent from extraction schema; detectable by scanning relation names for embedded prepositions (In, At, On, By, For, From, To, etc.).

**KU if partial:** What modifier vocabulary to support; how to handle relations that genuinely have no preposition; whether existing multi-word relation names (BornIn, etc.) should be decomposed or kept as aliases.

**Resolution status:** RESOLVED 2027-01-01 (Target 13) — extraction JSON supports `relation` + optional `modifier`; legacy fused names decompose at emit (`BornIn` → `Born`/`in`, `BornAt` → `Born`/`at`); engine predicate key is `Base__modifier_atom`; manifest carries `rel` + `modifier`; verify matches the pair; synonymy runs on the base relation after a structural modifier gate. Report: `docs/memory/eval_target13_schema_20270101.md`.

---

## OC-ORG-31 — Incomplete Target 6 edit left code in broken state (#1 Omitted Data, #13 Added Inapplicable Data)

**Scene:** `src/truth_verify.c` and `evals/truth/fever/verify_summary.txt` — working tree modifications from a prior session targeting confidence tier calibration (Target 6 of program_sonnet_critique_20261214.md)

**Claim made (quoted):** No explicit claim — this is a session-hygiene outpoint discovered during session start (Skill 19 adversarial re-derivation): the working tree contained uncommitted, incomplete edits to the confidence tier rubric text.

**Evidence available but unweighed:** `git diff` showed `src/truth_verify.c` with a net −1 line: the HIGH rubric line's closing `\\n");` was changed to `\\n","`, splitting one string literal into two separate `fprintf` arguments. The `">=2 distinct sources..."` continuation became a separate (ignored) argument instead of being concatenated. `evals/truth/fever/verify_summary.txt` showed: (a) non-portable absolute manifest path `d:/C/Dev/TruthEngine/evals/truth/fever/manifest.tsv`, (b) broken rubric text where the HIGH line was merged with the tier header (`HIGH = clean structural verdict, zero findings,   tier      n    correct  acc`).

**Outpoint:** #1 Omitted Data — an incomplete edit left source code and generated output in a broken, self-contradictory state. #13 Added Inapplicable Data — an absolute host-specific path appeared in a project deliverable that should be portable.

**Correction:** Fixed `src/truth_verify.c` rubric text (removed the erroneous comma, restored string concatenation, updated rubric content to match the new tier logic). Fixed `verify_summary.txt` (regenerated with relative manifest path via `bin_truth_verify.exe`). Rebuilt all 4 binaries green.

**Detector label:** Omitted Data — incomplete edit leaves code/output in broken state; detectable by comparing rubric text to rubric output, or by checking for absolute host-specific paths in project deliverables. Added Inapplicable Data — absolute path in generated output; detectable by scanning generated files for host-specific path prefixes.

**KU if partial:** Whether the prior session's edit was abandoned due to interruption or oversight; whether similar incomplete edits exist in other files.

**Resolution status:** RESOLVED — both files fixed, code rebuilt green, verify_summary.txt regenerated with correct tier data and relative path.

---

## OC-ORG-32 — Target 6 held-out validation deferred (#1 Omitted Data)

**Scene:** TruthEngine confidence tier calibration — Target 6 acceptance criterion: "Validate calibration on held-out data"

**Claim made (quoted):** Target 6 fix step 3: "Validate calibration on held-out data"

**Evidence available but unweighed:** The FEVER evaluation uses the same 60 claims for both development and testing (OC-ORG-21). There is no held-out split. The tier calibration results (HIGH 100%, MEDIUM 35.7%, LOW 0%) are measured on the dev set, which is also the test set. The calibration cannot be validated on held-out data because no held-out data exists.

**Outpoint:** #1 Omitted Data — no held-out evaluation set exists for validating confidence tier calibration. All tier accuracy stats are measured on the same 60 claims used for development.

**Correction:** Create a held-out split (hundreds of claims, new seed) and validate tier calibration on it (Target 10 of program_sonnet_critique_20261214.md — Baseline comparison experiment).

**Detector label:** Omitted Data — held-out test set absent; detectable by checking whether any eval claims are reserved for held-out testing.

**KU if partial:** How many claims to reserve; what seed to use; how to ensure the held-out split is representative; whether the tier calibration would hold on unseen data.

**Resolution status:** OPEN — blocked on Target 10 (held-out split creation). Tier calibration is valid on the dev set but unvalidated on held-out data.

---

## OC-ORG-33 — Buffer widening fixed the struct but left silent 23-char cuts in the callers (#1 Omitted Data)

**Scene:** `src/truth_verify.c` claim participant and `src/truth_engine.c` locals — state of the working tree before the 2026-12-31 Target 7 session.

**Claim made (quoted):** OC-045 comment in `src/truth_verify.c`: "never truncate silently. The old \"%.23s\" against char[24] cut the 24-char relation CalledForNonInterference to 23..." — written as if the truncation class was handled.

**Evidence available but unweighed:** `TruthClaim`/`TruthFinding` fields were widened to `char[4][64]`, but `snprintf(claim.args[0], sizeof(claim.args[0]), "%.23s", arg1)` and the matching `arg2` line still cut every claim entity name to 23 chars. `src/truth_engine.c` still had 64 locals sized `[24]` (fact/prov entity copies, timeline ids, mention lists) and hard-coded `snprintf(..., 24, ...)` calls. `audit_assumed_difference` / `audit_assumed_identities` kept `args[4*24]` offsets after `add_finding` moved to 64-byte strides.

**Outpoint:** #1 Omitted Data — the fix covered the declaration but omitted the data path (caller formats and locals). Re-derivable by comparing `"%.23s"` with `sizeof(claim.args[0])` = 64.

**Correction:** Removed the `%.23s` cuts (full copy, plus a WARN above 63 chars); widened all entity-name buffers and `snprintf` sizes to 64 (word-token arrays stay 24). Receipt: FEVER claim 126963 gains a genuine "Assumed Differences Not Different" finding (long mention surfaces), verdicts unchanged, engine tests 340/340.

**Detector label:** Omitted Data — a fixed-width truncation in a data path whose declared storage was widened; detectable by finding `%.Ns` formats or literal sizes that disagree with `sizeof(dest)`.

**KU if partial:** none.

**Resolution status:** RESOLVED 2026-12-31 (Target 7, working tree uncommitted pending user review).

---

## OC-ORG-34 — Target 9 acceptance criterion written against a superseded baseline (#11 Contrary Facts)

**Scene:** `docs/memory/program_sonnet_critique_20261214.md` Target 9 (accepted 2026-12-14) and current-state docs citing FEVER stats.

**Claim made (quoted):** Target 9 Acceptance: "All docs cite 340/340 engine tests and 58/60 FEVER accuracy; synonymy layer description is consistent." Root cause: "FEVER stats (59/60 vs 58/60)".

**Evidence available but unweighed:** Targets 1 and 4 of the same program replaced label-aware extraction with blind extraction and re-verified FEVER at 23/60 (38.33%). `evals/truth/fever/verify_summary.txt` (run 2026-12-31) reports `claims: 60  correct: 23  accuracy: 0.3833`. Current-state docs still cited 58/60 as current (AGENTS.md, evals/truth/fever/AGENTS.md, docs/TruthEngine_Pipelines.md, docs/memory/CURRENT_STATUS.md), docs cited sem_synonymy as 1871 terms while `bin_sem_synonymy_test.exe` reports 202 terms, and Pipelines described E2 relation similarity as lexical only.

**Outpoint:** #11 Contrary Facts — the acceptance criterion named a stale number (58/60) that contradicted the program's own newer receipt (23/60).

**Correction:** Target 9 set current-state docs to 340/340 engine tests, 0 failures / 202 terms sem_synonymy, and FEVER 23/60 (blind extraction); 58/60 is kept only as a dated superseded label-aware baseline, and historical eval reports are left as dated records. Synonymy description aligned to `max(bigram-Dice, learned SemSynonymy)`.

**Detector label:** Contrary Facts — a current-state claim that disagrees with a newer receipt in the same repo; detectable by comparing stated stats against the latest summary output.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 (Target 9).

---

## OC-ORG-35 — Target 10 asked for a held-out symbolic score with no held-out extracted records to score (#1 Omitted Data)

**Scene:** `docs/memory/program_sonnet_critique_20261214.md` Target 10 acceptance and fix list, written 2026-12-14.

**Claim made (quoted):** Target 10 Fix: "Compare symbolic engine vs baseline on the same extracted records" and "Score baseline on a held-out FEVER split (hundreds of claims, new seed)"; Acceptance: "Baseline results documented; symbolic engine results compared against baseline".

**Evidence available but unweighed:** `evals/truth/fever/extracted_claims.json` holds 60 claims only — the dev subset. Extraction is manual/LLM (OC-027/OC-ORG-29); no extraction backend exists for new claims. So a held-out split can score a raw-text baseline, but there are no extracted records on which to run the symbolic engine for held-out claims. The acceptance wording implies both systems get a held-out comparison; the artifacts support that comparison only on the 60 dev claims.

**Outpoint:** #1 Omitted Data — the data the acceptance requires (held-out extracted records) does not exist; the criterion did not account for the extraction dependency.

**Correction:** Target 10 compares baseline vs symbolic on the same 60 dev claims and same blind evidence (dev60), and scores the baseline alone on a 512-claim held-out split (seed 20270101). The symbolic held-out score is reported as "not yet producible" pending an extraction backend (OC-ORG-29), not as a gap in the baseline experiment. Report: `docs/memory/eval_target10_baseline_20270101.md`.

**Detector label:** Omitted Data — an acceptance target whose required input artifact does not exist in the repo; detectable by checking every named comparison against available extracted records.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 (Target 10, limitation documented).

---

## OC-ORG-36 — Target 11 acceptance allowed cutting detectors; user directive forbids cutting (#11 Contrary Facts)

**Scene:** `docs/memory/program_sonnet_critique_20261214.md` Target 11 (written 2026-12-14) and the user directive of 2027-01-01.

**Claim made (quoted):** Target 11 Fix: "Cut or park detectors that add nothing on real data"; Acceptance: "detectors with zero contribution documented as parked or cut".

**Evidence available but unweighed:** The user stated on 2027-01-01: all detectors are necessary in the final vision; none may be cut; detectors that do not contribute now are parked, because the "how" of detection can be developed later. Cutting contradicts that directive and the standing rule ("not yet producible", not "impossible").

**Outpoint:** #11 Contrary Facts — the acceptance text contradicted the user's durable directive on detector handling.

**Correction:** Target 11 acceptance amended to "parked, not cut". 9 of 14 outpoints measured as 0 findings on FEVER + HalluMix are documented as parked, each with reason and path to contribute later. All stay compiled and enabled. Report: `docs/memory/eval_target11_detectors_20270101.md`.

**Detector label:** Contrary Facts — a program acceptance rule that disagrees with a later user directive; detectable by comparing acceptance wording against recorded user preferences.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 (Target 11).

---

## OC-ORG-37 — Target 12 named an LLM baseline with no LLM backend in the project (#1 Omitted Data)

**Scene:** `docs/memory/program_sonnet_critique_20261214.md` Target 12 (written 2026-12-14) and the project environment on 2027-01-01.

**Claim made (quoted):** Target 12 Fix: "Define baseline: LLM verdict on raw evidence text (no symbolic layer)"; Acceptance: "Clear statement of what symbolic layer adds beyond LLM baseline; quantified added value (precision/recall delta)".

**Evidence available but unweighed:** The project has no LLM backend (no API keys, no ollama models, no local instruct model cached before this session), and the extraction LLM is absent too (OC-ORG-29). The acceptance text did not record which LLM would produce the baseline or that none was available.

**Outpoint:** #1 Omitted Data — the required baseline artifact (an LLM verdict run) did not exist and had no provider in the project.

**Correction:** Defined the baseline explicitly: off-the-shelf `Qwen/Qwen2.5-0.5B-Instruct` (downloaded to the local HF cache) on raw evidence text, plus the Target 10 NLI baseline as a second raw-evidence reference. Scored on dev60; limitation documented (small 0.5B model is a weak stand-in; a larger LLM would likely score higher). Report: `docs/memory/eval_target12_complementary_20270101.md`.

**Detector label:** Omitted Data — an acceptance target whose required input/provider does not exist in the repo; detectable by checking every named baseline against available backends.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 (Target 12, limitation documented).

---

## OC-ORG-38 — Relation schema still fuses words after Target 13 (#1 Omitted Data)

**Scene:** `tools/truth_ingest.py` (`split_relation`), `evals/truth/fever/manifest.tsv`.

**Claim made (quoted):** `docs/memory/program_sonnet_critique_20261214.md` Target 13 Acceptance: "Relation names are single words; prepositions/modifiers carried in separate field; \"BornIn\" and \"BornAt\" both map to relation=\"Born\" with different modifiers."

**Evidence available but unweighed:** Manifest after Target 13 emit: 60 rows, 52 distinct `rel` keys, 24 fused CamelCase keys (`IsActress`, `IsGhibliFilm`, `IsAmericanMusician`, `WasTapDancer`, `AreFormerChildArtists`, `StudentNumber`, `DirectorialDebut`, `PromotesInformation`, ...). 36 rows carry a modifier; 5 modifier strings contain several words (`at school`, `in month`, `with altering`, `on television show in`, `on for`). `split_relation` splits only at the first token found in `PREPOSITION_TOKENS`; names with no preposition stay whole.

**Outpoint:** #1 Omitted Data — the acceptance says single words, but the artifact still holds fused compounds and multi-word modifier strings. The word-level structure is missing from the design and the schema.

**Correction:** Applied — word-level program Targets 1–7 built the atom sample, lexicon, schema, extraction contract, C matcher, evidence-atom pipeline, and re-baseline; the 2027-01-01 full conversion annotated the remaining 48 claims through the Target 4 ATOMS template (`evals/truth/words_sample/template_48_filled.txt` → `claims_remaining48.json`). `evals/truth/fever/manifest_words.tsv` now has 60/60 atom rows, 49 distinct relation keys, 0 fused relation keys, and 0 multi-word modifiers.

**Catch:** An acceptance that says "single word" must be checked by counting multi-word names in the output file, not by checking one example pair (`BornIn`/`BornAt`).

**Detector label:** Omitted Data — a schema field whose value contains several words or a CamelCase compound where the contract says one word; detectable by counting capital transitions and whitespace in `rel` and `modifier` columns.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 — all 60 FEVER claims are atom rows with single-word predicates; claim-word statistic 0 fused / 0 multi-word (report `docs/memory/eval_target15_words_full_20270101.md`).

---

## OC-ORG-39 — Ideal Scene had no point for word-level claim representation (#1 Omitted Data)

**Scene:** `docs/memory/Ideal_Scene.md`, 12-point version before 2027-01-01.

**Claim made (quoted):** `docs/memory/Ideal_Scene.md`: "This document holds the Ideal Scene for the TruthEngine project itself — what the project should look like as a self-auditing structural truth auditor. It is referenced by every Data Series self-evaluation ... so that evaluations measure against a stable north star rather than re-deriving the Ideal Scene each time."

**Evidence available but unweighed:** The 12 points covered detectors, corpus, directories, stats, time metadata, conventions, harness, DS 31, skill map, and root cleanliness. None addressed the form of a claim, the predicate, the arguments, or the interpretation triple. So evaluations before 2027-01-01 could not see fused claim identifiers as a departure. The user supplied the missing scene on 2027-01-01.

**Outpoint:** #1 Omitted Data — a whole part of the scene (DS 10: "The biggest omitted data is the whole scene") was absent from the north star.

**Correction:** Added point 13 (word-level predicate-calculus claim structure) and the claim-word statistic to `docs/memory/Ideal_Scene.md`. This evaluation uses the 13-point version.

**Catch:** When a requirement has no line in the Ideal Scene, add the line before programming; otherwise the departure is invisible.

**Detector label:** Omitted Data — an evaluation criterion that cannot be found in the Ideal Scene document.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01.

---

## OC-ORG-40 — Rewrite targets were proposed before a Data Series evaluation (#2 Altered Sequence)

**Scene:** Conversation 2027-01-01 before this evaluation; assistant reply that listed six predicate-calculus targets.

**Claim made (quoted):** Assistant reply: "So: agree with the ideal scene, and I would program it as the next target set, with the small hand-annotated proof step first." User reply: "I am not certain I fully agree with your set of targets yet. We will need to do a full Data Series evaluation per your skills."

**Evidence available but unweighed:** The project pattern (Skill 7 / DS 24) is: evaluate → situation → why → program targets. The six targets came from design reasoning only, with no data analysis, no situation statement, and no Why. Target 1 of that reply also was not labelled as production.

**Outpoint:** #2 Altered Sequence — program targets were offered before the evaluation steps.

**Correction:** This evaluation ran first. The new program targets are derived from it and marked PROPOSED.

**Catch:** A target list given in chat is a draft, not a program, until a written evaluation supports it.

**Detector label:** Altered Sequence — program document created before the evaluation document it cites.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01.

---

## OC-ORG-41 — Completed Sonnet critique program not closed with DS 31 and not archived (#1 Omitted Data)

**Scene:** `docs/memory/program_sonnet_critique_20261214.md`, `docs/memory/CURRENT_STATUS.md`.

**Claim made (quoted):** `docs/memory/CURRENT_STATUS.md`: "Next step: run the DS 31 closeout and archive the Sonnet critique program per DS 31 when you choose"; the program file has a section "DS 31 Four Final Targets" with no result.

**Evidence available but unweighed:** All 13 targets carry COMPLETE results. The Four Final Targets (DS 31) were not applied to the program as a whole. The file still sits in `docs/memory/`, not `archive/programs/`.

**Outpoint:** #1 Omitted Data — the closing steps required by the project's own skill (DS 31) are missing for a completed program.

**Correction:** Program Target 7 (`docs/memory/program_predicate_calculus_claims_20270101.md`) applied the DS 31 Four Final Targets to the program, recorded the result in the program file, and archived it to `archive/programs/program_sonnet_critique_20261214.md` (2027-01-01).

**Catch:** "PRODUCTION TARGETS COMPLETE" is not "program closed"; check for a DS 31 result line and archive entry.

**Detector label:** Omitted Data — a completed program document with no DS 31 final-target result and no archive copy.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 — DS 31 result recorded in the program, program archived under `archive/programs/`, and `CURRENT_STATUS.md` updated (program Target 7).

---

## OC-ORG-42 — Ideal Scene point 13 defined pi incompletely, without arity or entity-only evaluation (#1 Omitted Data)

**Scene:** `docs/memory/Ideal_Scene.md` point 13 and `docs/memory/program_predicate_calculus_claims_20270101.md` Basis (2027-01-01, before user review).

**Claim made (quoted):** Ideal Scene point 13: "`pi` is the truth of each predicate on domain entities"; program Basis: "`pi` is the truth of each predicate on entities."

**Evidence available but unweighed:** The predicate-calculus lecture supplied by the user on 2027-01-01 defines `pi` as: "For every n-ary predicate symbol P, pi assigns a truth function (or equivalently a relation) over the domain: pi(P): D^n -> {true, false} (or pi(P) is a subset of D^n). Arity must match... 0-ary predicates... Important: pi evaluates on domain individuals, not on the constant symbols themselves." and "pi is the actual relational truth in the world (or the output of a perceptual system)." The wording in the docs reads like one truth value per predicate per entity and omits the tuple relation, the arity rule, the entity-only evaluation rule, and the world-side (or perceptual) source. It also said `phi` maps only constants, while predicate words (`noisy`, `left_of`) also need a lexical mapping to a predicate symbol (the lecture writes them directly as predicate symbols).

**Outpoint:** #1 Omitted Data — the definition of `pi` omits the relation on `D^n`, the arity rule, the entity-only evaluation rule, and the "world truth or perceptual output" note.

**Correction:** Point 13 and the program Basis rewritten to the lecture definition; `phi` now also covers the word-to-predicate-symbol mapping and arity; the multi-word relation example (`left_of` becomes `Left(x, y)` with slot `of`) recorded.

**Catch:** A definition of `pi` must state the arity `n`, the tuple domain `D^n`, and that evaluation is on entities, not on symbols. Check any interpretation-triple definition against the lecture line by line before writing targets.

**Detector label:** Omitted Data — an interpretation-triple definition without the arity and tuple form; detectable by comparing the doc's `pi` sentence with the lecture's predicate-mapping statement.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01.

---

## OC-ORG-43 — Tense was named but had no handling, and former was a bare unary predicate (#1 Omitted Data)

**Scene:** `docs/memory/Ideal_Scene.md` point 13 and `docs/memory/program_predicate_calculus_claims_20270101.md` Basis (2027-01-01, before user review).

**Claim made (quoted):** Ideal Scene point 13: "The words `is`, `are`, `was` are copula and tense, not relation names"; program Basis: "`is` / `are` / `was` are copula and tense, not relation names. `former` is a unary modifier (`Former(x)`)."

**Evidence available but unweighed:** The user asked on 2027-01-01 what a copula is and how copula and tense are handled, noting that tense gives temporal data. The docs named copula and tense as "not relation names" but gave no handling rule. A tense word with no rule would be dropped or fused into the predicate name, and `Former(x)` loses the "not now" part of "formerly". The KB already stores time as entities `T00..Tnn` on a total order and per-record time as `ProvTime`, with `Before` and `ExpectedWindow`; the claim atom had no time slot.

**Outpoint:** #1 Omitted Data — the tense half of the clause had no rule or data path; the temporal meaning of `former` was under-specified.

**Correction:** Copula adds no predicate (the content word gives the predicate). Tense fills a named `time` slot on time-varying predicates; time points are entities in `D`. The verifier compares the claim time with the fact record time (`ProvTime`) through `Before`/`ExpectedWindow`, with named declines `time absent` and `time conflict` and UNKNOWN for missing time. `former` is a time condition, not a bare unary predicate. Point 13 and program Basis, Targets 1, 3, 5 updated.

**Catch:** When a sentence says a word class is "not a relation name", name where its meaning goes and where the data lives. A temporal word is not a plain modifier.

**Detector label:** Omitted Data — a word class named as special with no rule or schema field; detectable by asking where each named word class is stored.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01.

---

**End of corpus — 53 outpoint cases captured (OC-ME-001 through OC-ME-013, OC-ORG-01 through OC-ORG-43). All cases are re-derivable: each cites a specific quoted claim, specific evidence of absence, and a specific correction path.**


---

## OC-ORG-44 — Program Target 1 cited stale pre-Target-13 fused family names (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/program_predicate_calculus_claims_20270101.md` Target 1 vs `evals/truth/fever/manifest.tsv`

**Claim made (quoted):** Program Target 1: "Pick 12 claims from the 60 FEVER claims. Cover each family: a preposition relation (`CompetesInConference`, `StudiedAtSchool`, `BornInMonth`), a copula/property name (`IsFilm`, `IsActress`), an `AreFormer...` name (`AreFormerActresses`), a `Was...` name (`WasTapDancer`), a non-sentence relation (`StudentNumber`, `HasSpeakers`), and a plain verb relation."

**Evidence available but unweighed:** `evals/truth/fever/manifest.tsv` (post-Target-13, `aed9c5a`) has no `CompetesInConference`, `StudiedAtSchool`, `BornInMonth`, `IsFilm`, or `AreFormerActresses` rows. The current keys are `Competes`+modifier `in` (32958), `Studied`+`at school` (179029), `Born`+`in month` (90589), `IsActress` (54164), `IsFilmActor` (53320), `AreFormerChildArtists` (212317), `WasTapDancer` (43608), `StudentNumber` (100038), `HasSpeakers`+`in` (72578). The program text was written from the pre-Target-13 evaluation and was not refreshed when Target 13 split relations.

**Outpoint:** #11 Contrary Facts — the approved program's family names disagree with the manifest the program tells the agent to sample from. Also #1 Omitted Data — the named family rows are absent.

**Correction:** Target 1 sample uses the current manifest rows for each named family and records the mapping in `docs/memory/eval_words_sample_20270101.md`. Program Target 1 acceptance note now records the current rows and cites this case.

**Catch:** When a program names concrete manifest keys, re-check the keys against `manifest.tsv` at target start; a schema change between program approval and target start can stale the names.

**Detector label:** Contrary Facts — a program/doc cites relation keys absent from the current manifest; detectable by scanning cited keys against `manifest.tsv`.

**KU if partial:** None — manifest keys verified directly.

**Resolution status:** RESOLVED — sample uses current manifest rows; program acceptance note updated.

---

## OC-ORG-45 — Proposed TL lexicon shape used numeric fact arguments the TL parser rejects (#1 Omitted Data / #10 Wrong Source risk) — RESOLVED

**Scene:** `docs/memory/program_predicate_calculus_claims_20270101.md` proposed TL shape vs `include/tl_lang.h` parser.

**Claim made (quoted):** Program proposed shape: "`LexFrame(ACTRESS, 1, person, time).`" and "`LexSlot(LOVES, 1, SUBJECT).`"

**Evidence available but unweighed:** `include/tl_lang.h` `parse_arg()` accepts only `TL_TOK_IDENT` for fact arguments; a `TL_TOK_NUMBER` argument yields a NULL arg name and `tl_kb_load()` fails with "fact ... has an empty argument". A lexicon written with numeric arity or slot position would not load through the existing TL parser without a parser change (which Target 2 forbids: no new dependency, use the existing parser).

**Outpoint:** #1 Omitted Data — the proposed data shape omitted the parser's identifier-only argument rule, so it could not be realized as written. #10 Wrong Source risk — the program text would send a new session to write a file that fails to load.

**Correction:** Target 2 writes numeric values as identifier tokens: arity `A1`..`A4`, slot position `P1`..`P4`, time flag `TIME`/`TIMELESS`; `truth_lexicon_lookup()` parses these tokens. The program reference section is annotated with the parser-compatible form.

**Catch:** Before proposing a TL data shape, check the parser's accepted argument kinds; a fact argument must be an identifier, not a number or string.

**Detector label:** Omitted Data — a proposed TL data shape not accepted by the existing TL parser; detectable by parsing the sample shape with `tl_parse` + `tl_kb_load`.

**KU if partial:** None — verified by the failing parse before the token change and the passing load after it.

**Resolution status:** RESOLVED 2027-01-01 — `resources/data/lexicon.tl` loads with the existing TL parser; Target 2 test passes.

---

## OC-ORG-46 — Fresh-eyes simplification silently removed accepted atom input forms (#1 Omitted Data) — RESOLVED

**Scene:** `tools/truth_ingest.py` atom helpers after the Target 3 simplification pass vs the pre-simplification code.

**Claim made (quoted):** The simplified `parse_atom_slots` / `parse_atom_mods` accepted only the canonical semicolon string; `normalize_atom_predicate` rejected non-identifier characters instead of normalizing them; `normalize_atom_constant` lost `allow_absent`. The simplification report said no functionality changed.

**Evidence available but unweighed:** Earlier code accepted `slots` as a mapping or list/tuple of strings, `mods` as a list/tuple of strings, `allow_absent=True` for absent constants, and normalized predicate punctuation to `_`. The canonical sample and manifest used only string forms, so the existing checks did not reveal the removed input paths.

**Outpoint:** #1 Omitted Data — the simplified code dropped accepted input forms and the report did not record the change; the removed arg2 fallback had also been a latent bug (`labels[1]` instead of `slots[1][1]`).

**Correction:** Restored mapping/list `slots`/`mods` inputs, `allow_absent`, and predicate punctuation normalization; kept the corrected arg2 fallback; added input-form checks and documented the compatibility in `tools/AGENTS.md` and design §4.1b.

**Catch:** Before simplifying validation helpers, compare the old accepted input domains and call sites; test every previously accepted shape, not only the canonical fixture.

**Detector label:** Omitted Data — a simplification removes an accepted input form or parameter without a compatibility check; detectable by diffing old and new helper signatures and running old fixtures.

**KU if partial:** None — old helper behavior recovered from session history; all forms tested.

**Resolution status:** RESOLVED 2027-01-01 — structured input forms and `allow_absent` restored; sample manifest unchanged.

---

## OC-ORG-47 — Homonym sense handling was only a two-word example, not a general mechanism (#1 Omitted Data / #7 Assumed Similarities) — RESOLVED

**Scene:** `evals/truth/atom_template/homonym_example_filled.txt`, `tools/truth_extract_validate.py`, and `resources/data/lexicon.tl` after Target 4.

**Claim made (quoted):** The Target 4 report said "added worked homonym example for `minute` and `read`" and pointed to senses `SENSE_MINUTE_01/02`, `SENSE_READ_01/02`. The validator accepted any identifier in `SENSE`; it did not check that a sense belonged to the atom's word, that multiple meanings for one spelling needed a choice, or that sense ids were unique. Only the two example words appeared in the lexicon.

**Evidence available but unweighed:** The user asked for a mechanism for any set of words where the same spelling has more than one meaning. The template had a free-form `SENSE` field but no declaration section and no sense checks, so the example did not prove general handling; another word with two meanings could reuse one sense id, use an undeclared sense, or omit the sense entirely.

**Outpoint:** #1 Omitted Data — the general sense registry and its validation checks were missing; #7 Assumed Similarities — the two example words were treated as if they demonstrated homonym handling for every word.

**Correction:** Added optional `SENSES` rows `WORD | SENSE_ID | GLOSS` to the template and validator (`parse_sense_entry` in `tools/truth_ingest.py`). Any word can declare several meanings. With SENSES present, an atom sense must resolve to a declared sense whose word matches PRED; a word with several declared senses must choose one; unknown, wrong-word, and duplicate sense ids are rejected. Homonym example updated; tests now also cover arbitrary `bank`/`spring` senses.

**Catch:** When a requirement is given with an example, build the general rule and use the example as one test case. Check that validation would reject the same defect on words not named by the example.

**Detector label:** Omitted Data — a fixed example file is the only evidence for a general requirement; detectable by testing the rule on fresh words drawn outside the example.

**KU if partial:** None — arbitrary-word test cases pass and prove the mechanism is not tied to minute/read.

**Resolution status:** RESOLVED 2027-01-01 — template SENSES mechanism implemented; `tools/test_atom_inputs.py` 14/14; homonym example regenerated.

---

## OC-ORG-48 — Valid time-entity tokens like `T02` flagged as fused CamelCase names (#1 Omitted Data / #10 Wrong Source risk) — RESOLVED

**Scene:** `tools/truth_ingest.py` `_CAMEL_RE` / `is_fused_camel` and the Target 5 C atom matcher `atom_is_fused` during the time-slot tests.

**Claim made (quoted):** The fused-name rule rejects names such as `IsActress` and `BornIn`. Its tokenizer treated a letter run followed by digits as two CamelCase tokens.

**Evidence available but unweighed:** `T02` (a time-entity identifier used by the KB convention `T00..Tnn`) tokenized as `['T', '02']` in Python and counted as two humps in the C copy, so a valid claim time value or entity constant could be rejected as a fused name. The existing fused-name tests used only `IsActress` and `BornIn`, so they did not expose the false positive.

**Outpoint:** #1 Omitted Data — the rule did not separate letter humps from numeric suffixes; #10 Wrong Source risk — valid time values would be refused or misread during Target 5 matching.

**Correction:** `_CAMEL_RE` no longer treats a digit lookahead as a separate word boundary; `atom_is_fused` skips digit runs without adding a hump. `T02`/`W1` are accepted; `WasTapDancer`, `IsActress`, and `BornIn` stay rejected. Engine time-window tests now use `T01`/`T02` and pass.

**Catch:** When a name rule is written from examples, test it on the project's identifier vocabulary (`T00`, `E00`, `W1`) as well as the failing examples.

**Detector label:** Contrary Facts — a valid identifier in the declared vocabulary is rejected by a heuristic name check; detectable by running the check over the identifier tokens the parsers actually emit.

**KU if partial:** None — verified with Python and C tests.

**Resolution status:** RESOLVED 2027-01-01 — fused-name check fixed in Python and C; engine tests 370/370.

---

## OC-ORG-49 — Current-status table still showed old engine/outpoint counts and pre-run HalluMix text (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/CURRENT_STATUS.md` during the Target 6 closeout on 2027-01-01.

**Claim made (quoted):** The status doc is the single source of truth for current stats; its "What's Complete" table reported `engine 340/340` and `53 cases (OC-ME-001–013, OC-ORG-01–43)`, and the current-stats block said the HalluMix receipt was generated before Target 3 with 1871 terms.

**Evidence available but unweighed:** `bin_truth_engine_test.exe` reported 370/370; the outpoint corpus already held OC-ORG-44 through OC-ORG-48 (and OC-ORG-49 after this case); the HalluMix receipt was freshly re-run on 2027-01-01 with 202 terms and still 11/12. The stale lines were not updated when Targets 4–5 closed out.

**Outpoint:** #11 Contrary Facts — current stats contradicted the binary and the corpus; #1 Omitted Data — the updated counts and fresh-run note were missing from the status table.

**Correction:** Updated the status block and table to engine 370/370, fresh HalluMix 11/12, program Targets 1-6 COMPLETE, and corpus range OC-ME-001–013 plus OC-ORG-01–49. The report for Target 6 records the fresh runs.

**Catch:** When a target changes a current count, update every current-state line in the status doc, not only the top summary. Date-stamped historical log rows stay as receipts.

**Detector label:** Contrary Facts — a current-state document disagrees with the verified binary output or corpus; detectable by comparing the status doc's current lines against `bin_truth_engine_test.exe` and the corpus headings.

**KU if partial:** None — the current lines now match the verified sources; `doc_check.py` passes.

**Resolution status:** RESOLVED 2027-01-01 — `CURRENT_STATUS.md` current lines updated; Target 6 report added.

---

## OC-ORG-50 — Outpoint corpus count lines were still stale after the OC-ORG-49 fix (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/CURRENT_STATUS.md` during the evidence-KB conversion plan on 2027-01-01, after OC-ORG-49 had been marked RESOLVED.

**Claim made (quoted):** The status doc is the single source of truth for current stats; it said `**Outpoint corpus:** 55 cases (OC-ME-001–013, OC-ORG-01–45)` in the summary block and `55 re-derivable outpoint cases` in the document table, while the What's Complete table listed `OC-ORG-01–49`.

**Evidence available but unweighed:** `grep -c '^## OC-' docs/memory/outpoint_exemplars.md` returned 62 headings (13 OC-ME + 49 OC-ORG); OC-ORG-46 through OC-ORG-49 exist as separate headings. The OC-ORG-49 correction changed the table range but not the count lines in the summary block or the document table.

**Outpoint:** #11 Contrary Facts — the same status doc gave two different corpus ranges and counts; #1 Omitted Data — the count lines were not updated with the new cases.

**Correction:** Set the count lines to the heading count (63 cases after this case: OC-ME-001–013 plus OC-ORG-01–50) in the summary block, the What's Complete table, and the document table.

**Catch:** Count the case headings when you update a corpus range; do not update only one of the lines that states the count.

**Detector label:** Contrary Facts — a current-state document disagrees with the corpus heading count; detectable by comparing the stated count with `grep -c '^## OC-' docs/memory/outpoint_exemplars.md`.

**KU if partial:** None — the count lines now match the heading count; `doc_check.py` passes.

**Resolution status:** RESOLVED 2027-01-01 — `CURRENT_STATUS.md` count lines updated to 63 cases through OC-ORG-50.

---

## OC-ORG-51 — Evidence-KB plan described post-processing generated `.tl` files instead of regenerating through the emit pipeline (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/plan_fever_evidence_atom_20270101.md` Phase 1, first draft on 2027-01-01.

**Claim made (quoted):** The plan said to add an explicit mapping table in `tools/truth_fever.py` and "Emit converted KBs to `evals/truth/fever/kb_words/claim_<id>.tl`, using the existing emitter conventions ... Rename `ProvRel` to the new key (C3). Drop the old relation (C4)."

**Evidence available but unweighed:** Every KB header says "Do not edit by hand; regenerate." `docs/TruthEngine_Pipelines.md` Pipeline 4 stages 4-5 says extraction writes `extracted_claims.json` and `truth_fever.py emit` calls shared `emit_tl` to write the KBs. `docs/TruthEngine_Design.md` §4 says the generator mints IDs so nothing is hand-written. `truth_ingest.validate_records()` + `emit_tl()` derive `ProvRel` from `rec["rel"]`, so a hand-rename step is not part of the pipeline.

**Outpoint:** #11 Contrary Facts — the plan conflicted with the KB-header and pipeline contracts; #1 Omitted Data — the plan omitted the extraction-artifact and emitter stages and proposed editing generated output.

**Correction:** Plan Phase 1 now extends the extraction records in `extracted_claims.json` and `truth_fever.py emit` (using shared atom validation and new output options), then regenerates `kb_words/`. Added the standing rule "Generated KBs are never hand-edited" to root `AGENTS.md`, `tools/AGENTS.md`, and `evals/truth/fever/AGENTS.md`.

**Catch:** When planning a KB change, name the Layer 3 source artifact and the emitter first; never describe post-processing of generated `.tl` text.

**Detector label:** Contrary Facts — a plan or doc conflicts with the "do not edit by hand; regenerate" KB contract and the documented pipeline stages; detectable by checking whether the plan names an input artifact and an emit command.

**KU if partial:** None — plan and operating contracts updated; no KB was edited.

**Resolution status:** RESOLVED 2027-01-01 — plan corrected to the emit pipeline; pipeline rule added to root, tools, and FEVER AGENTS.md contracts.

---

## OC-ORG-52 — Evidence-atom plan assumed the emitter, validators, and matcher already meshed (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/plan_fever_evidence_atom_20270101.md` Phase 1 on 2027-01-01, before the fresh-eyes review.

**Claim made (quoted):** The plan said to extend `truth_fever.py emit` to map atom fields "the same way the Target 4 template validator does: relation key from `pred` plus the first non-core slot label, args from the slot values in frame order" and expected at most 3 of 12 rows to decide from Phase 1, while scoped only to FEVER.

**Evidence available but unweighed:** `tools/truth_extract_validate.py` maps slots in written order, not lexicon frame order, and `validate_atom_record` never checks frame slot labels or order. `tools/truth_ingest.validate_records` rejects more than 2 args, and `emit_tl` emits only `ProvArg1`/`ProvArg2`, so `Have` (A4, 3 non-time slots) cannot be emitted. `emit_tl` emits no `MentionText` for time tokens, so claim time `december` cannot match minted `T00`. `load_json`/`validate_records` reject atom-only records. No HalluMix predicate word has a lexicon frame, so converting HalluMix to atom claims would decline `unknown word` for all 12. Time values and evidence records have different syntax needs.

**Outpoint:** #11 Contrary Facts — the plan described a working shared path that the code does not provide; #1 Omitted Data — the plan omitted the shared mapper/validator gaps, HalluMix, and general ingestion.

**Correction:** Rewrote the plan as a cross-pipeline plan (FEVER, HalluMix, direct CSV/JSON, template ATOMS) with an explicit audit of gaps G1–G10, a shared mapper/validator phase, time `MentionText`, high-arity gate, HalluMix no-regression rule, and updated phases/acceptance.

**Catch:** Before planning a KB conversion, test the whole chain (source artifact → validator → emitter → matcher) on each affected pipeline and check arity, slot order, and time representation.

**Detector label:** Contrary Facts — a plan claims the pipeline supports a shape that the validator/emitter code rejects or fails to emit; detectable by running one atom record through `validate_records` and `emit_tl` and reading `truth_atom_match`.

**KU if partial:** None — plan rewritten; no code or KB changed.

**Resolution status:** RESOLVED 2027-01-01 — plan rewritten for all pipelines with shared validator/emitter gaps named.

---

## OC-ORG-53 — Atom evidence `time` collided with the legacy record `time` field (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `evals/truth/fever/extracted_claims.json` Phase 1 atom evidence edit on 2027-01-01.

**Claim made (quoted):** The plan's evidence atom record example put `time` at the top level of an evidence record (`"pred", "arity", "slots", "time", "mods"`), and Phase 1 said legacy `kb/` and receipts stay untouched.

**Evidence available but unweighed:** A FEVER evidence record already has a `time` field for its legacy record time. Adding atom evidence flat would overwrite it (null → `past`), so the default legacy emit began to mint a T-id and emit `IsActress(E00, T00)`. The byte-identical legacy check failed on claims 54164, 179029, and 32958.

**Outpoint:** #11 Contrary Facts — the plan expected both a flat atom `time` and an unchanged legacy record time from the same key; #1 Omitted Data — the plan did not state where the two time values live.

**Correction:** Keep legacy record fields untouched; carry evidence atoms on existing legacy records in a nested `"atom": {pred, arity, slots, time, mods, sense, context}` block. Emitters read the nested block only with `--atom-evidence`; flat atom fields stay for atom-only records (direct CSV/JSON, template ATOMS). Legacy `kb/` regenerates byte-identical again.

**Catch:** Before adding a new field to an existing source artifact, check whether the artifact already uses that key for another meaning, and run the legacy byte-identical check before measuring the new output.

**Detector label:** Contrary Facts — a schema extension reuses an existing source key with a different meaning and changes legacy output; detectable by diffing legacy regeneration before and after the source edit.

**KU if partial:** None — source artifact, emitters, plan, and AGENTS docs updated.

**Resolution status:** RESOLVED 2027-01-01 — nested `atom` block used; legacy `kb/` byte-identical; atom corpus regenerated to `kb_words/`.

## OC-ORG-54 — CURRENT_STATUS "Next step" still said atom plan Phases 2–3 were pending after both phases completed (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/CURRENT_STATUS.md` "Can We Start a New Program/Checklist?" section and revision history, 2027-01-01 after the atom plan Phases 2/3 and HalluMix atom corpus were completed.

**Claim made (quoted):** "**Next step:** run program Target 7 ... Evidence-KB atom conversion plan `docs/memory/plan_fever_evidence_atom_20270101.md` has Phases 0, 1, 4, 5 implemented ... Phases 2–3 are pending (90589 `in=-`, 212317 coordination, and re-extraction for the 8 claims with no evidence fact)." The revision history also stopped at the Phases 0/1/4/5 entry (corpus 66 cases).

**Evidence available but unweighed:** `docs/memory/plan_fever_evidence_atom_20270101.md` header says "IMPLEMENTED Phases 0–5 and HalluMix atom corpus"; `verify_summary_words_kb.txt` (22/61) and `verify_summary_atoms.txt` exist; `python tools/doc_check.py` passed because it checks numbers, not status words.

**Outpoint:** #11 Contrary Facts — the status doc said work was pending that the plan file and receipts show as done; #1 Omitted Data — the status doc revision history lacked the completion entry.

**Correction:** Rewrote the "Next step" paragraph to say the atom plan is fully implemented, with its limits; added the missing revision-history entry.

**Catch:** After completing a plan phase, update the status doc in the same session. A stat checker that only compares numbers will not catch a stale "pending" sentence.

**Detector label:** Contrary Facts — a current-state doc says "pending" for work that the owning plan says "IMPLEMENTED"; detectable by matching status words against plan headers and receipt files.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 — paragraph rewritten, revision entry added.

---

## OC-ORG-55 — Current-state stats lines still showed 370/370, "14 tests", and pending targets/phases after later work (#11 Contrary Facts / #1 Omitted Data) — RESOLVED

**Scene:** `docs/memory/CURRENT_STATUS.md` and `evals/current/TruthEngine_Program.md` during program Target 8 (DS 31 personal inspection), 2027-01-01.

**Claim made (quoted):** `CURRENT_STATUS.md` "Contradictory stats resolved" row: "Current stats block above; engine 370/370, sem 202 terms, FEVER 23/60 (blind), HalluMix 11/12"; the program row said "(14 tests)" for `tools/test_atom_inputs.py`; the document table said the program had "Targets 1-4 complete" and the plan had "Phases 0/1/4/5 IMPLEMENTED, Phases 2–3 pending"; `evals/current/TruthEngine_Program.md` current-stats header said "engine tests 370/370".

**Evidence available but unweighed:** `./bin_truth_engine_test.exe` printed `372 passed, 0 failed` (run 2027-01-01); `python tools/test_atom_inputs.py` ran 22 tests OK; the program file recorded Targets 1–7 complete (Target 8 pending only); `docs/memory/plan_fever_evidence_atom_20270101.md` header says "IMPLEMENTED Phases 0–5 and HalluMix atom corpus". `python tools/doc_check.py` passed because it checks selected stats lines, not these rows.

**Outpoint:** #11 Contrary Facts — current-state documents disagreed with binary output, test output, and the owning program/plan files; #1 Omitted Data — the rows were not updated when later targets/phases completed.

**Correction:** Set engine count to 372/372 in `CURRENT_STATUS.md` and `evals/current/TruthEngine_Program.md`; updated the tests count to 22, the program status to Targets 1–8 complete/closed/archived, and the plan row to Phases 0–5 + HalluMix atom corpus implemented.

**Catch:** When a later target adds tests or completes phases, sweep every current-state row that cites the old number or status, including secondary tables in `CURRENT_STATUS.md` and the program-record header.

**Detector label:** Contrary Facts — a current-state doc row cites a count or status that differs from the binary/test output or the owning file; detectable by grepping current-state docs for old counts and status words after each target.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 — stale lines corrected; doc_check clean.

---

## OC-ORG-56 — Engine test count still 370/370 in tools/AGENTS.md and evals/truth/AGENTS.md (#11 Contrary Facts) — RESOLVED

**Scene:** `tools/AGENTS.md`, `evals/truth/AGENTS.md`, `include/AGENTS.md`, and `evals/current/AGENTS.md` Verification sections plus `docs/TruthEngine_Manifest.md` current stats and file table, 2027-01-01 after the atom work raised the engine suite to 372/372.

**Claim made (quoted):** `tools/AGENTS.md`: "`bin_truth_engine_test.exe` must pass 370/370 after tool changes that affect emitted corpora"; `evals/truth/AGENTS.md`: "`bin_truth_engine_test.exe` must pass 370/370 with no regressions"; `include/AGENTS.md`: "`bin_truth_engine_test.exe` must pass 370/370 after any header change"; `docs/TruthEngine_Manifest.md`: "engine tests 370/370" and "370/370 checks (current run 2027-01-01)"; `evals/current/AGENTS.md`: "authoritative engine test count (370/370)" and "passes 370/370".

**Evidence available but unweighed:** `./bin_truth_engine_test.exe` printed `372 passed, 0 failed` (run 2027-01-01); `docs/memory/CURRENT_STATUS.md` and `evals/current/TruthEngine_Program.md` already said 372/372; `python tools/doc_check.py` did not flag these lines.

**Outpoint:** #11 Contrary Facts — four docs cite an old engine test count that differs from the binary output and the authoritative current stats.

**Correction:** Set every cited count to 372/372 in `tools/AGENTS.md`, `evals/truth/AGENTS.md`, `include/AGENTS.md`, `docs/TruthEngine_Manifest.md`, and `evals/current/AGENTS.md`.

**Catch:** When the engine test count changes, update every AGENTS.md Verification line and current-stats line that cites it, including child docs that `doc_check.py` does not scan.

**Detector label:** Contrary Facts — a DOX verification target or current-stats line cites a count different from the binary output; detectable by scanning all docs for old `N/N` counts after the binary count changes.

**KU if partial:** none.

**Resolution status:** RESOLVED 2027-01-01 — all five files updated to 372/372; doc_check clean.

---

## OC-ORG-57 — Atom SUPPORTS demoted to UNKNOWN by claim-side Omitted Data arity mismatch (#11 Contrary Facts / #1 Omitted Data) — OPEN

**Scene:** `evals/truth/fever/kb_words/claim_54164.tl`, `claim_53320.tl`, `claim_32958.tl`, `claim_20694.tl`, `claim_37768.tl` and `verify_results_words.csv`, 2027-01-01 after the full atom evidence conversion. The atom contract says a natural fact may carry N arguments (time provenance-only) or N+1 arguments (time last), and the matcher accepts both.

**Claim made (quoted):** The plan's matching contract says the natural fact carries either N arguments or N+1 arguments. The atom verifier result for each of these five rows was SUPPORTS, but the CSV verdict is UNKNOWN with `basis=no_record_decides` and findings containing `Omitted Data` from source `the claim`.

**Evidence available but unweighed:** `claim_54164.tl` holds `Actress(E00, T00)`; the manifest row has `arg1=janet_leigh, arg2=-`. Claim-side Omitted Data builds a 1-argument pattern from those legacy columns, finds no 1-argument `Actress` fact, fires `Omitted Data` at confidence 1.0, and the findings layer sets UNKNOWN. The same arity mismatch occurs for 53320 `Actor(E00, T01)`, 32958 `Compete__in(E00, E01, T??)`, 20694 `Build__by(E00, E01, T00)`, and 37768 `Musician(E02, T01)`.

**Outpoint:** #11 Contrary Facts — the KB holds the atom tuple the claim asserts, yet a claim-side detector reports the tuple missing; #1 Omitted Data — the finding ignores the trailing time argument the emitter added.

**Correction:** Not yet applied. Path: make claim-side Omitted Data atom-aware (skip atom rows or compare atom slots/time), or emit atom evidence with `time_prov_only` when the manifest columns are non-time-only, or align the atom natural-fact arity with the claim columns. Choose one contract, add an engine test, and re-measure. No tuning to gold labels.

**Catch:** When a natural fact adds a trailing time argument, every legacy claim-side detector that reads manifest argument columns must agree on the arity.

**Detector label:** Contrary Facts — a claim-side finding says a tuple is absent while the KB holds the matching atom fact; detectable by pairing atom-match SUPPORTS rows with `basis=no_record_decides` or `Omitted Data` findings.

**KU if partial:** Path named; not fixed. All 5 atom matches are demoted, so the word manifest stays at 20/60.

**Resolution status:** OPEN 2027-01-01 — measured in `docs/memory/eval_target16_evidence_atoms_20270101.md`.

---

## OC-ORG-58 — Numeric time tokens emit no MentionText, so year claims decline time conflict (#1 Omitted Data) — OPEN

**Scene:** `tools/truth_ingest.py` `emit_tl` atom time linking and `mangle_text`; KBs `claim_25458.tl`, `claim_12691.tl`, `claim_90589.tl`; `verify_summary_words.txt`, 2027-01-01.

**Claim made (quoted):** `emit_tl` docstring: "Atom records: link each minted time to its token so a date/month claim token matches the record time through the documented rule." The plan's G5 fix says the emitter adds `MentionText(T-id, time token)` for atom records.

**Evidence available but unweighed:** `mangle_text("1970")`, `mangle_text("1968")`, `mangle_text("2002")`, and `mangle_text("1494-09-12")` all return None because TL identifiers cannot start with a digit. `claim_12691.tl` holds `Found(E00, T00)` but no `MentionText(T00, ...)`. `verify_summary_words.txt` reports `time conflict 3`; the three rows are 90589 (`december` vs ISO date), 25458 (`2002`), and 12691 (`1970`).

**Outpoint:** #1 Omitted Data — the promised time-token link is absent for numeric years and ISO dates.

**Correction:** Not yet applied. Path: emit a legal TL token (for example an N-token) for the time surface and compare it in `atom_time_compatible`, or add a raw-record-time comparison path; keep the TL parser contract and add an engine test for a year claim. No tuning to gold labels.

**Catch:** Atom tests used only word time tokens (`past`, `december`) and never a numeric year or ISO date; a token that cannot be mangled silently loses its MentionText row.

**Detector label:** Omitted Data — a timed atom record has no `MentionText` row for its minted T-id; detectable by scanning every KB atom record's time id for a matching MentionText row or a matcher raw-time path.

**KU if partial:** Numeric date linking is not yet producible through the current TL identifier rules; path named.

**Resolution status:** OPEN 2027-01-01 — measured in `docs/memory/eval_target16_evidence_atoms_20270101.md`.

---

## OC-ORG-59 — Functional-conflict atom path declines slot absent before has_conflict is used (#11 Contrary Facts / #1 Omitted Data) — OPEN

**Scene:** `src/truth_engine.c` `truth_atom_match`; claim 220296 (`Direct`, functional, `by=phillip_dantoni`) and `evals/truth/fever/kb_words/claim_220296.tl` (`Direct__by(E00, E01, T00)` with `by=peter_yates`), 2027-01-01.

**Claim made (quoted):** The matcher contract says a functional relation with the same first value and a different second value gives REFUTES; the legacy 220296 row was REFUTES on the old path.

**Evidence available but unweighed:** The atom KB holds `Direct__by(bullitt, peter_yates, T00)`; the claim row has `arg1=bullitt, arg2=phillip_dantoni, functional=1`. The exact-tuple loop skips the fact because the second value differs, so `saw_tuple` stays 0. The code checks `if (!saw_tuple) { decline slot absent; return; }` before `if (!has_pos && !has_neg && !has_conflict)`. The functional-conflict loop did set `has_conflict`, but the earlier gate returns first. `verify_results_words.csv` shows 220296 UNKNOWN `structural_absent`.

**Outpoint:** #11 Contrary Facts — the KB holds a different value for the functional predicate but the matcher declines; #1 Omitted Data — the conflict branch is unreachable for the only conflicting tuple.

**Correction:** Not yet applied. Path: decide functional conflict before the `saw_tuple` gate and handle the fact's time arity; add an engine test with a 3-slot frame plus time; re-measure. The numeric time gap (OC-ORG-58) also applies to 220296's 1968 record time. No tuning to gold labels.

**Catch:** Target 5 tests covered functional conflict on legacy arity only, not an atom fact with a trailing time argument.

**Detector label:** Contrary Facts — an atom matcher returns a decline when the KB holds a different value for a functional predicate; detectable by checking functional atom claims against facts with the same subject and a different slot value.

**KU if partial:** Not yet fixed; path named.

**Resolution status:** OPEN 2027-01-01 — measured in `docs/memory/eval_target16_evidence_atoms_20270101.md`.

---

## Note — Skill location update (2027-01-01, appended; earlier entries unchanged)

All earlier cases in this file refer to local files under `skills/` (for example `skills/01_` through `skills/23_` and `skills/ai_hero_skills/`). Those local copies were removed on 2027-01-01. All shared skills now live in the Freebuff global skills list; see `skills/AGENTS.md`. The old paths in earlier entries are historical records only.
