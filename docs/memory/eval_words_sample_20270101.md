# TruthEngine — Word-Level Claim Sample (Program Target 1)

**Date:** 2027-01-01
**Created:** 2027-01-01
**Revised:** 2027-01-01
**Program:** archive/programs/program_predicate_calculus_claims_20270101.md — Target 1 (hand-annotated sample, gate)
**Status:** Target 1 sample — 12 claims annotated

---

## Purpose

This is the gate artifact for the word-level claim-structure program (Ideal Scene point 13). It hand-annotates 12 of the 60 FEVER claims as predicate-calculus atoms built from single words. It tests whether the atom shape (`P(t1..tn)` with one-word predicate, named slots, separate modifier predicates, and the interpretation triple `<D, phi, pi>`) works on real claims before any code or lexicon is built.

The sample covers these claim families:

| Family | Claims |
|--------|--------|
| Preposition relation | 32958 (`Competes` + `in`), 179029 (`Studied` + `at`), 90589 (`Born` + `in`) |
| Copula / property name | 54164 (`IsActress`), 53320 (`IsFilmActor`) |
| `AreFormer...` name | 212317 (`AreFormerChildArtists`) |
| `Was...` name | 43608 (`WasTapDancer`) |
| Non-sentence relation | 100038 (`StudentNumber`), 72578 (`HasSpeakers` + `in`) |
| Plain verb relation | 22195 (`Worked` + `with`), 55444 (`Sells`), 119875 (`Nominated` + `for`) |

Gold labels (`evals/truth/fever/subset.jsonl`) are recorded for traceability only. They did not shape the annotation (standing rule: no label tuning).

## Reading Rules Used in This Sample

- **Predicate `P`** is one word (a lemma). The words `is`, `are`, `was`, `were`, `has`, `have`, `been` are copula, tense, or aspect words. A copula adds no predicate. Auxiliary `be` adds no predicate. The content word gives the predicate.
- **Prepositions** (`in`, `at`, `with`, `for`, `of`, `on`, ...) label slots or relations. They are not part of a predicate name.
- **Time-varying predicates** get a fixed `time` argument slot. A time point is an entity in `D`. The frame arity `n` includes the `time` slot when the frame has one. Timeless predicates have no `time` slot.
- **Modifier words** (an adjective, noun, or adverb used as a modifier) become their own predicate (for example `Film(x)` in "film actor").
- **Entity constants** are the entities in `D` that `phi` maps the claim's name words to. A multi-word proper name maps to one entity through `phi` (non-injective; co-reference allowed).
- **`pi(P)`** is a relation on `D^n`: a set of entity `n`-tuples. The claim asserts `phi(name words)` tuples belong to `pi(P)`. `pi` is evaluated on entities, not on word strings.
- **KB** records only part of `pi`. An absent tuple gives UNKNOWN, not false.
- Absent time value or exact time gives a named decline (`time absent`), not false.

---

## Claim 1 — 22195

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Snoop Dogg worked with Jewell. |
| Predicate `P` (lemma) | `Work` (word `worked`, past) |
| Arity `n` | 3 |
| Atom | `Work(subject, with, time)` |
| Named slots | `subject` = `snoop_dogg`; `with` = `jewell`; `time` = past (tense `worked`; exact time absent) |
| Modifier conditions | none |
| Entity constants | "Snoop Dogg" → `snoop_dogg`; "Jewell" → `jewell` |
| Words placed | `Snoop Dogg` constant; `worked` predicate; `with` slot label; `Jewell` constant |
| D, phi, pi | `D` holds `snoop_dogg`, `jewell`, time points. `phi`: "Snoop Dogg" → `snoop_dogg`; "Jewell" → `jewell`; "worked" → predicate symbol `Work` (arity 3). `pi(Work)` is a set of (entity, entity, time) triples. Claim asserts `(snoop_dogg, jewell, t_ref) ∈ pi(Work)`. |
| KB note | KB has no `Work` fact (Mention only). Tuple absent from the KB record → UNKNOWN. |

