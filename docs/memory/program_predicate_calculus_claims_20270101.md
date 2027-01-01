# TruthEngine Program — Word-Level Claim Structure (Predicate-Calculus Atom)

**Date:** 2027-01-01  
**Status:** APPROVED 2027-01-01 — ready to start; no target started  
**Parent evaluation:** docs/memory/eval_full_data_evaluation_20270101.md  
**Branch:** `feature/predicate-calculus-claims`  
**Related:** docs/memory/program_sonnet_critique_20261214.md (Targets 1–13 complete; DS 31 closeout pending = OC-ORG-41)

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

### Target 1 — Hand-annotated word-level sample — PRODUCTION — PENDING

**Do:**
- [ ] Pick 12 claims from the 60 FEVER claims. Cover each family: a preposition relation (`CompetesInConference`, `StudiedAtSchool`, `BornInMonth`), a copula/property name (`IsFilm`, `IsActress`), an `AreFormer...` name (`AreFormerActresses`), a `Was...` name (`WasTapDancer`), a non-sentence relation (`StudentNumber`, `HasSpeakers`), and a plain verb relation.
- [ ] For each claim write: the sentence, the atom `P(t1..tn)` with the arity `n`, named slots (including the `time` slot where the frame has one), modifier conditions as separate predicates, the entity constants, and a short note that maps `D`, `phi`, `pi` for that claim — `pi(P)` as a set of entity tuples (for example `Left(phone, pencil)` in `pi(Left)`), evaluated on entities, not on words. For `WasTapDancer` and `AreFormerActresses`, write the claim reference time and the time condition; list any temporal word that does not fit a `time` slot (KU).
- [ ] Write the sample to `docs/memory/eval_words_sample_20270101.md` with a table per claim.
- [ ] List which edge-case rules disappear and which words do not fit any frame (named KUs).

**Acceptance:** 12 claims annotated; every predicate is one word; every other word is placed as constant, slot value, or modifier predicate; a mismatch list of "words that do not fit" exists. Report saved.

---

### Target 2 — Lexicon as TL data (first slice) — PRODUCTION — PENDING

**Do:**
- [ ] Define a TL lexicon file (recommended `resources/data/lexicon.tl`) for: word classes, lemmas and inflections, prepositions with names, minimal verb frames (for the verbs in the sample), minimal noun hypernym links (for the nouns in the sample).
- [ ] Load it in Layer 2 through the existing TL parser; no new dependency.
- [ ] Add a small test that reads the lexicon and returns lemma, class, and frame for sample words.
- [ ] Add the file to `resources/data/AGENTS.md` ownership and to the manifest if it becomes required runtime data.

**Acceptance:** lexicon file exists; Layer 2 loads it; test passes; sample words resolve to lemma + class + frame; engine tests still 340/340 (or the count is updated with the new tests in the same change).

---

### Target 3 — Claim atom schema and interpretation triple — PRODUCTION — PENDING

**Do:**
- [ ] Add a design doc section (TruthEngine_Design.md) that defines the claim atom: single-word predicate with fixed arity, ordered/named argument slots, the `time` slot for time-varying predicates, modifier conditions, and the mapping to `<D, phi, pi>` (`pi(P)` is a relation on `D^n`; evaluated on entities through `phi`, not on symbols; 0-ary predicates are propositions). State the copula and tense rule (copula adds no predicate; tense fills `time`; `ProvTime` join) and that the verdict engine keeps three-valued logic (UNKNOWN for absent facts), not the lecture's closed-world false.
- [ ] Extend the ingest schema and manifest: `pred`, `arity`, `slots`, `time`, `mods` (each mod = preposition/slot label + single-word constant or predicate). Reject a predicate or constant that is a fused CamelCase name, and reject a row whose slot count does not match the predicate arity. A row whose frame needs a `time` slot must carry one.
- [ ] Define how the Target 13 pair key maps onto the new schema. `Born__in` becomes predicate `Born` with slot `in`; nothing is dropped. Keep one canonical key function shared by Python and C.
- [ ] Emit a sample manifest for the 12 Target 1 claims.

**Acceptance:** design section exists; manifest sample carries single-word predicates and named slots; a legacy `rel`+`modifier` row converts without loss; no CamelCase predicate in the sample manifest.

---

### Target 4 — Extraction contract v2 (LLM lexicographer) — PRODUCTION — PENDING

**Do:**
- [ ] Update `tools/truth_extract_template.py` and `tools/truth_extract_validate.py`: predicate field is one word; slot fields carry preposition label plus one-word value; optional sense field holds the chosen word sense; context sentence kept with the record.
- [ ] Validator rejects fused names (`IsActress`, `BornIn`) and multi-word slot values, with a clear error.
- [ ] Document the LLM role in the template contract: it proposes tokens, lemmas, classes, senses, and roles from context; it never outputs a verdict and never has access to gold labels.
- [ ] Write one worked example record for a homonym pair (`minute` / `read`) to show the sense field.

**Acceptance:** validator rejects a fused-name fixture and accepts a single-word atom fixture; template shows the new fields; worked homonym example exists.

---

### Target 5 — C verifier word-level matching — PRODUCTION — PENDING

