# TruthEngine Program — Word-Level Claim Structure (Predicate-Calculus Atom)

**Date:** 2027-01-01  
**Status:** CLOSED — all 8 targets complete; DS 31 Four Final Targets applied and recorded (2027-01-01); archived  
**Archived:** 2027-01-01 → archive/programs/program_predicate_calculus_claims_20270101.md  
**Parent evaluation:** docs/memory/eval_full_data_evaluation_20270101.md  
**Branch:** `feature/predicate-calculus-claims`  
**Related:** archive/programs/program_sonnet_critique_20261214.md (Targets 1–13 complete; CLOSED per DS 31 and archived 2027-01-01; OC-ORG-41 RESOLVED)

**Policy:** Nothing in this program may violate the Layer 1/2/3 dependency rule (design doc §2) or any DOX contract. All outpoint cases are captured per Skill 20 into `docs/memory/outpoint_exemplars.md`. First target must be production (DS 43). Never tune to benchmark labels; "not yet producible" is the correct phrase for a missing path, not "impossible".

---

## Basis (evaluation and user directive, 2027-01-01)

**Situation (from the evaluation):** claim predicates and modifiers are still fused word strings. The FEVER manifest has 52 distinct relation keys; 24 are fused CamelCase names, and 5 modifier strings hold several words.

**Why:** the claim schema treats the predicate as an identifier string. Target 13 split only at the first preposition, and the Ideal Scene had no point for word-level claim structure.

**User Ideal Scene (now Ideal Scene point 13):**

- A claim is a predicate atom `P(t1, ..., tn)`.
- `P` is one verb or property word. Every other word is a single-word constant, an argument in a named slot, or a separate modifier condition (an extra predicate).
- The model follows the interpretation triple `I = <D, phi, pi>`. `D` is the domain of entities. `phi` maps name words to entities in `D` (many-to-one: synonyms and co-reference), and fixes the single-word predicate symbol and arity of each predicate word. `pi` is the predicate mapping: for each `n`-ary predicate symbol `P`, `pi(P)` is a relation on `D^n` (equivalently a truth function `D^n -> {true, false}`). Arity must match; a 0-ary predicate is a proposition; `pi` evaluates on entities, not on symbols. `pi` is the actual relational truth in the world (or the output of a perceptual system). The KB records only part of `pi`, so an absent tuple gives UNKNOWN, not false.
- The single-word rule is our lexicon convention, not a rule of predicate calculus. A predicate symbol is atomic whatever its spelling. In the lecture `left_of/2` is one binary predicate symbol; in our convention it becomes the single-word predicate `Left` with arity 2 and a named second slot (`of`). A modifier word such as `noisy` becomes its own unary predicate (`Noisy(x)`). A word that cannot be expressed as one predicate word with fixed arity and slots is recorded as a KU.
- `is` / `are` / `was` are copula and tense, not relation names. A copula adds no predicate; the content word gives the predicate. Tense fills the atom's named `time` slot: a time-varying predicate has a fixed arity that includes a `time` argument, and `pi(P)` holds of entity tuples that include time points (time points are entities in `D`, as `T00..Tnn` in the KB). The KB fact's time is its record time (`ProvTime`); the verifier compares the claim time with it through `Before` and `ExpectedWindow`. Missing time gives a named decline and UNKNOWN, not false. Timeless predicates declare no `time` slot in their frame.
- Time is an argument, not a tense operator and not part of the predicate name. This keeps `pi` a plain relation on entities and works with TL/Datalog facts. If a later need arises (intervals, two events in one atom), the same slot takes an interval entity or another named time slot. `former` is a temporal condition (the property held at a past time and does not hold at the claim reference time), not a bare unary predicate.
- Prepositions label slots or relations (`In(event, conference)`), not part of a predicate name.
- Claim-side modifiers stay in the claim structure, separate from the KB.
- An LLM may help at ingestion as a lexicographer: spelling repair, lemmatizing, and word sense from context (`minute`, `read`). It outputs structured fields, never truth labels and never a fused predicate name.
- A dictionary in the TL layer is the eventual goal. It is built in small steps from real claims, not on day one. Full English grammar and a complete dictionary are outside this program.

**Out of scope / not yet producible:** full English grammar, full dictionary, quantifiers, variable bindings, model theory beyond ground atoms, an accuracy promise.

---

## Targets

### Target 1 — Hand-annotated word-level sample — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Pick 12 claims from the 60 FEVER claims. Cover each family: a preposition relation (`CompetesInConference`, `StudiedAtSchool`, `BornInMonth`), a copula/property name (`IsFilm`, `IsActress`), an `AreFormer...` name (`AreFormerActresses`), a `Was...` name (`WasTapDancer`), a non-sentence relation (`StudentNumber`, `HasSpeakers`), and a plain verb relation.
- [x] For each claim write: the sentence, the atom `P(t1..tn)` with the arity `n`, named slots (including the `time` slot where the frame has one), modifier conditions as separate predicates, the entity constants, and a short note that maps `D`, `phi`, `pi` for that claim — `pi(P)` as a set of entity tuples (for example `Left(phone, pencil)` in `pi(Left)`), evaluated on entities, not on words. For `WasTapDancer` and `AreFormerActresses`, write the claim reference time and the time condition; list any temporal word that does not fit a `time` slot (KU).
- [x] Write the sample to `docs/memory/eval_words_sample_20270101.md` with a table per claim.
- [x] List which edge-case rules disappear and which words do not fit any frame (named KUs).