## Claim 2 — 179029

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Steve Ditko studied at school. |
| Predicate `P` (lemma) | `Study` (word `studied`, past) |
| Arity `n` | 3 |
| Atom | `Study(subject, at, time)` |
| Named slots | `subject` = `steve_ditko`; `at` = `school`; `time` = past (tense `studied`; exact time absent) |
| Modifier conditions | none |
| Entity constants | "Steve Ditko" → `steve_ditko`; "school" → `school` (class-level entity) |
| Words placed | `Steve Ditko` constant; `studied` predicate; `at` slot label; `school` slot value |
| D, phi, pi | `D` holds `steve_ditko`, `school`, time points. `phi`: "Steve Ditko" → `steve_ditko`; "school" → `school`; "studied" → `Study` (arity 3). `pi(Study)` is a set of (entity, entity, time) triples. Claim asserts `(steve_ditko, school, t_ref) ∈ pi(Study)`. |
| KB note | Legacy relation `Studied__at_school(E00, E02)` (fused slot label `at school`). New form: predicate `Study`, slot label `at`, value `school`. |
| KU | Generic "school" is a class-level slot value (KU-W10). |

## Claim 3 — 90589

| Field | Value |
|-------|-------|
| Gold (evaluation only) | REFUTES |
| Sentence | Francis I of France was born in December. |
| Predicate `P` (lemma) | `Born` (word `born`; `was` is copula/tense, no predicate) |
| Arity `n` | 3 |
| Atom | `Born(subject, in, time)` |
| Named slots | `subject` = `francis_i`; `in` = absent (this `in` PP is a time, not a place); `time` = `december` (month entity; past tense `was born`) |
| Modifier conditions | none |
| Entity constants | "Francis I of France" → `francis_i` (name-internal `of France` is inside the name); "December" → `december` |
| Words placed | `Francis I of France` constant; `was` copula/tense (no predicate); `born` predicate; `in` slot label for the time PP; `December` slot value |
| D, phi, pi | `D` holds `francis_i`, `december`, time points. `phi`: "Francis I of France" → `francis_i`; "December" → `december`; "born" → `Born` (arity 3). `pi(Born)` is a set of (entity, place-or-absent, time) triples. Claim asserts `(francis_i, -, december) ∈ pi(Born)`. |
| KB note | Legacy `Born__on(E00, E01, T00)`. New form: predicate `Born`, slot `in` (absent here), `time` = `december`. |
| KU | KU-W6 (name-internal `of`), KU-W11 (month PP fills `time`, not `in`). |

## Claim 4 — 54164

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Janet Leigh was an actress. |
| Predicate `P` (lemma) | `Actress` (content word `actress`; `was` is copula/tense, no predicate) |
| Arity `n` | 2 |
| Atom | `Actress(subject, time)` |
| Named slots | `subject` = `janet_leigh`; `time` = past (tense `was`; exact time absent) |
| Modifier conditions | none |
| Entity constants | "Janet Leigh" → `janet_leigh` |
| Words placed | `Janet Leigh` constant; `was` copula/tense (no predicate); `an` determiner (discarded); `actress` predicate |
| D, phi, pi | `D` holds `janet_leigh`, time points. `phi`: "Janet Leigh" → `janet_leigh`; "actress" → `Actress` (arity 2). `pi(Actress)` is a set of (entity, time) pairs. Claim asserts `(janet_leigh, t_ref) ∈ pi(Actress)`. |
| KB note | Legacy `IsActress(E00)` (arity 1, fused copula `Is` + property). New form: `Actress(E00, t)`. |
| Edge | The `Is` prefix disappears. |

## Claim 5 — 53320

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Sean Penn is a film actor. |
| Predicate `P` (lemma) | `Actor` (content word `actor`; `is` is copula/tense, no predicate) |
| Arity `n` | 2 |
| Atom | `Actor(subject, time)` with modifier `Film(subject)` |
| Named slots | `subject` = `sean_penn`; `time` = present (tense `is`; exact time absent) |
| Modifier conditions | `Film(sean_penn)` — `film` is a noun modifier, its own unary predicate |
| Entity constants | "Sean Penn" → `sean_penn` |
| Words placed | `Sean Penn` constant; `is` copula/tense (no predicate); `a` determiner (discarded); `film` modifier predicate; `actor` predicate |
| D, phi, pi | `D` holds `sean_penn`, time points. `phi`: "Sean Penn" → `sean_penn`; "actor" → `Actor` (arity 2); "film" → `Film` (arity 1). `pi(Actor)` is a set of (entity, time) pairs; `pi(Film)` is a set of entities. Claim asserts `(sean_penn, t_ref) ∈ pi(Actor)` and `sean_penn ∈ pi(Film)`. |
| KB note | Legacy `IsFilmActor(E00)` (arity 1, fused copula + modifier + noun). New form: `Actor(E00, t)` + modifier `Film(E00)`. |
| Edge | No fused `IsFilmActor`; the modifier stays separate from the KB. |

