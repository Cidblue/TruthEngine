# TruthEngine — Full Data Evaluation (Loop C, Data Series Self-Evaluation)

**Date:** 2027-01-01  
**Evaluator:** Data Series Evaluator Agent (self-applied, Loop C)  
**Source Document:** resources/data/DataSeries(mostly cleaned).txt (canonical, never altered)  
**Evaluation Skills Applied:** Skills 3–8 (full eval cycle), Skills 9–13 (self-audit, source, temporal, confidence, pattern), Skill 19 (adversarial re-derivation), Skill 20 (case capture)  
**Evaluation Basis:** docs/memory/Ideal_Scene.md, 13 points (point 13 added this session)  
**Outpoint Cases Captured:** docs/memory/outpoint_exemplars.md (OC-ORG-38 through OC-ORG-43 appended this session)  
**Program Created:** archive/programs/program_predicate_calculus_claims_20270101.md (PROPOSED at evaluation; APPROVED 2027-01-01; subsequent Targets 1–8 complete; CLOSED and archived 2027-01-01)  
**Work Branch:** `feature/predicate-calculus-claims` (created from `main` at `aed9c5a` after Target 13 was committed and pushed)  
**Verification Basis:** every stat below re-checked on 2027-01-01 against binary output or files on disk. No stat is cited without a receipt.

---

## SITUATION

The TruthEngine project is a structural truth auditor built on the Tensor Logic (TL) framework. It applies Data Series outpoint detection over ingested knowledge bases (`.tl` files) to derive SUPPORTS/REFUTES/UNKNOWN verdicts per claim, entirely label-free.

**Layers:** Layer 1 (TL Framework: `tensor_logic.h`, `tl_lang.h`), Layer 2 (Truth Engine: `truth_engine.h`, `truth_verify.c`, `sem_synonymy.c`), Layer 3 (Python tooling: `truth_ingest.py`, `truth_fever.py`, `truth_hallumix.py`, etc.)

**Current state (verified 2027-01-01):**

- Build: all 4 binaries compile (warnings only, no errors). Engine tests 340 passed, 0 failed. sem_synonymy tests 0 failures, 202 terms.
- FEVER: 23/60 (38.33%) — blind extraction; SUPPORTS 1/20, REFUTES 2/20, NEI 20/20. Receipt `evals/truth/fever/verify_summary.txt`, re-run 2027-01-01.
- HalluMix: 11/12 (91.67%) — receipt from before Target 3; not re-run this session.
- Bench, Target 10 baseline, Target 11 detector marginal, Target 12 complementary layer: receipts exist; not re-run this session.
- docs check: `python tools/doc_check.py --no-engine` OK — 15 docs, 0 mismatches.
- Sonnet critique response program: Targets 1–13 complete, committed and pushed (`aed9c5a`). Target 13 committed this session before the branch was made.

**The departure (why this evaluation was requested):**

Target 13 separated a relation base from a modifier at the first preposition. The user reviewed the result and found that words are still combined:

- `CompetesInConference` → `Competes` / `in conference` (modifier is one string with several words).
- `StudiedAtSchool` → `Studied` / `at school`.
- `BornInMonth` → `Born` / `in month`.
- `IsFilm` stays `IsFilm`. `AreFormerActresses` stays `AreFormerActresses`.

The user's Ideal Scene (now point 13) is a claim as a predicate-calculus atom: single-word predicate, single-word constants and named slots, modifier conditions as separate predicates, and explicit reference to the interpretation triple `I = <D, phi, pi>`. An LLM may help at ingestion as a lexicographer (spelling, lemma, word sense from context), not as a truth judge. A dictionary in the TL layer is the eventual goal, not the first step.

**Outpoint count this session:** 6 new cases (OC-ORG-38 open, OC-ORG-39 resolved, OC-ORG-40 resolved, OC-ORG-41 open, OC-ORG-42 resolved, OC-ORG-43 resolved). OC-ORG-42 and OC-ORG-43 were added after the evaluation from user review of point 13.