**Acceptance:** MET (2027-01-01). 12 claims annotated (22195, 179029, 90589, 54164, 53320, 212317, 43608, 100038, 72578, 55444, 119875); every predicate is one word (`Work`, `Study`, `Born`, `Actress`, `Actor`, `Artist`, `Dancer`, `Total`, `Have`, `Sell`, `Nominate`, `Compete`); every other word is placed as constant, slot value, copula/tense, determiner, or modifier predicate; 12 named KUs (KU-W1–W12) list words that do not fit a frame. Sample report saved: `docs/memory/eval_words_sample_20270101.md`. Family names in the approved text were pre-Target-13 fused names; the sample uses the current manifest rows (`Competes`+`in`, `Studied`+`at school`, `Born`+`in month`, `IsActress`, `IsFilmActor`, `AreFormerChildArtists`, `WasTapDancer`, `StudentNumber`, `HasSpeakers`+`in`) — see OC-ORG-44.

---

### Target 2 — Lexicon as TL data (first slice) — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Define a TL lexicon file (recommended `resources/data/lexicon.tl`) for: word classes, lemmas and inflections, prepositions with names, minimal verb frames (for the verbs in the sample), minimal noun hypernym links (for the nouns in the sample).
- [x] Load it in Layer 2 through the existing TL parser; no new dependency.
- [x] Add a small test that reads the lexicon and returns lemma, class, and frame for sample words.
- [x] Add the file to `resources/data/AGENTS.md` ownership and to the manifest if it becomes required runtime data.

**Acceptance:** MET (2027-01-01). Lexicon file `resources/data/lexicon.tl` exists (LexWord, LexSense, LexFrame, LexSlot, LexPrep, LexModifier, LexHypernym, LexCompound, LexTemporal). Layer 2 loads it through the existing TL parser via `truth_lexicon_load()` and resolves words via `truth_lexicon_lookup()` in `include/truth_engine.h` / `src/truth_engine.c` (no new dependency). Test `test_lexicon_sample_words` in `src/truth_engine_test.c` adds 12 checks: sample words resolve to lemma + class + frame (worked/WORK, was/BE copula, actress/ACTRESS, artists/ARTIST, totaled/TOTAL, has/HAVE, speakers/SPEAKER, unknown word). Engine tests 340/340 → 352/352. `resources/data/AGENTS.md` and `docs/TruthEngine_Manifest.md` updated. Decisions: KU-W1 `tap_dancer` compound entry; KU-W2 `former` temporal word `past_not_now`; KU-W9 word classes + inflections; KU-W11 month noun December hypernym MONTH. Numeric tokens A<n>/P<n> used because TL fact arguments are identifiers (OC-ORG-45).

---

### Target 3 — Claim atom schema and interpretation triple — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Add a design doc section (TruthEngine_Design.md) that defines the claim atom: single-word predicate with fixed arity, ordered/named argument slots, the `time` slot for time-varying predicates, modifier conditions, and the mapping to `<D, phi, pi>` (`pi(P)` is a relation on `D^n`; evaluated on entities through `phi`, not on symbols; 0-ary predicates are propositions). State the copula and tense rule (copula adds no predicate; tense fills `time`; `ProvTime` join) and that the verdict engine keeps three-valued logic (UNKNOWN for absent facts), not the lecture's closed-world false.
- [x] Extend the ingest schema and manifest: `pred`, `arity`, `slots`, `time`, `mods` (each mod = preposition/slot label + single-word constant or predicate). Reject a predicate or constant that is a fused CamelCase name, and reject a row whose slot count does not match the predicate arity. A row whose frame needs a `time` slot must carry one.
- [x] Define how the Target 13 pair key maps onto the new schema. `Born__in` becomes predicate `Born` with slot `in`; nothing is dropped. Keep one canonical key function shared by Python and C.
- [x] Emit a sample manifest for the 12 Target 1 claims.

**Acceptance:** MET (2027-01-01). Design section added at `docs/TruthEngine_Design.md` §4.1b (atom shape, `<D, phi, pi>`, copula/tense rule, three-valued logic, schema, pair-key mapping). Ingest schema extended in `tools/truth_ingest.py` (`pred`, `arity`, `slots`, `time`, `mods`; fused CamelCase / slot-count / TIME-frame checks; `--atom-manifest`); sample manifest `evals/truth/words_sample/manifest.tsv` has 12 rows for the Target 1 claims, all predicates single-word (`Work`, `Study`, `Born`, `Actress`, `Actor`, `Artist`, `Dancer`, `Total`, `Have`, `Sell`, `Nominate`, `Compete`), named slots, no CamelCase predicate. Target 13 pair key `Born__in` maps to predicate `Born` + slot `in` (`pair_key_to_atom`); canonical key `atom_key()` in Python and `truth_atom_key()` in `include/truth_engine.h`/`src/truth_engine.c` share one algorithm (`Born` + slot `in` -> `Born__in`), and `truth_verify.c` delegates `rel_pair_key()` to it. Legacy `rel`+`modifier` conversion verified (`Born__in`, `Studied__at_school` -> slot `at` value `school`). Engine tests build and pass 352/352; docs check clean.

---

### Target 4 — Extraction contract v2 (LLM lexicographer) — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Update `tools/truth_extract_template.py` and `tools/truth_extract_validate.py`: predicate field is one word; slot fields carry preposition label plus one-word value; optional sense field holds the chosen word sense; context sentence kept with the record.
- [x] Validator rejects fused names (`IsActress`, `BornIn`) and multi-word slot values, with a clear error.
- [x] Document the LLM role in the template contract: it proposes tokens, lemmas, classes, senses, and roles from context; it never outputs a verdict and never has access to gold labels.
- [x] Write one worked example record for a homonym pair (`minute` / `read`) to show the sense field (one example of the general `SENSES` mechanism, not a fixed word list).
- [x] Generalize senses to any word: optional `SENSES` rows `WORD | SENSE_ID | GLOSS`; multiple meanings per word are allowed; atom SENSE must resolve to a matching declared sense, and a multi-sense word must choose one.