## Claim 6 — 212317

| Field | Value |
|-------|-------|
| Gold (evaluation only) | REFUTES |
| Sentence | Mary-Kate Olsen and Ashley Olsen are former child artists. |
| Predicate `P` (lemma) | `Artist` (content word `artists`; `are` is copula/tense, no predicate) |
| Arity `n` | 2 per atom |
| Atom | `Artist(mary_kate_olsen, time)` and `Artist(ashley_olsen, time)` (coordination `and` splits into two atoms) |
| Named slots | `subject` = `mary_kate_olsen` / `ashley_olsen`; `time` = present (tense `are`; claim reference time = present, exact time absent) |
| Modifier conditions | `Child(mary_kate_olsen)`, `Child(ashley_olsen)` — `child` is a modifier word, its own unary predicate |
| Entity constants | "Mary-Kate Olsen" → `mary_kate_olsen`; "Ashley Olsen" → `ashley_olsen` |
| Time condition | `former` — the property (`Artist` + `Child`) held at some past time `t' < t_ref` and does not hold at the claim reference time `t_ref` (present) |
| Claim reference time | present (`are`); no explicit time point |
| Words placed | Both names constants; `and` coordination; `are` copula/tense (no predicate); `former` time condition; `child` modifier predicate; `artists` predicate |
| D, phi, pi | `D` holds `mary_kate_olsen`, `ashley_olsen`, time points. `phi`: both names → their entities; "artist" → `Artist` (arity 2); "child" → `Child` (arity 1). `pi(Artist)` is a set of (entity, time) pairs; `pi(Child)` is a set of entities. The claim asserts there is a past `t'` with both entities in `pi(Artist)` at `t'` and in `pi(Child)`, and neither in `pi(Artist)` at `t_ref`. |
| KB note | Legacy `AreFormerActresses(E00, E01)` with `ProvTime(P0001, T00)` — fused `AreFormer` + noun `Actress`. New form: predicate `Artist` + `former` time condition + `Child` modifier. |
| KU | KU-W2 (`former` needs two time points; it does not fit a single `time` slot). |

## Claim 7 — 43608

| Field | Value |
|-------|-------|
| Gold (evaluation only) | REFUTES |
| Sentence | Magic Johnson was a tap dancer. |
| Predicate `P` (lemma) | `Dancer` (content word `dancer`; `was` is copula/tense, no predicate) |
| Arity `n` | 2 |
| Atom | `Dancer(magic_johnson, time)` (modifier undecided — see KU) |
| Named slots | `subject` = `magic_johnson`; `time` = past (tense `was`; claim reference time = past, exact time absent) |
| Modifier conditions | `tap` — compound-noun first element. Cannot be a plain unary predicate (`Tap(magic_johnson)` would mean the person is "tap"). Candidate: lexical compound class `tap_dancer` (one entity/class symbol with underscore), or a compound-noun frame. KU-W1. |
| Entity constants | "Magic Johnson" → `magic_johnson` |
| Time condition | `was` = the property held at some past time; claim reference time = past, unspecified |
| Words placed | `Magic Johnson` constant; `was` copula/tense (no predicate); `a` determiner (discarded); `tap` compound-noun modifier (KU-W1); `dancer` predicate |
| D, phi, pi | `D` holds `magic_johnson`, time points. `phi`: "Magic Johnson" → `magic_johnson`; "dancer" → `Dancer` (arity 2). `pi(Dancer)` is a set of (entity, time) pairs. Claim asserts `(magic_johnson, t_ref) ∈ pi(Dancer)` (with the `tap` condition if the compound is resolved). |
| KB note | Legacy `WasTapDancer(E00)` fused copula + compound noun. KB has no `Dancer`/`TapDancer` fact and no record time for one. Per Target 5: the claim must decline with `time absent` and give UNKNOWN, not false. |
| KU | KU-W1 (compound noun `tap dancer`); KU-W2 (past reference time unspecified). |