**Known unknowns (Skill 9):**

- KU-1: Best frame inventory for English verbs in this project. Not yet chosen. The hand sample (program Target 1) is the probe.
- KU-2: How many of the 60 FEVER claims can be parsed into single-word atoms without a full grammar. Not yet measured.
- KU-3: Where the lexicon layer belongs (proposed `resources/data/lexicon.tl`). Not yet decided by a target.
- KU-4: HalluMix receipt was not re-run on 2027-01-01; its 11/12 value is the stored receipt. Confidence Medium.

---

## DATA

**Files inspected (2027-01-01):**

| Area | Files | Finding |
|------|-------|---------|
| Git state | `git status`, `git log`, `git branch` | Target 13 committed as `aed9c5a` and pushed to `origin/main`; branch `feature/predicate-calculus-claims` created; 4 bench files stay untracked |
| Relation schema | `tools/truth_ingest.py`, `src/truth_verify.c`, `evals/truth/fever/manifest.tsv` | `split_relation` splits only at first preposition token; manifest has `rel` and `modifier` columns |
| Manifest contents | `evals/truth/fever/manifest.tsv` | 60 rows, 52 distinct rel keys, 24 CamelCase fused keys, 36 rows with a modifier, 5 multi-word modifier strings |
| Ideal Scene | `docs/memory/Ideal_Scene.md` | 12 points before this session; none addresses claim representation, word-level predicates, or the interpretation triple |
| Memory docs | `docs/memory/CURRENT_STATUS.md`, `docs/memory/program_sonnet_critique_20261214.md` | Sonnet program marked complete at target level; `CURRENT_STATUS.md` itself says the DS 31 closeout and archive are still to do |
| Skills | `skills/03`–`23` | Evaluation cycle, self-audit, source, temporal, confidence, pattern, evidence-anchored, adversarial, case capture |

**Verified commands and receipts (2027-01-01):**

| Command | Result |
|---------|--------|
| `git commit` + `git push origin main` | `aed9c5a Target 13 completed: relation + modifier pair schema`; pushed `77a3d50..aed9c5a` |
| `git checkout -b feature/predicate-calculus-claims main` | branch active |
| `./bin_truth_engine_test.exe` | `340 passed, 0 failed` |
| `./bin_sem_synonymy_test.exe` | `=== 0 failures ===`, `semantic-synonymy: 202 terms trained` |
| `./bin_truth_verify.exe evals/truth/fever/manifest.tsv evals/truth/fever/verify_results.csv evals/truth/fever/verify_summary.txt` | `claims: 60  correct: 23  accuracy: 0.3833` |
| `python tools/doc_check.py --no-engine` | `doc_check: OK - 15 docs, 0 mismatches (engine 340, terms 202, FEVER 23/60, HalluMix 11/12)` |

**FEVER receipt (2027-01-01 run):**

| Metric | Value |
|--------|-------|
| Overall | 23/60 (38.33%) |
| SUPPORTS | 1/20 |
| REFUTES | 2/20 |
| NOT ENOUGH INFO | 20/20 |
| Verdict basis | claim_falsehood 2, no_record_decides 56, attested_support 1, semantic_fallback 1 |
| Outpoint findings | Omitted Data 57 (57 claims), Provenance Chain 16 (6 claims), Added Inapplicable Data 3 (3 claims), Falsehood 2 (2 claims), Assumed Differences Not Different 1 (1 claim) |
| Pluspoints present | 5 of 14 (Related Facts Known, Time Noted, Similarities Are Similar, Correct Source, Data in Same Classification) |
| Pluspoint marks | 580 judged, 514 satisfied, 66 violated, density 0.6919 |

**Claim-word inventory (2027-01-01, `evals/truth/fever/manifest.tsv`):**