**Acceptance:** validator rejects a fused-name fixture and accepts a single-word atom fixture; template shows the new fields; worked homonym example exists.

**Prep (2027-01-01):** current `truth_extract_template.py` / `truth_extract_validate.py` still use the v1 CLAIMS fields (`RELATION | arg1 | arg2 | TIME_REF | SOURCE_REF | negated | confidence [| END_REF [| time_prov_only [| modifier]]`) with no `pred`/`arity`/`slots`/`sense`/context-sentence fields, and the validator does not call the Target 3 atom checks. Target 4 must extend both tools, reuse `normalize_atom_predicate`/`parse_atom_slots`/`validate_atom_record` from `truth_ingest.py` where possible, add reject/accept fixtures and a homonym (`minute` / `read`) worked example, and keep the Layer 3 `.tl`/CSV/JSON boundary.

**Acceptance:** MET (2027-01-01; senses generalized same day). `tools/truth_extract_template.py` adds the optional `ATOMS` section with `PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT`, the optional `SENSES` section with `WORD | SENSE_ID | GLOSS` for any word with one or more meanings, the LLM lexicographer role (proposes tokens/lemmas/classes/senses/roles; never a verdict; never gold), and legacy `CLAIMS` compatibility. `tools/truth_extract_validate.py` parses `ATOMS` and `SENSES`, calls shared `validate_atom_record()`/Target 3 checks, rejects fused predicates (`IsActress`, `BornIn`), multi-word slot values, unknown/wrong-word senses, duplicate sense ids, and an unchosen sense when a word declares several; accepts a single-word atom fixture; emits the context sentence and sense gloss as a per-record `.tl` comment; and still validates all 12 legacy HalluMix templates. Worked homonym example: `evals/truth/atom_template/homonym_example_{source,filled}.txt` -> `homonym_example.tl` (one example of the general mechanism, with `minute`/`read` senses `SENSE_MINUTE_01/02`, `SENSE_READ_01/02`). Persistent regression tests: `tools/test_atom_inputs.py` (14 tests: accepted structured atom forms, manifest fallback, template atom fixture/rejects, template generator fields, homonym example, arbitrary `bank`/`spring` multi-sense words, sense registry rejects). C load check on the homonym `.tl`: 1/1. Limit: the legacy `.tl` emitter still accepts at most two non-time slot values per record; full multi-slot verifier matching is Target 5.

---

### Target 5 — C verifier word-level matching — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Update `src/truth_verify.c` to match on predicate lemma, arity, and named slots; compare slot values as entities (through `phi`/synonymy) and modifier conditions as their own predicates. Evaluation runs on entities, not word strings. For the `time` slot, compare the claim time with the fact record time (`ProvTime`) through `Before` and `ExpectedWindow`; add named decline paths `time absent` and `time conflict`.
- [x] Keep a named decline path for every miss: unknown word, no sense, no frame fit, slot absent, predicate absent.
- [x] Add engine tests for: `Born` + slot `in` + `NYC` matches; `Born` + slot `at` + `NYC` does not match the `in` fact and does not flip; `Competes` + `in`/`conference` compares at the conference constant; an arity mismatch is declined, not matched; a fused-name input is rejected, not split silently; a `WasTapDancer` claim against a fact with no record time declines with `time absent` and UNKNOWN, not false.
- [x] Keep the Target 11 `--disable` mask and confidence tiers working.

**Acceptance:** new tests pass; engine acceptance count updated and reported; old FEVER/HalluMix flow still runs; no silent fallback that hides a parse decline.

**Result (2027-01-01):** MET. `include/truth_engine.h` / `src/truth_engine.c` add `TruthAtom` parsing (`truth_atom_parse_fields`) and `truth_atom_match()`: predicate/arity/frame checks against lexicon, named slots in frame order, entity comparison via direct constant / `MentionText` / `SameAs`, modifier conditions as their own predicates, and time comparison against `ProvTime` through `Before` / `ExpectedWindow`. Named declines: `unknown word`, `no sense`, `no frame fit`, `slot absent`, `predicate absent`, `time absent`, `time conflict`, `modifier absent`, and `fused name rejected` (no silent split). `src/truth_verify.c` reads extended manifest columns (`pred`, `arity`, `slots`, `time`, `mods`, `sense`), loads `resources/data/lexicon.tl`, uses the atom matcher for atom rows only, skips E2 semantic fallback and cross-vocabulary bridging for atom rows, and keeps declined atom rows UNKNOWN. Legacy rows keep the old path (FEVER CSV/summary byte-identical; HalluMix CSV byte-identical). `tools/truth_ingest.py` emits the optional `sense` manifest column; `T02`-style letter+digit tokens are no longer misread as fused names. `resources/data/lexicon.tl` gains `MINUTE` and `READ` frames. Engine tests 352 → **370/370** (18 new checks including `Born`+`in`, `Born`+`at`, `Competes`+`in`, arity mismatch, fused `WasTapDancer`, `time absent`, `time conflict`, `ExpectedWindow`, modifier, senses, unknown word, predicate absent). Ku: the legacy `.tl` emitter still accepts at most two non-time slot values per record; the C matcher itself handles up to 8 named slots when the evidence carries them.

---

### Target 6 — Re-baseline FEVER, HalluMix, and the standing complementary eval — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Re-emit the 60 FEVER claims with the new schema where the extraction sample supports it; mark the rest as not yet converted.
- [x] Run `bin_truth_verify.exe` on FEVER and HalluMix; record accuracy with Wilson CI.
- [x] Re-run the standing Target 12 complementary eval (`python tools/complementary_eval.py llm`, then `analyze`) per the user directive of 2027-01-01.
- [x] Report the claim-word statistic: fused relation keys and multi-word modifiers before and after (target 0 for converted claims).