## Claim 8 — 100038

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Ripon College's student number totaled in at around 840. |
| Predicate `P` (lemma) | `Total` (word `totaled`, past) |
| Arity `n` | 3 |
| Atom | `Total(subject, at, time)` |
| Named slots | `subject` = `ripon_student_number` (the quantity named by "Ripon College's student number"); `at` = `840`; `time` = past (tense `totaled`; exact time absent) |
| Modifier conditions | `around` — approximation hedge on the number 840; `student` — noun modifier inside the subject nominal; `'s` — possessive marks `ripon_college` as possessor of the subject quantity |
| Entity constants | "Ripon College" → `ripon_college`; "student number" → quantity entity `ripon_student_number` (or `student_number` related to `ripon_college` by possessor); "840" → `840` (number entity) |
| Words placed | `Ripon College` constant; `'s` possessive (subject nominal); `student` noun modifier (subject nominal); `number` subject-nominal head; `totaled` predicate; `in` phrasal-verb particle (KU-W4); `at` slot label; `around` approximation modifier; `840` slot value |
| D, phi, pi | `D` holds `ripon_college`, `ripon_student_number`, `840`, time points. `phi`: "Ripon College's student number" → `ripon_student_number`; "840" → `840`; "totaled" → `Total` (arity 3). `pi(Total)` is a set of (entity, entity, time) triples. Claim asserts `(ripon_student_number, 840, t_ref) ∈ pi(Total)`. |
| KB note | Legacy `StudentNumber(E00, E01)` (fused noun phrase as relation name; arity 2). New form: predicate `Total`, slot `at`, possessor in the subject nominal. |
| KU | KU-W4 (phrasal verb `total in`, hedge `around`), KU-W5 (possessive `'s` and compound nominal `student number`). |

## Claim 9 — 72578

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | The Greek language has speakers in Albania. |
| Predicate `P` (lemma) | `Have` (word `has`, present) |
| Arity `n` | 4 |
| Atom | `Have(subject, object, in, time)` |
| Named slots | `subject` = `greek_language`; `object` = `speaker`; `in` = `albania`; `time` = present (tense `has`; exact time absent) |
| Modifier conditions | none (plural `speakers` → lemma `speaker`; `Greek` is part of the entity name "Greek language") |
| Entity constants | "Greek language" → `greek_language`; "speakers" → `speaker` (class/plural entity); "Albania" → `albania` |
| Words placed | `The` determiner (discarded); `Greek language` constant; `has` predicate; `speakers` slot value (lemma `speaker`); `in` slot label; `Albania` slot value |
| D, phi, pi | `D` holds `greek_language`, `speaker`, `albania`, time points. `phi`: "Greek language" → `greek_language`; "speakers" → `speaker`; "Albania" → `albania`; "has" → `Have` (arity 4). `pi(Have)` is a set of (entity, entity, entity, time) tuples. Claim asserts `(greek_language, speaker, albania, t_ref) ∈ pi(Have)`. |
| KB note | Legacy `HasSpeakers__in(E00, E02)` (fused `Has` + noun + slot). New form: predicate `Have`, object `speaker`, slot `in` = `albania`. |
| KU | KU-W12 (light-verb `have` + noun phrase as a frame choice). |

## Claim 10 — 55444

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Topman sells clothing. |
| Predicate `P` (lemma) | `Sell` (word `sells`, third-person present) |
| Arity `n` | 3 |
| Atom | `Sell(subject, object, time)` |
| Named slots | `subject` = `topman`; `object` = `clothing`; `time` = present (tense `sells`; exact time absent) |
| Modifier conditions | none |
| Entity constants | "Topman" → `topman`; "clothing" → `clothing` (class-level entity) |
| Words placed | `Topman` constant; `sells` predicate; `clothing` slot value |
| D, phi, pi | `D` holds `topman`, `clothing`, time points. `phi`: "Topman" → `topman`; "clothing" → `clothing`; "sells" → `Sell` (arity 3). `pi(Sell)` is a set of (entity, entity, time) triples. Claim asserts `(topman, clothing, t_ref) ∈ pi(Sell)`. |
| KB note | Legacy `Sells(E00, E01)` (arity 2, no time). New form: `Sell(E00, E01, t)`. |

