# TruthEngine — Evaluation: Atom Evidence Facts for the Remaining 48 FEVER Claims (2027-01-01)

**Date:** 2027-01-01
**Created:** 2027-01-01
**Revised:** 2027-01-01

## Objective

Convert the atom evidence facts for the remaining 48 FEVER claims through
`truth_fever.py emit --atom-evidence`, regenerate the atom target, and measure
whether the word-manifest score improves from 20/60.

## What changed

Source artifact: `evals/truth/fever/extracted_claims.json`. Facts were added
only from the attached evidence sentences (C1, C5, C6, C8). No gold labels were
used to choose a fact.

13 atom evidence records were added for 9 of the 48 remaining claims:

| Claim | Added atom evidence record(s) | Source sentence fact |
|---|---|---|
| 203610 | `Filmed(subject=sugarland_express; in=san_antonio; past)`, `Film(subject=sugarland_express; timeless)` | "Other scenes were filmed in San Antonio, ..." |
| 20694 | `Build(subject=mount_rushmore; by=gutzon_borglum; past)` | "The sculptor, Gutzon Borglum, ... oversaw the execution ..." |
| 37768 | `Musician(subject=danny_brown; present)`, `American(subject=danny_brown; present)` | "... is an American rapper, songwriter and actor." |
| 25458 | `Release(subject=pluto_nash; 2002)` | "The Adventures of Pluto Nash is a 2002 ... film ..." |
| 72654 | `Country(subject=vietnam; present)`, `Populous(subject=vietnam; present)` | "... it is the world's 16th-most populous country." |
| 220296 | `Direct(subject=bullitt; by=peter_yates; near=-; 1968)` | "Bullitt is a 1968 ... film directed by Peter Yates ..." |
| 126963 | `About(subject=blue_jasmine; object=socialite; present)`, `Rich(subject=socialite; present)` | "... tells the story of a rich Manhattan socialite ..." |
| 181880 | `Film(subject=princess_mononoke; timeless)` | "Princess Mononoke is a 1997 ... film ..." |
| 12691 | `Found(subject=san_diego_comic_con; 1970)` | "Founded in 1970, ... Comic-Con ..." |

The other 39 remaining claims got no atom evidence fact:

- 22 claims have no evidence sentence (empty evidence pool).
- 17 claims have evidence sentences that do not state the claim predicate or
  modifier: 192894, 9718, 4240, 81499, 43042, 39342, 92154, 183593, 185733,
  26359, 97418, 47660, 113695, 61095, 22920, 209085, and 104152. Claim 104152
  also stays behind the C9 high-arity gate (3 non-time slots).

## Regeneration

Commands (run from the project root):

```text
python tools/truth_fever.py emit --atom-evidence --kb-dir evals/truth/fever/kb_words --manifest-out evals/truth/fever/manifest_words_kb.tsv
python tools/truth_fever.py words-manifest --extra-sample evals/truth/words_sample/claims_remaining48.json --manifest evals/truth/fever/manifest_words_kb.tsv --out evals/truth/fever/manifest_words.tsv
python tools/truth_fever.py words-manifest --split-coordination --extra-sample evals/truth/words_sample/claims_remaining48.json --manifest evals/truth/fever/manifest_words_kb.tsv --out evals/truth/fever/manifest_words_kb.tsv
```

- `emit --atom-evidence` ran twice; `kb_words/claim_*.tl` and the base manifest
  were byte-identical across runs.
- Legacy `kb/`, `manifest.tsv`, `verify_results.csv`, and `verify_summary.txt`
  were not regenerated or edited; the legacy receipt stays 23/60.
- `manifest_words.tsv` now points at `kb_words/` instead of legacy `kb/`: 60
  rows, all converted atom rows, 0 fused relation keys, 0 multi-word modifiers.
- `manifest_words_kb.tsv` (atom target) has 63 rows, all converted atom rows:
  the coordination split adds one row each for 20694 (`by`), 212317
  (`subject`), and 26359 (`in`).

## Measured result

| Target | Rows | Correct | Accuracy | Wilson 95% CI |
|---|---:|---:|---:|---|
| Legacy `manifest.tsv` (unchanged) | 60 | 23 | 38.33% | [27.09%, 50.98%] |
| Word manifest before (atom rows against legacy `kb/`) | 60 | 20 | 33.33% | [22.73%, 45.94%] |
| Word manifest after (atom rows against `kb_words/`) | 60 | 20 | 33.33% | [22.73%, 45.94%] |
| Atom target before (`manifest_words_kb.tsv`, 12 atom rows + legacy rows) | 61 | 22 | 36.07% | [25.17%, 48.61%] |
| Atom target after (`manifest_words_kb.tsv`, all atom rows) | 63 | 20 | 31.75% | [21.59%, 44.00%] |