**Acceptance:** report `docs/memory/eval_target14_words_20270101.md` (name at start) carries the before/after accuracy, CIs, complementary-eval result, and claim-word counts. No claim of improvement without the measured number.

**Result (2027-01-01):** MET. Report `docs/memory/eval_target14_words_20270101.md`. `tools/truth_fever.py words-manifest` re-emits all 60 FEVER claims to `evals/truth/fever/manifest_words.tsv`: 12 converted from the Target 1 sample (`conversion=converted`, atom columns present) and 48 marked `conversion=not_yet_converted` (legacy columns). Before/after accuracy: FEVER legacy **23/60 (38.33%, CI [27.09%, 50.98%])**; word manifest **22/60 (36.67%, CI [25.62%, 49.32%])** (claim 54164 changes SUPPORTS → UNKNOWN; 12 converted rows decline 11 `predicate absent` + 1 `slot absent` because evidence KBs stay legacy); HalluMix **11/12 (91.67%, CI [64.61%, 98.51%])**. Complementary eval re-run: LLM 29/60 (48.33%), NLI 39/60 (65.00%), symbolic 23/60 (38.33%), R1 +0.00 pp, R1+R2 +1.67 pp; KEEP decision unchanged. Claim-word statistic: before 24 fused relation keys of 52 distinct, 5 multi-word modifiers; after 18 fused of 52, 3 multi-word; converted subset 12 rows **0 fused, 0 multi-word** (target met); remaining 48 rows hold 18 fused, 3 multi-word. Receipts: `evals/truth/fever/manifest_words.tsv`, `verify_results_words.csv`, `verify_summary_words.txt`; refreshed baseline FEVER/HalluMix/complementary receipts unchanged in verdicts. Limit: 48 claims and FEVER evidence KBs are not yet word-converted. Evidence-KB conversion plan (PLAN ONLY): `docs/memory/plan_fever_evidence_atom_20270101.md` — goes through `extracted_claims.json` + `truth_fever.py emit` (never hand-edit `.tl`); 4 of 12 claims have a mapping evidence fact, 8 have none; key rename alone gives 0 matches. Revised after fresh-eyes review: scope is all KB pipelines (FEVER, HalluMix, direct CSV/JSON, template ATOMS), with shared mapper/validator gaps G1–G10 (slot order, arity >2 gate, time `MentionText`, modifiers, HalluMix lexicon) named and phased.

---

### Target 7 — Close the Sonnet critique program per DS 31 and archive it — PRODUCTION — COMPLETE (2027-01-01)

**Do:**
- [x] Apply the Four Final Targets (DS 31) to the Sonnet critique program and record the result (program now at `archive/programs/program_sonnet_critique_20261214.md`).
- [x] Move the program to `archive/programs/` per the archive convention and update `CURRENT_STATUS.md`.
- [x] Resolve OC-ORG-41 in `docs/memory/outpoint_exemplars.md` (append the resolution note; keep the case text).

**Acceptance:** DS 31 result line in the program; archive copy exists; OC-ORG-41 marked RESOLVED; status doc updated.

**Result (2027-01-01):** MET. The DS 31 Four Final Targets result is recorded in `archive/programs/program_sonnet_critique_20261214.md` (personal inspection MET; validity threats closed; Ideal Scene approached but point 13 not attained; commendation assigned). The program moved to `archive/programs/`; OC-ORG-41 is RESOLVED; `CURRENT_STATUS.md` updated. OC-ORG-54 captured (stale "Next step" line for the atom plan) and resolved in the same edit.

---

### Target 8 — Four Final Targets (DS 31) — COMPLETE (2027-01-01)

1. **Verify from personal inspection** of the existing evidence or the scene itself that every target in this program has been fully done without omission, alteration, falsehood, or exaggerated reports.
2. **Look at current statistics** and the results of the inspection and the SITUATION of the parent evaluation, and see if the situation is no longer a threat (point 13 approached or attained; claim-word statistic down).
3. **Look again at the IDEAL SCENE** (all 13 points). Then look at the two targets above and further investigate and see if the Ideal Scene has now been approached more closely or attained.
4. **(A)** If the three targets above do not show a favorable approach toward or attainment of the Ideal Scene, gather new data, investigate further, and REEVALUATE. **(B)** If the Ideal Scene has been more closely approached or attained, assign commendations or awards.

**Result (2027-01-01):** MET — DS 31 applied and recorded below; program CLOSED and archived.

---

## DS 31 Result (2027-01-01) — Target 8 of program_predicate_calculus_claims_20270101.md