## Claim 11 — 119875

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | Liam Neeson has been nominated for a Golden Globe Award. |
| Predicate `P` (lemma) | `Nominate` (word `nominated`, past participle; `has been` is auxiliary and passive `be`, no predicate) |
| Arity `n` | 3 |
| Atom | `Nominate(subject, for, time)` |
| Named slots | `subject` = `liam_neeson`; `for` = `golden_globe_award`; `time` = present perfect (`has been` + participle; exact time absent) |
| Modifier conditions | none |
| Entity constants | "Liam Neeson" → `liam_neeson`; "Golden Globe Award" → `golden_globe_award` |
| Words placed | `Liam Neeson` constant; `has been` auxiliary/tense (no predicate); `nominated` predicate; `for` slot label; `a` determiner (discarded); `Golden Globe Award` constant |
| D, phi, pi | `D` holds `liam_neeson`, `golden_globe_award`, time points/intervals. `phi`: "Liam Neeson" → `liam_neeson`; "Golden Globe Award" → `golden_globe_award`; "nominated" → `Nominate` (arity 3). `pi(Nominate)` is a set of (entity, entity, time) triples. Claim asserts `(liam_neeson, golden_globe_award, t_ref) ∈ pi(Nominate)`. |
| KB note | Legacy `Nominated__for(E00, E02)` (arity 2, no time). New form: `Nominate(E00, E02, t)`. |
| KU | KU-W3 (present perfect passive aspect needs an interval, not a single time point). |

## Claim 12 — 32958

| Field | Value |
|-------|-------|
| Gold (evaluation only) | SUPPORTS |
| Sentence | The New York Knicks compete in the Eastern Conference of the National Basketball Association. |
| Predicate `P` (lemma) | `Compete` (word `compete`, present) |
| Arity `n` | 3 |
| Atom | `Compete(subject, in, time)` |
| Named slots | `subject` = `new_york_knicks`; `in` = `eastern_conference`; `time` = present (tense `compete`; exact time absent) |
| Modifier conditions | none (the trailing `of the National Basketball Association` is inside the entity name "Eastern Conference of the National Basketball Association" → `eastern_conference`; alternative `Of` relation noted below) |
| Entity constants | "The New York Knicks" → `new_york_knicks`; "Eastern Conference of the National Basketball Association" → `eastern_conference` |
| Words placed | `The` determiner (discarded); `New York Knicks` constant; `compete` predicate; `in` slot label; `Eastern Conference of the National Basketball Association` constant (internal `of` inside the name) |
| D, phi, pi | `D` holds `new_york_knicks`, `eastern_conference`, `national_basketball_association`, time points. `phi`: "New York Knicks" → `new_york_knicks`; "Eastern Conference ..." → `eastern_conference`; "compete" → `Compete` (arity 3). `pi(Compete)` is a set of (entity, entity, time) triples. Claim asserts `(new_york_knicks, eastern_conference, t_ref) ∈ pi(Compete)`. |
| KB note | Legacy `Competes__in(E00, E01)` plus `Member__of(E00, E02)`. New form: predicate `Compete`, slot `in` = `eastern_conference`. |
| KU | KU-W6 (choice: internal `of` inside the proper name, not a separate `Of` relation). |

---

## Edge-Case Rules That Disappear

With the word-level atom, these legacy rules and names are no longer needed:

1. **`Is`-prefixed copula relations** (`IsActress`, `IsFilmActor`, `IsGhibliFilm`, `IsAmericanMusician`, `IsDoctor`, ...). A copula adds no predicate. The content word is the predicate (`Actress`, `Actor`, ...).
2. **`Was...` names** (`WasTapDancer`, `WasPrimeMinister`). Copula/tense is handled by the `time` slot; the content noun/verb is the predicate (`Dancer`, `PrimeMinister`).
3. **`AreFormer...` names** (`AreFormerActresses`, `AreFormerChildArtists`). Copula/tense is the `time` slot; `former` is a time condition; `child` is a modifier predicate.
4. **`Has...` names** (`HasSpeakers`, `HasCast`, `HasArms`). Verb `Have` + object slot value, or a content predicate (`Cast`, `Arm`), as the frame decides.
5. **Preposition-fused names** (`CompetesInConference`, `StudiedAtSchool`, `BornInMonth`). Predicate + preposition slot label + one-word slot value (`Compete` + `in` + `conference`; `Study` + `at` + `school`; `Born` + `in`/`time` + `december`).
6. **Target 13's first-preposition split and `Born__in` pair key.** The key becomes (predicate lemma, arity, ordered slot labels). Nothing is dropped; the slot label carries the former modifier.
7. **CamelCase multi-word relation keys** (`DirectorialDebut`, `BestSellingSingle`, `StudentNumber`, ...). Each must be re-analyzed into one-word predicate + slots/constants, or recorded as a KU when no single word carries the relation.
8. **Copula/tense special cases** (OC-43). They are now a normal property of the frame (`time` slot).

## Words That Do Not Fit Any Frame (Named KUs)

