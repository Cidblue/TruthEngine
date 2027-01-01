# Ideal Scene — TruthEngine Project

**Date:** 2026-11-30
**Created:** 2026-11-30 (derived from TruthEngine_Meta_Evaluation.md IDEAL SCENE section)
**Revised:** 2027-01-01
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

11. **Maintains a single skill-system map** — `skills/AGENTS.md` lists the global skills and the project-only skills (local `skills/22_skill_system_map.md` and local skill copies removed 2027-01-01), with no contradictory skill counts between docs.

12. **Keeps the project root free of stray artifacts** — build logs, test outputs, debug scripts, and one-off migrations live in `archive/build-artifacts/` or are deleted; no duplicated directory taxonomies at root.

13. **Represents every claim as a predicate-calculus atom built from single words** — follows the interpretation triple `I = <D, phi, pi>`: `D` is the domain of entities (individuals); `phi` maps each name word in the claim to an entity in `D` (non-injective, so synonyms and co-reference map to one entity) and fixes the single-word predicate symbol and arity of each predicate word; `pi` is the predicate mapping — for every `n`-ary predicate symbol `P`, `pi(P)` is a relation on `D^n` (equivalently a truth function `D^n -> {true, false}`). Arity must match: an `n`-ary predicate is evaluated on `n`-tuples of entities. A 0-ary predicate is a proposition. `pi` evaluates on entities (after `phi`), not on the constant symbols or word strings. `pi` is the actual relational truth in the world (or the output of a perceptual system); our KB records only part of `pi`, so an absent tuple gives UNKNOWN, not false. Each claim atom is `P(t1, ..., tn)`. `P` is one verb or property word. Every other word is one constant, one argument in a named slot, or a separate modifier condition (an extra predicate): a modifier word such as `noisy` is its own unary predicate (`Noisy(x)`), and a two-word relation such as `left_of` becomes one single-word binary predicate (`Left(x, y)`) with the second argument in a named slot. The words `is`, `are`, `was` are copula and tense, not relation names: a copula adds no predicate, and the content word gives the predicate; tense fills a named `time` slot on a time-varying predicate (time points are entities in `D`), compared with the KB record time (`ProvTime`); a temporal word such as `former` is a time condition; missing time gives a named decline and UNKNOWN, not false. No fused compound identifiers (for example `IsActress`, `CompetesInConference`). Word sense is resolved in context at ingestion. A claim's modifiers stay in the claim structure, separate from the KB.

---

## Statistic for the Ideal Scene

Primary: "Outpoint cases captured in docs/memory/outpoint_exemplars.md per session" — a count that should increase as self-audit finds issues, then stabilize at 0 new cases per session as the project approaches its Ideal Scene.

Secondary: "Contradictory stat counts across project documents" — should be 0; every shared metric (engine test count, skill count, accuracy) has a single authoritative source verified against actual binary output.

Claim-word statistic (new 2027-01-01, measures point 13): count of fused relation keys (CamelCase, more than one word) and multi-word modifier strings in `evals/truth/fever/manifest.tsv` — should trend to 0. Baseline on 2027-01-01: 24 fused relation keys of 52 distinct keys; 5 multi-word modifier strings (`at school`, `in month`, `with altering`, `on television show in`, `on for`).

---

## How This Document Is Used

- **Before each self-evaluation:** Review this Ideal Scene to establish what "should be there" before analyzing the current situation.
- **During evaluation:** Compare the current state against each of the 13 points above; any gap is an outpoint.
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
| 2027-01-01 | Point 13 added — word-level predicate-calculus claim structure (single-word predicates, constants, named slots, separate modifier conditions, interpretation triple `<D, phi, pi>`); added the claim-word statistic. User directive 2027-01-01 after Target 13 left 24 fused relation keys and 5 multi-word modifiers in the FEVER manifest |
| 2027-01-01 | Point 13 corrected per user review against the predicate-calculus lecture — `pi` is the predicate mapping from each n-ary predicate symbol to a relation on `D^n` (arity must match; evaluated on entities, not symbols; world truth or perceptual output); `phi` also fixes the predicate symbol and arity; examples added (`noisy` as its own predicate; `left_of` → `Left(x, y)`) |
| 2027-01-01 | Point 13 extended — copula adds no predicate (content word gives the predicate); tense fills a named `time` slot on time-varying predicates; temporal words such as `former` are time conditions; missing time gives a named decline and UNKNOWN (OC-ORG-43) |
| 2027-01-01 | Point 13 progress checked by DS 31 (word-level program Target 8) — approached more closely, NOT attained: 12 of 60 FEVER claims are atom rows (0 fused / 0 multi-word on converted rows); word manifest 18 fused keys / 3 multi-word modifiers overall (legacy 24 / 5); 48 claims remain not yet converted; program CLOSED and archived, continuation named |
| 2027-01-01 | Point 13 attained on the claim manifests by the full word-level conversion — all 60 FEVER word-manifest rows are atom rows (0 fused relation keys / 0 multi-word modifiers; 49 distinct relation keys) and the HalluMix atom manifest has 12 rows with 0 fused keys; word-manifest accuracy 20/60 because all atom rows decline against legacy evidence KBs; evidence-side atom conversion remains the open path |
| 2027-01-01 | Evidence-side atom conversion done for the remaining 48 FEVER claims as far as attached evidence states — 13 atom records for 9 claims, 39 claims with no atom fact in attached evidence (22 empty pools, 17 no stated claim fact, 104152 also C9-gated); word manifest regenerated against atom evidence stays 20/60 and atom target is 20/63; point 13 remains attained on claim manifests, accuracy blocked by OC-ORG-57/58/59 |

---

**End of Ideal_Scene.md**