1. **Personal inspection — MET.** All 7 earlier targets were checked against artifacts on disk: `docs/memory/eval_words_sample_20270101.md` (12 claims, 12 KUs); `resources/data/lexicon.tl` (47 frames, loaded in Layer 2 by the existing TL parser); `docs/TruthEngine_Design.md` §4.1b; `tools/truth_ingest.py` atom schema and `tools/truth_extract_validate.py` ATOMS v2 (homonym example under `evals/truth/atom_template/`); `tools/test_atom_inputs.py` (22/22 tests, run 2027-01-01); engine tests 372/372 (run 2027-01-01); receipts `evals/truth/fever/verify_summary_words.txt` (22/60), `verify_summary_words_kb.txt` (22/61; 13 atom rows, 10 declines including 1 `time conflict`), `evals/truth/hallumix/verify_summary.txt` (11/12), `verify_summary_atoms.txt` (6 of 12; 7 declines); legacy receipt `evals/truth/fever/verify_summary.txt` (23/60); `docs/memory/plan_fever_evidence_atom_20270101.md` (Phases 0–5 and HalluMix atom corpus implemented); `python tools/doc_check.py` clean (15 docs, 0 mismatches). No omission, alteration, or falsehood was found in a target result. Dated intermediate numbers are history: Target 5 reported 370/370 at that time, and Target 4 had 14 tests before they grew to 22. Inspection also found stale current-state lines: `CURRENT_STATUS.md` gave engine 370/370 in its "Contradictory stats resolved" row and in the program row, "(14 tests)" for `tools/test_atom_inputs.py`, "Targets 1-4 complete" in the document table, and "Phases 2–3 pending" for the plan in the document table; `evals/current/TruthEngine_Program.md` still said 370/370. Captured as OC-ORG-55 and fixed in this session.
2. **Statistics vs SITUATION — the situation is reduced, not removed.** Claim-word statistic (legacy FEVER manifest, 60 rows, 52 distinct relation keys): 24 fused relation keys / 5 multi-word modifiers → word manifest 18 / 3 overall (12 converted rows: 0 / 0; 48 not-yet-converted rows: 18 / 3). HalluMix atom manifest: 12 rows, 0 fused relation keys, 0 multi-word modifiers. Atom evidence targets: FEVER 22/61 (13 atom rows; 3 match then are demoted to UNKNOWN by Added Inapplicable Data; 10 decline, 1 `time conflict`); HalluMix 6 of 12 (5 match then demoted; 7 decline). Legacy receipts are unchanged (FEVER 23/60, HalluMix 11/12; word manifest 22/60). No accuracy improvement is claimed. Remaining limits: 48 FEVER claims not yet converted; 6 FEVER claims have no sentence-stated atom fact; `hallumix.parquet` is absent, so HalluMix atom KBs carry no DocText; arity >2 stays behind the C9 gate (72578 `Have`).
3. **Ideal Scene — approached more closely, point 13 NOT attained.** Point 13 asks that every claim be represented as a predicate-calculus atom built from single words. 12 of 60 FEVER claims are atom rows; 48 remain legacy; the claim-word statistic is 18 fused / 3 multi-word overall. Points 1–12 stay attained or have honest-decline paths. Primary statistic: 1 new outpoint case this session (OC-ORG-55); secondary statistic: 0 contradictory stat counts after the fix.
4. **Result — more closely approached.** (B) Commendation is assigned to the predicate-calculus program Targets 1–7 (hand sample, lexicon, atom schema, extraction contract, C atom matcher, evidence-atom pipeline, word re-baseline) for a measured reduction of fused words with receipts. Point 13 stays open. Continuation path (not part of this program): lexicographer extraction for the remaining 48 FEVER claims; atom evidence facts for the claims with none; decision D6 for arity >2; add `hallumix.parquet` and regenerate the HalluMix atom KBs.

## Reference — predicate calculus, evaluation, and lexical data (for a new session)

This section holds the context a new session needs. It records the user's predicate-calculus lecture (2027-01-01) and the lexicon plan. Where the lecture and the project differ (three-valued logic, time slot), the project rule is stated.

### The interpretation triple `I = <D, phi, pi>`

- `D` is the domain of individuals (entities in the world, or the output of a perceptual system).
- `phi` maps symbols to domain entities. The lecture example: `phone` → the phone object, `telephone` → the same phone object (one individual can have several names; `phi` is non-injective). The lecture describes `phi` as roughly the inverse of a classifier: a real-world object → symbol/label. In this project `phi` also fixes the single-word predicate symbol and its arity for each predicate word in a claim.
- `pi` is the predicate mapping. For every `n`-ary predicate symbol `P`, `pi(P)` is a truth function `D^n -> {true, false}`, equivalently a relation `pi(P) ⊆ D^n` (a set of `n`-tuples). Arity must match: an `n`-ary predicate is evaluated on `n`-tuples of domain elements. A 0-ary predicate is a proposition; propositional logic is the special case where all predicates are 0-ary. `pi` evaluates on domain individuals, not on the constant symbols themselves.
- `pi` is the actual relational truth in the world (or the output of a perceptual system). Symbols carry no intrinsic meaning; all evaluation happens on the domain side after the mapping.
- Lecture running example (2027-01-01):
  - Constants: `phone`, `pencil`, `telephone`. Predicates: `noisy/1` (unary), `left_of/2` (binary).
  - `phi`: `phone` → phone object; `telephone` → phone object (same individual); `pencil` → pencil object.
  - `pi`: `pi(noisy)(phone object) = true`; `pi(noisy)(pencil object) = false`; `pi(left_of)(phone object, pencil object) = true`; `pi(left_of)(phone object, phone object) = false`.
  - Ground atom evaluation has two steps: constants → domain elements via `phi`, then apply `pi`. `noisy(phone)` → true; `noisy(telephone)` → true (same object); `noisy(pencil)` → false; `left_of(phone, pencil)` → true; `left_of(phone, telephone)` → false.
- In this project, the KB is only a partial record of `pi`. An absent tuple gives UNKNOWN, not false (three-valued / open world). The lecture's closed-world rule (a clause is false only when the head is false and all body literals are true) is not the verdict rule here.
- In this project, a time-varying predicate has a named `time` argument: the claim time is compared with the fact record time (`ProvTime`) through `Before` / `ExpectedWindow`. Time points are entities in `D` (`T00..Tnn` in the KB).
- Our naming convention: one predicate symbol = one single-word lemma. `noisy` → unary predicate `Noisy`; `left_of` → binary predicate `Left` with the second argument in the slot `of`. A predicate symbol is atomic whatever its spelling; the one-word rule is our lexicon convention.

### Extension path (lecture, for later)

Ground atoms only for now. Not yet producible (paths known): variable assignments and substitutions, quantifiers (`forall`, `exists`), Herbrand interpretations (pure-symbol semantics used by Datalog engines), least Herbrand model / immediate-consequence operator `T_P`, closed-world vs open-world and negation-as-failure, unification, model theory beyond ground atoms, tensor/embedding semantics (Domingos-style tensor logic lifts `pi` to real-valued or probabilistic tensors), satisfaction/entailment algorithms over TL structures.