| KU | Word(s) / claim | Why it does not fit | Path |
|----|-----------------|---------------------|------|
| KU-W1 | `tap dancer` (43608) | Compound noun. A unary modifier `Tap` would say the person is "tap"; a single predicate `TapDancer` is a fused two-word name. | Lexicon compound-noun entry (`tap_dancer` with underscore) or a modifier frame with a `dance` relation. Target 2 decides. |
| KU-W2 | `former` (212317) | Needs two time points: held at some `t' < t_ref` and not held at `t_ref`. Does not fit one `time` slot. | Add a time-condition predicate later; record as named condition now. |
| KU-W3 | `has been nominated` (119875) | Present perfect passive aspect is an interval, not one time point. | Interval entity or perfect aspect frame in the lexicon (Target 2). |
| KU-W4 | `totaled in at`, `around` (100038) | Phrasal verb `total in` + approximation hedge on a number. No frame yet. | Named KU; phrasal-verb entry and hedge policy needed. |
| KU-W5 | `'s` possessive (100038) | Possessive `'s` in "Ripon College's student number" is not defined as a slot/relation label. | Named KU; choose possessor slot label or `Of`/`Possess` relation in Target 2. |
| KU-W6 | Name-internal `of` (90589, 32958) | Boundary between a proper-name internal preposition and a real `of` relation is not defined. | Named KU; lexicon marks named-entity boundaries. |
| KU-W7 | `and` coordination (212317) | Coordination splits into two atoms; no coordination rule is defined. | Named KU; simple binary coordination policy later. |
| KU-W8 | Noun-noun compounds (`film actor`, `student number`, `tap dancer`) | Which compounds decompose into a modifier predicate and which are lexicalized entities is not defined. | Named KU; dictionary policy in Target 2. |
| KU-W9 | Determiners and inflection (`a`, `an`, `the`; `speakers`, `artists`, `sells`) | Classes exist in the plan but are not in a lexicon yet. | Target 2 lexicon (`LexWord`). |
| KU-W10 | Class-level slot values (`school`, `clothing`, `speaker`) | How class-level entities are checked against `EntityClass`/`SlotClass` is not defined. | Target 2 / Target 5. |
| KU-W11 | Month as time value via `in` (90589) | Choice made: `in December` fills the `time` slot (time entity), not the `in` place slot. Confirm in Target 2. | Target 2 lexicon frame. |
| KU-W12 | Light verb `has speakers` (72578) | Choice made: `Have` + object `speaker`; whether light-verb constructions get their own frames is a lexicographer choice. | Target 2. |

## Sample Summary

- 12 claims annotated (Target 1 acceptance: 12 claims annotated).
- Every predicate is one word: `Work`, `Study`, `Born`, `Actress`, `Actor`, `Artist`, `Dancer`, `Total`, `Have`, `Sell`, `Nominate`, `Compete`.
- Every other word is placed as entity constant, slot value, slot label, copula/tense, determiner, or modifier predicate (or listed in the KU table when it does not fit).
- 12 named KUs (KU-W1 to KU-W12) list words that do not fit a frame.
- Legacy fused relation keys in the sample: `IsActress`, `IsFilmActor`, `AreFormerActresses`/`AreFormerChildArtists`, `WasTapDancer`, `StudentNumber`, `HasSpeakers__in`, `Competes__in`, `Studied__at_school`, `Born__in_month`/`Born__on`, `Nominated__for`, `Sells`, `Worked__with`. Each converts to a single-word predicate with named slots.
- Faithfulness notes: KB legacy relations have no `time` argument or have fused names; Target 3/5 define the conversion and decline paths. No verdict was changed or inferred from gold labels.

## Verification

- [x] 12 claims annotated from the 60 FEVER claims, one table per claim.
- [x] All required families covered (preposition, copula/property, `AreFormer...`, `Was...`, non-sentence relation, plain verb).
- [x] Every predicate is one word.
- [x] Every other word is placed as constant, slot value, modifier predicate, or listed in the KU table.
- [x] `WasTapDancer` (43608) and `AreFormerActresses` (212317) carry claim reference time and time condition; temporal words that do not fit a `time` slot are listed (KU-W2, KU-W3).
- [x] Edge-case rules that disappear and words that do not fit any frame are listed.
- [x] `<D, phi, pi>` mapped per claim; `pi(P)` written as entity tuples.

---

**End of eval_words_sample_20270101.md**