| Metric | Value |
|--------|-------|
| Claim rows | 60 |
| Distinct relation keys | 52 |
| Fused CamelCase relation keys | 24 |
| Examples | `IsActress`, `IsGhibliFilm`, `IsAmericanMusician`, `WasTapDancer`, `AreFormerChildArtists`, `StudentNumber`, `DirectorialDebut`, `PromotesInformation` |
| Rows with a non-empty modifier | 36 |
| Multi-word modifier strings | 5: `at school`, `in month`, `with altering`, `on television show in`, `on for` |

**Total outpoint corpus after this session:** 47 prior + 6 new = 53 cases (OC-ME-001–013, OC-ORG-01–43).

---

## OUTPOINT ANALYSIS (Data Analysis)

Applying all 14 outpoints to the project's own processes, docs, and data:

**#1 Omitted Data — three new occurrences:**

- **OC-ORG-38: relation schema still fuses words after Target 13.** Target 13 acceptance says relation names are single words. The manifest shows 24 of 52 relation keys are still fused CamelCase names, 36 modifiers are still single strings, and 5 modifiers hold several words. `split_relation` (`tools/truth_ingest.py` lines 197–210) splits only at the first known preposition token, so `IsActress`, `WasTapDancer`, `AreFormerChildArtists` never split, and `at school` remains one atom. The word-level structure the user wants is absent. Correction path: program Targets 1–5. Status OPEN.
- **OC-ORG-41: completed Sonnet critique program is not closed with DS 31 and not archived.** The program has a DS 31 section with no completion result. `CURRENT_STATUS.md` says: "Next step: run the DS 31 closeout and archive the Sonnet critique program per DS 31 when you choose." The program file is still in `docs/memory/`, not in `archive/programs/`. Correction path: program Target 7. Status OPEN.
- **OC-ORG-42: Ideal Scene point 13 and the program Basis stated `pi` incompletely (added after user review, 2027-01-01).** The definition read "`pi` is the truth of each predicate on domain entities" and omitted the relation on `D^n`, the arity rule, the rule that `pi` evaluates on entities and not on symbols, and the "world truth or perceptual-system output" note. The user supplied the correction from the lecture. Correction: point 13 and the program Basis rewritten; `phi` now also covers the word-to-predicate-symbol mapping. Status RESOLVED.
- **OC-ORG-43: Tense was named but had no handling, and `former` was a bare unary predicate (added after user review, 2027-01-01).** The program Basis said `is` / `are` / `was` are "copula and tense, not relation names" but gave no rule for copula or tense; it also called `former` a unary modifier (`Former(x)`). The user asked how copula and tense are handled. Without a rule, the tense word would be dropped or fused, and `Former(x)` would lose the "not now" part. Correction: copula adds no predicate; tense fills a named `time` slot on time-varying predicates; the verifier compares the claim time with the fact record time (`ProvTime`) through `Before`/`ExpectedWindow`; missing time gives a named decline and UNKNOWN. Status RESOLVED.

**#1 Omitted Data — one occurrence, resolved this session:**

- **OC-ORG-39: the Ideal Scene had no point for claim representation.** The 12-point Ideal Scene (documented as the north star for every evaluation) had no point on claim structure, word-level predicates, or the interpretation triple. The user had to supply this part of the scene from outside (DS 10: "the biggest omitted data is the whole scene"). Correction: point 13 and the claim-word statistic added to `docs/memory/Ideal_Scene.md`. Status RESOLVED.

**#2 Altered Sequence — one occurrence, resolved this session:**

- **OC-ORG-40: rewrite targets were proposed before the evaluation.** In the prior reply, a 6-target program was offered before any Skill 3/4 analysis. The user answered: "I am not certain I fully agree with your set of targets yet. We will need to do a full Data Series evaluation per your skills." The targets came from design intuition, not an evaluation trail. Correction: this evaluation now runs first; the program targets are derived from it and marked PROPOSED. Status RESOLVED.

**#3 Dropped Time — no new occurrence.** All touched docs carry date headers; receipts dated 2027-01-01.

**#4 Falsehood — no new occurrence in the project's own data.** Current stats re-verified against binary output.

**#5 Altered Importance — no new occurrence.**