### What the lexical data must hold (Targets 1–5)

- **Word classes**: noun, verb, adjective, preposition, copula (`be`: `is`, `are`, `was`, `were` — no predicate), tense/temporal word, determiner, number. A word's class is chosen from the sentence context.
- **Lemma and inflections**: `was` / `were` / `is` / `are` → lemma `be`; plural and tense forms → one lemma; the lemma gives the predicate symbol.
- **Word sense**: homonyms get a sense ID and a short gloss (`minute` = time unit / small; `read` = present / past). The LLM proposes the sense from context at ingestion.
- **Predicate frames**: for each predicate symbol: arity, slot names (subject, object, named preposition slots), whether it has a `time` slot, and an example sentence.
- **Prepositions**: slot labels (`in`, `at`, `of`, `on`, ...), not predicate words.
- **Noun hypernym links**: minimal `IsA` / hypernym links for the nouns in the Target 1 sample (for `EntityClass` / `SlotClass` checks).
- **Modifier words**: an adjective or adverb used as a modifier becomes its own predicate (`noisy` → `Noisy(x)` conjoined to the atom). A temporal modifier such as `former` is a time condition.

**Proposed TL shape (Target 2 chooses the final parser-compatible form; in the TL parser an uppercase argument is a constant and a lowercase argument is a variable):**

```
LexWord(ACT, ACTRESS, NOUN).          % word form, lemma, word class
LexWord(WAS, BE, COPULA).             % tense/copula forms map to lemma BE
LexSense(SENSE_ACT_01, ACTRESS, person_who_acts).  % sense ID, lemma, gloss
LexFrame(ACTRESS, 1, person, time).   % predicate symbol, arity, slots (time = has time slot)
LexSlot(LOVES, 1, SUBJECT).           % named slot order
LexSlot(LOVES, 2, OBJECT).
LexPrep(IN, IN).                      % preposition word -> slot label
LexModifier(NOISY, NOISY, 1).         % modifier word -> predicate, arity
LexHypernym(ACTRESS, PERSON).         % noun -> hypernym
```

- **Claim record fields at ingestion**: context sentence, source, claim reference time, `pred` (one word), `lemma`, `sense`, `arity`, `slots` (slot label → one word), `time` (tense/time word or date), `mods` (modifier word → single-word predicate + slot value), entity constants (after `phi`). The LLM may propose these fields from context. It never outputs a verdict and never sees gold labels.
- **Refused by the validator**: fused CamelCase predicate names (`IsActress`, `BornIn`), multi-word slot values, slot count ≠ arity, a `time`-slot frame with no time.
- **Lexicon file location (decided in Target 2)**: `resources/data/lexicon.tl`; loaded in Layer 2 by the existing TL parser (no new dependency). Final shape: `LexWord(WORD, LEMMA, CLASS)`, `LexSense(SENSE_ID, LEMMA, GLOSS)`, `LexFrame(PRED, A<arity>, TIME|TIMELESS)`, `LexSlot(PRED, P<position>, SLOT_LABEL)`, `LexPrep(WORD, SLOT_LABEL)`, `LexModifier(WORD, PRED, A<arity>)`, `LexHypernym(NOUN, HYPERNYM)`, `LexCompound(PART, HEAD, COMPOUND)`, `LexTemporal(WORD, KIND)`. Numeric values are identifier tokens because TL fact arguments must be identifiers (OC-ORG-45).

### Mapping to `tl_lang.h` and `tensor_logic.h`

- `tensor_logic.h` is the math engine (tensors, embeddings, dense cores, bilinear joins, sparse relations, denoising). It is included by `tl_lang.h` and has no parser. `TlDB3` / `tl_db_query` (float scores) is the later tensor-logic path for graded truth; it is not used for the hard verdict path now.
- `tl_lang.h` is the language layer: lexer, `tl_parse` → `TlProgram`, AST, the fact KB (`TlKB`, `TlRelation`, `TlFact` with `n_args`), `tl_kb_load`, forward chaining, backward query (`tl_kb_match`, `tl_kb_query`, `tl_kb_query_bool`), contradiction scan. The truth engine includes `tl_lang.h` and reads a `TlKB` through `tl_kb_match`.

| Model part | Where it lives |
|---|---|
| Domain `D` (entities) | TL constant symbols and IDs in KB facts (`E00`, `T01`, ...) |
| `phi` (word → entity; predicate word → symbol + arity) | Manifest and extraction layer (Layer 3); synonyms and co-reference via `sem_synonymy` and `SameAs` |
| Predicate symbol `P` | TL relation name; facts `P(a1, ..., an).` |
| Named slots | Frame mapping: slot label → argument position (TL facts are positional) |
| `pi(P)` (relation on `D^n`) | Set of facts of relation `P` in `TlKB`; membership test `tl_kb_match(kb, "P", tuple, n, &cnt)` |
| Missing tuple | Not in KB → UNKNOWN (open world). Do not use `tl_kb_query_bool` to conclude false (it returns 0 for no answer and for error) |
| Arity | `TlFact.n_args`; a match compares the pattern length with `n_args`; `tl_lang.h` does not declare one arity per relation name, so the frame declares it and the validator and verifier decline `arity mismatch` |
| `time` slot | Claim `time` field compared with the fact `ProvTime(pid, Txx)` via `Before` / `BeforeC`; a frame may put time in the tuple as an extra argument `Txx` |
| Modifiers | Each is its own predicate: its own TL relation and facts (`Noisy(E00).`), conjoined in the claim, not stored in the KB |
| Copula and tense | No TL relation; the lexicon classifies the word; the content word gives the relation; tense fills `time` |
| Lexicon data | Plain TL facts (`LexFrame(ACTRESS, 1, person, time).`); the existing `tl_parse` handles any `name(args).` fact with any number of arguments; load into its own `TlKB` (prefix `Lex*`), separate from the world KB, so detectors do not scan lexicon relations |
| Derived facts | TL rules and forward chaining (as the KB already does for `BeforeC`) |