**Do:**
- [ ] Update `src/truth_verify.c` to match on predicate lemma, arity, and named slots; compare slot values as entities (through `phi`/synonymy) and modifier conditions as their own predicates. Evaluation runs on entities, not word strings. For the `time` slot, compare the claim time with the fact record time (`ProvTime`) through `Before` and `ExpectedWindow`; add named decline paths `time absent` and `time conflict`.
- [ ] Keep a named decline path for every miss: unknown word, no sense, no frame fit, slot absent, predicate absent.
- [ ] Add engine tests for: `Born` + slot `in` + `NYC` matches; `Born` + slot `at` + `NYC` does not match the `in` fact and does not flip; `Competes` + `in`/`conference` compares at the conference constant; an arity mismatch is declined, not matched; a fused-name input is rejected, not split silently; a `WasTapDancer` claim against a fact with no record time declines with `time absent` and UNKNOWN, not false.
- [ ] Keep the Target 11 `--disable` mask and confidence tiers working.

**Acceptance:** new tests pass; engine acceptance count updated and reported; old FEVER/HalluMix flow still runs; no silent fallback that hides a parse decline.

---

### Target 6 — Re-baseline FEVER, HalluMix, and the standing complementary eval — PRODUCTION — PENDING

**Do:**
- [ ] Re-emit the 60 FEVER claims with the new schema where the extraction sample supports it; mark the rest as not yet converted.
- [ ] Run `bin_truth_verify.exe` on FEVER and HalluMix; record accuracy with Wilson CI.
- [ ] Re-run the standing Target 12 complementary eval (`python tools/complementary_eval.py llm`, then `analyze`) per the user directive of 2027-01-01.
- [ ] Report the claim-word statistic: fused relation keys and multi-word modifiers before and after (target 0 for converted claims).

**Acceptance:** report `docs/memory/eval_target14_words_20270101.md` (name at start) carries the before/after accuracy, CIs, complementary-eval result, and claim-word counts. No claim of improvement without the measured number.

---

### Target 7 — Close the Sonnet critique program per DS 31 and archive it — PRODUCTION — PENDING

**Do:**
- [ ] Apply the Four Final Targets (DS 31) to `docs/memory/program_sonnet_critique_20261214.md` and record the result.
- [ ] Move the program to `archive/programs/` per the archive convention and update `CURRENT_STATUS.md`.
- [ ] Resolve OC-ORG-41 in `docs/memory/outpoint_exemplars.md` (append the resolution note; keep the case text).

**Acceptance:** DS 31 result line in the program; archive copy exists; OC-ORG-41 marked RESOLVED; status doc updated.

---

### Target 8 — Four Final Targets (DS 31) — PENDING

1. **Verify from personal inspection** of the existing evidence or the scene itself that every target in this program has been fully done without omission, alteration, falsehood, or exaggerated reports.
2. **Look at current statistics** and the results of the inspection and the SITUATION of the parent evaluation, and see if the situation is no longer a threat (point 13 approached or attained; claim-word statistic down).
3. **Look again at the IDEAL SCENE** (all 13 points). Then look at the two targets above and further investigate and see if the Ideal Scene has now been approached more closely or attained.
4. **(A)** If the three targets above do not show a favorable approach toward or attainment of the Ideal Scene, gather new data, investigate further, and REEVALUATE. **(B)** If the Ideal Scene has been more closely approached or attained, assign commendations or awards.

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
- **Lexicon file location**: proposed `resources/data/lexicon.tl`; owned by Target 2; loaded in Layer 2 by the existing TL parser (no new dependency).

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
- KU-3: final lexicon layer location and TL shape (`resources/data/lexicon.tl` proposed; Target 2 decides).
- KU-4: HalluMix receipt (11/12) was not re-run on 2027-01-01; stored receipt, Medium confidence.

---

---

## Verification (Skill 8)

- Each target has an acceptance checkable against artifacts on disk.
- First target is production (DS 43); the hand sample is the gate.
- Program targets come from the parent evaluation (fixes OC-ORG-40), not from chat intuition.
- Nothing in the program changes `resources/data/DataSeries(mostly cleaned).txt`.
- Status: APPROVED 2027-01-01 by the user; no target started.

---

## Revision History

| Date | Change |
|------|--------|
| 2027-01-01 | Created — PROPOSED program from full Data Series evaluation 2027-01-01; Ideal Scene point 13; 8 targets (Target 1 hand sample as gate) |
| 2027-01-01 | Basis and Targets 1, 3, 5 corrected per user review against the predicate-calculus lecture — `pi` as relation on `D^n` with arity check and entity-only evaluation; `phi` also fixes predicate symbol and arity; multi-word relation and modifier examples added (OC-ORG-42) |
| 2027-01-01 | Copula and tense rule added — copula adds no predicate; tense fills a named `time` slot on time-varying predicates; `ProvTime` join with `Before`/`ExpectedWindow`; named declines `time absent`/`time conflict`; `former` as a time condition; Targets 1, 3, 5 updated (OC-ORG-43) |
| 2027-01-01 | APPROVED by the user 2027-01-01; targets marked PENDING; added the reference section for a new session (interpretation triple, lecture running example, ground atom evaluation, extension path, lexical data plan, proposed TL lexicon shape, claim record fields, KUs) |
| 2027-01-01 | Added the mapping to `tl_lang.h` and `tensor_logic.h` under the reference section (domain, `phi`, predicate symbol, slots, `pi` facts, arity, `time`, modifiers, copula/tense, lexicon KB, parser limit) |