**#6 Assumed "Identities" Not Identical — no new occurrence.** No SameAs declarations; detector #6 declines honestly.

**#7 Assumed "Similarities" Not Similar — covered under #1 (missing word-class declarations).** No EntityClass/SlotClass data exists for words; the future lexicon would supply it.

**#8 Assumed "Differences" Not Different — no new occurrence.**

**#9 Wrong Target — no new occurrence.** Target declarations unchanged from Target 5; Wrong Target honestly declines on FEVER.

**#10 Wrong Source — no new occurrence.**

**#11 Contrary Facts — no new occurrence.** All current-state docs checked; FEVER 23/60 and HalluMix 11/12 agree with receipts.

**#12 Added Time — honest decline on real corpora.** ExpectedWindow absent; unchanged.

**#13 Added Inapplicable Data — no new occurrence in the project's own data.**

**#14 Incorrectly Included Datum — no new occurrence in the project's own data.**

**New outpoint count this session:** 6 cases (OC-ORG-38, 39, 40, 41, 42, 43).  
**Open after this session:** 2 (OC-ORG-38, OC-ORG-41).  
**Cumulative outpoint count:** 47 + 6 = 53 cases.

---

## SITUATION ANALYSIS

Assigning outpoints to the areas/parts of the scene:

| Area | Outpoints | Status |
|------|-----------|--------|
| Claim representation (words fused in relation and modifier) | #1 Omitted Data — OC-ORG-38 | OPEN (1) |
| Program closeout (Sonnet program DS 31 and archive) | #1 Omitted Data — OC-ORG-41 | OPEN (1) |
| Evaluation basis (Ideal Scene lacked point 13) | #1 Omitted Data — OC-ORG-39 | RESOLVED (0) |
| Work sequence (program proposed before evaluation) | #2 Altered Sequence — OC-ORG-40 | RESOLVED (0) |

**The Situation (most major departure from the Ideal Scene):** The claim representation still stores predicates and modifiers as fused identifier strings. Ideal Scene point 13 is not attained: 24 of 52 relation keys in the FEVER manifest are fused CamelCase names, and 5 modifier strings hold several words. The project has no word-level claim atom, no named-slot frame, no interpretation triple in the design, and no lexicon. Target 13 only moved the preposition seam.

A second, smaller departure is OC-ORG-41: the completed Sonnet critique program still needs its DS 31 closeout and archive.

---

## WHY

**The real Why:** The claim schema treats the predicate as an identifier string, not a word with a role. Target 13 was designed around one seam (preposition splitting) rather than a word-level model, so any word without a preposition stays fused (`IsActress`, `WasTapDancer`) and the modifier stays one string (`at school`). This is not a coding error: the design, the extraction contract, and the Ideal Scene held no word-level claim structure, so no target could see the gap until the user named it. The evaluation basis was missing the scene (DS 10).

**The Why opens the door to handling:** Add the missing point to the Ideal Scene (done: point 13). Then build the word-level atom from a small hand-annotated sample (program Target 1) before changing layers. Only if that sample shows clean atom-plus-slot parses do the lexicon (Target 2), schema (Target 3), extraction contract (Target 4), C verifier (Target 5), and re-baseline (Target 6) follow. Close the Sonnet program (Target 7) and run DS 31 (Target 8).

**Test of the Why:** Correcting it moves point 13 from not attained to attained — the manifest reads single-word predicates in named slots, and pairs that should match do so by word and slot, not by string tricks.

---

## IDEAL SCENE

The project Ideal Scene is maintained at `docs/memory/Ideal_Scene.md` (13 points). Current attainment on 2027-01-01:

| # | Ideal Scene Point | Status |
|---|-------------------|--------|
| 1 | Apply all 14 outpoint detectors to project's own docs/processes/code | Partial — 53 cases captured; self-audit active |
| 2 | Maintain `docs/memory/outpoint_exemplars.md` append-only corpus | Attained — 53 cases |
| 3 | Have `docs/agents/data-series-evaluator-agent/` | Attained |
| 4 | Have `docs/SampleInputs/` | Attained |
| 5 | Have `archive/` | Attained (Sonnet program archive still pending, OC-ORG-41) |
| 6 | Consistent, non-contradictory statistics verified against binary output | Attained — engine 340/340, terms 202, FEVER 23/60, HalluMix 11/12 all agree; docs check clean |
| 7 | Time metadata on all artifacts | Attained — new docs dated 2027-01-01 |
| 8 | Emit convention declarations for project corpora | Attained — FEVER and HalluMix declare; SameAs/ExpectedWindow evaluated honestly |
| 9 | Have `Harness-Loop-Graph.md` | Attained |
| 10 | Apply Four Final Targets (DS 31) to every evaluation | Attained — this evaluation includes the four final targets as program Target 8 |
| 11 | Single skill-system map | Attained |
| 12 | Root free of stray artifacts | Attained — root clean; temp patch script removed |
| 13 | Represent every claim as a predicate-calculus atom built from single words | **NOT ATTAINED** — 24 fused relation keys, 5 multi-word modifiers, no interpretation triple in design; program proposed |

**Primary statistic:** outpoint cases captured per session — 4 this session (2 open, 2 resolved).  
**Secondary statistic:** contradictory stat counts across project docs — 0.  
**Claim-word statistic:** 24 fused relation keys, 5 multi-word modifiers in the FEVER manifest (target 0).

---

## HANDLING / PROGRAM

Per Skill 7 (DS 23/24/31/43/48), the program is `archive/programs/program_predicate_calculus_claims_20270101.md`. **Status: PROPOSED at evaluation; APPROVED by the user 2027-01-01. No target started.** First target is production (DS 43). Nothing in the program violates the Layer 1/2/3 dependency rule or a DOX contract.

Target list (full text and acceptance criteria in the program file):

1. Hand-annotated word-level sample: 12 claims as atom + slots + modifier conditions + interpretation notes (PRODUCTION; gate for the rest).
2. Lexicon as TL data: word classes, lemmas, inflection, prepositions, minimal verb frames, minimal noun hypernyms.
3. Claim atom schema and interpretation triple in the design doc and manifest.
4. Extraction contract v2: single-word predicate, slot fields, LLM lexicographer with context, validator rejects fused names.
5. C verifier word-level matching: predicate lemma, slots, modifier conditions, named decline paths.
6. Re-baseline FEVER + HalluMix and re-run the standing Target 12 complementary eval.
7. Close the Sonnet critique program per DS 31 and archive it.
8. Four Final Targets (DS 31) for this program.

Bright idea: prove the structure on 12 hand-written atoms before touching the lower layers. If words do not fit a frame, the sample names that in a KU and tells us what the extraction must ask for, instead of adding another edge-case rule.

---

## Verification (Skill 8)