- `tl_lang.h` has no word class, word sense, arity declaration, three-valued open-world logic, or time slot. Those live in Layer 3 (lexicon and manifest) and in the Layer 2 verifier on top of `TlKB`.
- Parser limit for Target 2: TL identifiers are `[A-Za-z_][A-Za-z0-9_]*`. A multi-word value such as `tap dancer` must be written with an underscore in TL data. Target 1 shows which words need this and whether it counts as one symbol.
- In facts, argument names are stored as given; in rules, names that start with an uppercase letter are constants and the rest are variables (per `tl_lang.h`).

### Known unknowns to carry forward

- KU-1: best frame inventory for English verbs in this project. Target 1 (hand sample) is the probe.
- KU-2: how many of the 60 FEVER claims parse into single-word atoms without a full grammar. Not yet measured.
- KU-3: RESOLVED 2027-01-01 — final lexicon location and TL shape decided in Target 2 (`resources/data/lexicon.tl`; Lex* relations, own TlKB; A<n>/P<n> tokens).
- KU-4: RESOLVED 2027-01-01 — HalluMix receipt re-run from a fresh 12-claim extraction through template and adapter paths: 11/12; stored input artifacts under `evals/truth/hallumix/`.

---

---

## Verification (Skill 8)

- Each target has an acceptance checkable against artifacts on disk.
- First target is production (DS 43); the hand sample is the gate.
- Program targets come from the parent evaluation (fixes OC-ORG-40), not from chat intuition.
- Nothing in the program changes `resources/data/DataSeries(mostly cleaned).txt`.
- Status: APPROVED 2027-01-01 by the user; Targets 1–8 COMPLETE 2027-01-01; DS 31 result recorded; CLOSED and archived 2027-01-01.

---

## Revision History