**Answer: the word-manifest score did not improve. It stayed at 20/60
(33.33%).** All 20 correct verdicts are NOT ENOUGH INFO -> UNKNOWN.

Word manifest atom diagnostics: 60 atom rows, 55 declines (time absent 0, time
conflict 3, no sense 0), 5 matches that are then demoted to UNKNOWN.

The 5 atom matches are SUPPORTS then demoted by the claim-side Omitted Data
finding: 54164, 53320, 32958 (from Target 1), 20694, and 37768 (new). The 3
time conflicts are 90589 (from Target 1), 25458, and 12691.

## Why the converted facts did not raise the score

1. **Atom SUPPORTS are overridden by claim-side Omitted Data (OC-ORG-57).**
   An atom evidence fact with a time slot emits the time as a trailing fact
   argument (for example `Musician(E02, T01)`). The manifest's legacy columns
   carry only the non-time arguments (`arg1=danny_brown`, `arg2=-`). The
   claim-side Omitted Data detector compares those legacy columns with the fact
   arity, finds no exact tuple, fires `Omitted Data` with confidence 1.0, and
   the findings layer sets the verdict to UNKNOWN. This hits all 5 atom matches.
2. **Numeric-year evidence times have no MentionText link (OC-ORG-58).**
   `emit_tl` adds `MentionText(T-id, <time token>)` only when `mangle_text`
   succeeds; `mangle_text` returns None for digit-leading tokens such as `1968`,
   `1970`, `2002`, and `1494-09-12`. Year claims then decline `time conflict`
   (25458 `2002`, 12691 `1970`; 90589 was already declined this way).
3. **Functional conflict declines before it can refute (OC-ORG-59).**
   Claim 220296 (`Direct`, `by=phillip_dantoni`) has a conflicting evidence fact
   `Direct__by(bullitt, peter_yates, T00)`. In `truth_atom_match`, the exact
   tuple loop skips the fact because the second value differs, leaving
   `saw_tuple = 0`; the `if (!saw_tuple) decline slot absent` check runs before
   the `has_conflict` branch. The row declines `slot absent`, not REFUTES.
4. **Modifier conflict is not refutable (126963, 72654).**
   The matcher checks that claim modifiers are present, not that a different
   modifier value contradicts the claim. 126963 has `Rich` and `Bostonian`
   modifiers; the source states a rich Manhattan socialite. Adding `Rich` and
   the coarse `object=socialite` makes the claim decline `modifier absent` and
   loses the legacy-path REFUTES (this also lowers the atom target from 22/61
   to 20/63). 72654 has `Populous` and `Asian` modifiers; the source states
   populous country but not Asian, so it declines `modifier absent`.
5. **High arity stays gated.** Claim 104152 (`Grouping`, 3 non-time slots) stays
   behind the C9 emitter gate until D6 is decided.

## Ideal Scene point 13

Point 13 claim representation remains attained on the claim manifests: all 60
FEVER word-manifest rows are atom rows with 0 fused relation keys and 0
multi-word modifiers; HalluMix atom manifest has 12 rows with 0 fused keys.

The evidence side is now converted as far as the source sentences state a fact:
9 of the 48 remaining claims have atom evidence facts; 39 have none in the
attached sentences (22 empty pools, 17 no stated claim fact, one also gated by
arity). Accuracy did not improve because of the three named verifier/emitter
gaps above, not because the claims are impossible. The legacy baseline stays
23/60 and HalluMix stays 11/12.

## Open paths (KUs)

- OC-ORG-57: make claim-side Omitted Data atom-aware, or emit atom facts with
  time provenance-only when the claim manifest uses non-time columns; then
  re-measure. No detector tuning to labels.
- OC-ORG-58: link numeric time tokens (year/ISO date) through a legal TL
  identifier or compare the raw record time in the atom matcher.
- OC-ORG-59: evaluate functional conflict before the `saw_tuple` gate.
- 126963/72654: modifier contradiction is not yet a named atom result; state
  the path (a conflicting-modifier finding or a defined decline) before changing
  the matcher.
- C9/D6: high-arity atom evidence (104152, 72578) is not yet producible.

## Checks

- `python -m json.tool evals/truth/fever/extracted_claims.json` OK.
- `emit --atom-evidence` twice -> identical `kb_words/` and base manifest.
- `python tools/test_atom_inputs.py` OK.
- `python tools/doc_check.py` exit 0.
- `./bin_truth_engine_test.exe` 372/372.