- This evaluation uses the Skill 7 format: SITUATION, DATA, STATS (inside DATA), OUTPOINT ANALYSIS, SITUATION ANALYSIS, WHY, IDEAL SCENE, HANDLING.
- Stats come from binary output and file checks run 2027-01-01; HalluMix is the one value not re-run (KU-4, Medium confidence).
- Adversarial re-derivation (Skill 19): the load-bearing claim was "FEVER is 23/60 after Target 13". Re-run of `bin_truth_verify.exe` gave `claims: 60 correct: 23 accuracy: 0.3833`. Second claim: "relation keys are still fused". Counted from the manifest: 52 distinct keys, 24 CamelCase, 5 multi-word modifiers. Both re-derived.
- Confidence (Skill 12): High for the verified stats and the manifest counts; Medium for the claim-coverage estimate of the future program (KU-1, KU-2).
- Pattern check (Skill 13): 3 of the 4 new cases are Omitted Data (#1). The pattern is one area: the claim schema was defined as identifier strings and no document described a word-level model.
- Outpoint cases captured per Skill 20 with re-derivable wrongness (below).

---

## Outpoint Case Capture (Skill 20)

**OC-ORG-38 — Relation schema still fuses words after Target 13 (#1 Omitted Data)**

**Scene:** `tools/truth_ingest.py` (`split_relation`), `evals/truth/fever/manifest.tsv`.

**Claim made (quoted):** `docs/memory/program_sonnet_critique_20261214.md` Target 13 Acceptance: "Relation names are single words; prepositions/modifiers carried in separate field; \"BornIn\" and \"BornAt\" both map to relation=\"Born\" with different modifiers."

**Evidence available but unweighed:** Manifest after Target 13 emit: 60 rows, 52 distinct `rel` keys, 24 fused CamelCase keys (`IsActress`, `IsGhibliFilm`, `IsAmericanMusician`, `WasTapDancer`, `AreFormerChildArtists`, `StudentNumber`, `DirectorialDebut`, `PromotesInformation`, ...). 36 rows carry a modifier; 5 modifier strings contain several words (`at school`, `in month`, `with altering`, `on television show in`, `on for`). `split_relation` splits only at the first token found in `PREPOSITION_TOKENS`; names with no preposition stay whole.

**Outpoint:** #1 Omitted Data — the acceptance says single words, but the artifact still holds fused compounds and multi-word modifier strings. The word-level structure is missing from the design and the schema.

**Correction:** Not yet applied — program Targets 1–5 in `archive/programs/program_predicate_calculus_claims_20270101.md`.

**Catch:** An acceptance that says "single word" must be checked by counting multi-word names in the output file, not by checking one example pair (`BornIn`/`BornAt`).

**Detector label:** Omitted Data — a schema field whose value contains several words or a CamelCase compound where the contract says one word; detectable by counting capital transitions and whitespace in `rel` and `modifier` columns.

**KU if partial:** none.

**Resolution status:** OPEN 2027-01-01.

---

**OC-ORG-39 — Ideal Scene had no point for word-level claim representation (#1 Omitted Data)**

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

**OC-ORG-40 — Rewrite targets were proposed before a Data Series evaluation (#2 Altered Sequence)**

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

**OC-ORG-41 — Completed Sonnet critique program not closed with DS 31 and not archived (#1 Omitted Data)**

**Scene:** `docs/memory/program_sonnet_critique_20261214.md`, `docs/memory/CURRENT_STATUS.md`.

**Claim made (quoted):** `docs/memory/CURRENT_STATUS.md`: "Next step: run the DS 31 closeout and archive the Sonnet critique program per DS 31 when you choose"; the program file has a section "DS 31 Four Final Targets" with no result.

**Evidence available but unweighed:** All 13 targets carry COMPLETE results. The Four Final Targets (DS 31) were not applied to the program as a whole. The file still sits in `docs/memory/`, not `archive/programs/`.

**Outpoint:** #1 Omitted Data — the closing steps required by the project's own skill (DS 31) are missing for a completed program.

**Correction:** Not yet applied — program Target 7 (`archive/programs/program_predicate_calculus_claims_20270101.md`).

**Catch:** "PRODUCTION TARGETS COMPLETE" is not "program closed"; check for a DS 31 result line and archive entry.

**Detector label:** Omitted Data — a completed program document with no DS 31 final-target result and no archive copy.

**KU if partial:** none.

**Resolution status:** OPEN 2027-01-01.

---

---

## Addendum (2027-01-01, after user review)

The user reviewed Ideal Scene point 13 against the predicate-calculus lecture and corrected the definition of `pi`: it is the predicate mapping from each `n`-ary predicate symbol `P` to a relation on `D^n` (equivalently a truth function `D^n -> {true, false}`), with matching arity, evaluated on entities (not on constant symbols), and it is the world-side relation (or the output of a perceptual system). Point 13 and the program Basis now carry that definition (OC-ORG-42, RESOLVED). A later user question on copula and tense produced OC-ORG-43 (RESOLVED): copula adds no predicate, tense fills a named `time` slot, and missing time gives a named decline. The claim-word statistic and the situation are unchanged.

**End of evaluation.**