| Date | Change |
|------|--------|
| 2027-01-01 | Created — PROPOSED program from full Data Series evaluation 2027-01-01; Ideal Scene point 13; 8 targets (Target 1 hand sample as gate) |
| 2027-01-01 | Basis and Targets 1, 3, 5 corrected per user review against the predicate-calculus lecture — `pi` as relation on `D^n` with arity check and entity-only evaluation; `phi` also fixes predicate symbol and arity; multi-word relation and modifier examples added (OC-ORG-42) |
| 2027-01-01 | Copula and tense rule added — copula adds no predicate; tense fills a named `time` slot on time-varying predicates; `ProvTime` join with `Before`/`ExpectedWindow`; named declines `time absent`/`time conflict`; `former` as a time condition; Targets 1, 3, 5 updated (OC-ORG-43) |
| 2027-01-01 | APPROVED by the user 2027-01-01; targets marked PENDING; added the reference section for a new session (interpretation triple, lecture running example, ground atom evaluation, extension path, lexical data plan, proposed TL lexicon shape, claim record fields, KUs) |
| 2027-01-01 | Added the mapping to `tl_lang.h` and `tensor_logic.h` under the reference section (domain, `phi`, predicate symbol, slots, `pi` facts, arity, `time`, modifiers, copula/tense, lexicon KB, parser limit) |
| 2027-01-01 | Target 1 COMPLETE — 12-claim hand-annotated word-level sample saved at `docs/memory/eval_words_sample_20270101.md`; all predicates single-word; 12 named KUs; edge-case rules that disappear listed; OC-ORG-44 captured (stale fused family names in Target 1 text) |
| 2027-01-01 | Target 3 COMPLETE — design §4.1b (claim atom + interpretation triple + copula/tense + three-valued logic + schema + pair-key mapping); ingest atom schema (`pred`, `arity`, `slots`, `time`, `mods`) with fused-CamelCase/slot-count/TIME-frame rejects; canonical key `atom_key()` (Python) / `truth_atom_key()` (C); sample manifest `evals/truth/words_sample/manifest.tsv` (12 Target 1 claims); engine 352/352; docs check clean |
| 2027-01-01 | Target 2 COMPLETE — lexicon as TL data: `resources/data/lexicon.tl` (word classes, lemmas/inflections, senses, 12 sample verb frames + slots, prepositions, modifiers, noun hypernyms, compound/temporal entries); Layer 2 `truth_lexicon_load()` / `truth_lexicon_lookup()`; 12-check test in `src/truth_engine_test.c` (engine 352/352); resources/data AGENTS + manifest updated; OC-ORG-45 captured (numeric TL fact args replaced by A<n>/P<n> tokens) |
| 2027-01-01 | Target 3 fresh-eyes review — simplified atom validation/key helpers in `tools/truth_ingest.py`, documented Target 5 C manifest extension in design §4.1b; verified sample manifest consistency and pipeline smoke tests (FEVER LLM re-emit 23/60, HalluMix 11/12, FEVER/HalluMix template paths 1/1, HalluMix adapter 1/1) |
| 2027-01-01 | Target 3 functionality check — restored acceptance of mapping/list `slots`/`mods`, `allow_absent`, and predicate punctuation normalization; kept the corrected arg2 fallback; added 12-claim HalluMix extraction artifacts (`extracted_claims.json`, `hallumix_template_sources.json`, `template/`) and fresh template+adapter run 11/12; Target 4 prep notes recorded (current template/validator v1 gaps) |
| 2027-01-01 | Target 4 COMPLETE — extraction contract v2 (ATOMS section `PRED | ARITY | SLOTS | TIME | MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT`), shared Target 3 atom validation, fused-name/multi-word rejects, LLM lexicographer role, context comment kept with record, homonym worked example `evals/truth/atom_template/`, persistent regression tests `tools/test_atom_inputs.py` (12 tests); legacy templates still validate; next step Target 5 |
| 2027-01-01 | Target 4 sense mechanism generalized — added optional `SENSES` section (`WORD | SENSE_ID | GLOSS`) for any word with multiple meanings; validator enforces declared/matching sense and required choice on multi-sense words, rejects unknown/wrong-word/duplicate senses; homonym minute/read is only one example; tests extended to arbitrary bank/spring (14 tests); OC-ORG-47 captured |
| 2027-01-01 | Target 5 COMPLETE — C verifier word-level atom matching: `TruthAtom`/`truth_atom_parse_fields`/`truth_atom_match` in Layer 2; lexicon frame/sense checks, named slot/entity/modifier/time matching, named declines (`unknown word`, `no sense`, `no frame fit`, `slot absent`, `predicate absent`, `time absent`, `time conflict`, `modifier absent`, `fused name rejected`); `truth_verify.c` extended manifest columns + lexicon + atom rows only, legacy row receipts unchanged; `sense` manifest column added; `T02` fused-name false positive fixed; engine 370/370; OC-ORG-48 captured; next step Target 6 |
| 2027-01-01 | Target 6 COMPLETE — `truth_fever.py words-manifest` emits `evals/truth/fever/manifest_words.tsv` (12 converted from Target 1 sample, 48 `not_yet_converted`); FEVER 23/60 → 22/60 (Wilson [27.09,50.98] → [25.62,49.32]; claim 54164 SUPPORTS → UNKNOWN; 12 atom declines from legacy evidence KBs); HalluMix 11/12; complementary eval re-run unchanged (LLM 29/60, NLI 39/60, symbolic 23/60, R1+R2 +1.67 pp); claim-word statistic 24 fused / 5 multi-word → 18 / 3 overall, converted subset 0 / 0; report `docs/memory/eval_target14_words_20270101.md`; OC-ORG-49 captured (stale current-status counts); next step Target 7 |
| 2027-01-01 | Evidence-KB conversion plan added — `docs/memory/plan_fever_evidence_atom_20270101.md` (PLAN ONLY; matching contract, per-claim map, phases, open decisions; 4/12 claims map by key, 8/12 need evidence re-extraction); OC-50 captured (stale outpoint count lines) |
| 2027-01-01 | Plan corrected to the emit pipeline: change `extracted_claims.json` atom fields and `truth_fever.py emit` (shared `emit_tl`), regenerate to `kb_words/`; standing rule "Generated KBs are never hand-edited" added to root `AGENTS.md`, `tools/AGENTS.md`, `evals/truth/fever/AGENTS.md`; OC-ORG-51 captured |
| 2027-01-01 | Plan rewritten after fresh-eyes review — scope expanded to FEVER, HalluMix, direct CSV/JSON, and template ATOMS; shared validator/emitter gaps G1–G10, shared mapper/validator phase, time `MentionText`, high-arity gate, HalluMix no-regression rule recorded; OC-ORG-52 captured |
| 2027-01-01 | Evidence-atom plan Phases 0/1/4/5 IMPLEMENTED — shared `map_atom_record` in `tools/truth_ingest.py` for direct CSV/JSON, template ATOMS, FEVER emit, and HalluMix emit; frame slot label/order validation; atom-only CSV/JSON; time `MentionText`; named arity>2 gate; nested `atom` block on evidence records (54164, 32958, 179029); `evals/truth/fever/kb_words/` + `manifest_words_kb.tsv` twice identical; 2 of 12 atom rows match then are demoted to UNKNOWN by Added Inapplicable Data; 10 decline; word manifest stays 22/60; legacy receipts unchanged; tests 20/20; OC-ORG-53 captured; Phases 2–3 pending |
| 2027-01-01 | Evidence-atom plan Phases 2/3 and HalluMix atom corpus COMPLETE — C wildcard for claim slot `-` (90589 declines `time conflict`); `words-manifest --split-coordination` (212317 = 2 rows, shared claim_id; atom manifest 61 rows); Phase 3 adds sentence-stated atom evidence only (53320 `Actor`+`Film`; other 6 have named no-fact reasons); 31 HalluMix lexicon frames (47 total); `claims_atoms.json`, `kb_atoms/`, `manifest_atoms.tsv`, `verify_summary_atoms.txt`; HalluMix emit no-parquet fallback; atom targets measured: FEVER 22/61 (3 matches demoted, 10 declines), HalluMix 6 of 12; legacy receipts stay 23/60, 22/60, 11/12; engine 372/372; tests 22/22 |
| 2027-01-01 | Target 7 COMPLETE — DS 31 Four Final Targets applied to the Sonnet critique program and recorded; program archived at `archive/programs/program_sonnet_critique_20261214.md`; OC-ORG-41 RESOLVED; `CURRENT_STATUS.md` updated; stale "Next step" paragraph fixed, OC-ORG-54 captured (corpus 67); next step Target 8 |
| 2027-01-01 | Target 8 COMPLETE — DS 31 Four Final Targets applied to this program: personal inspection MET (engine 372/372, tests 22/22, receipts checked); situation reduced (claim-word statistic 24/5 → 18/3 overall, 0/0 on 12 converted rows; HalluMix atom manifest 12 rows 0 fused); Ideal Scene point 13 approached more closely, NOT attained (12 of 60 FEVER claims are atom rows); commendation assigned to Targets 1–7; stale current-state lines fixed, OC-ORG-55 captured (corpus 68); program CLOSED and archived at `archive/programs/program_predicate_calculus_claims_20270101.md` |
