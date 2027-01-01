# TruthEngine — Full Word-Level Claim Conversion of FEVER (2027-01-01)

**Date:** 2027-01-01
**Program:** `archive/programs/program_predicate_calculus_claims_20270101.md` — Target 8 follow-up (Ideal Scene point 13 continuation)
**Branch:** `feature/predicate-calculus-claims`
**Status:** COMPLETE — 48 remaining FEVER claims annotated as word-level atoms through the Target 4 ATOMS contract; 60 of 60 FEVER word-manifest rows are atom rows; claim-word statistic is 0 fused keys / 0 multi-word modifiers; measured word-manifest accuracy is 20/60.

---

## What was converted

The Target 1 sample covered 12 of 60 FEVER claims. This run annotates the
remaining 48 claims from their claim text only (no gold labels used):

- Filled template: `evals/truth/words_sample/template_48_filled.txt` — 48 ATOMS
  rows in the Target 4 lexicographer contract (`PRED | ARITY | SLOTS | TIME |
  MODS | SENSE | SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT`), each CONTEXT
  starts with `[claim <id>]`.
- Validated claim-atom JSON: `evals/truth/words_sample/claims_remaining48.json`
  — written by `python tools/truth_fever.py words-template`, which validates
  each ATOMS row through the shared `validate_atom_record()` (single-word
  predicate, fused-CamelCase reject, slot count/arity, lexicon frame slots and
  order) and checks slot values against ENTITIES. Claim atoms are manifest rows,
  not evidence facts, so no `.tl` is emitted; the evidence emitter's arity > 2
  gate is unchanged.
- Word manifest: `evals/truth/fever/manifest_words.tsv` — regenerated with
  `python tools/truth_fever.py words-manifest --extra-sample
  evals/truth/words_sample/claims_remaining48.json --out
  evals/truth/fever/manifest_words.tsv`. All 60 rows are now
  `conversion=converted`.

General lexicon additions in `resources/data/lexicon.tl`: 34 new single-word
predicate frames for the 48 claims (for example `Produce`, `Debut`, `Release`,
`Direct`, `Write`, `About`, `Search`, `Become`) with named slots and word
forms, plus prepositions `by`, `from`, `to`, `during`, `near`, `about`. No
frame was tuned to a benchmark label.

## Measured result

Command:
`bin_truth_verify.exe evals/truth/fever/manifest_words.tsv evals/truth/fever/verify_results_words.csv evals/truth/fever/verify_summary_words.txt`

| FEVER manifest | Atom rows | Correct | Accuracy | Wilson 95% CI |
|---|---:|---:|---:|---|
| Legacy `manifest.tsv` (unchanged baseline) | 0 | 23/60 | 38.33% | [27.09%, 50.98%] |
| Word manifest before this run (12 atom + 48 legacy) | 12 | 22/60 | 36.67% | [25.62%, 49.32%] |
| Word manifest after (60 atom rows) | 60 | 20/60 | 33.33% | [22.73%, 45.94%] |

Per gold label after (60 atom rows): SUPPORTS 0/20, REFUTES 0/20, NOT ENOUGH
INFO 20/20. All 20 correct verdicts are NEI (UNKNOWN).

The word manifest moved **22/60 → 20/60 (−2 claims, −3.33 pp)**. Two claims
that were correct on the legacy path now decline as UNKNOWN on the atom path:
**220296** (REFUTES, `Bullitt` directed by Phillip D'Antoni) and **126963**
(REFUTES, `Blue Jasmine` about a socialite). Claim **54164** was already
UNKNOWN in the previous word manifest. No accuracy improvement is claimed.

## Atom matching and declines

`verify_summary_words.txt`: **60 atom row(s), 60 decline(s)** (time absent 0,
time conflict 0, no sense 0). Cause: `manifest_words.tsv` points each row at the
legacy evidence KB `evals/truth/fever/kb/claim_<id>.tl`, which holds legacy
relation keys (`Produced__by`, `Directed__by`, `IsTour`, ...). Atom matching
looks for atom predicate keys (`Produce__by`, `Direct__by`, `Tour`), so the
predicate is absent in the legacy KB. The word-converted evidence corpus
`kb_words/` covers only 7 atom evidence facts for the 12 Target 1 claims; the
48 newly converted claims have no atom evidence facts yet. The atom evidence
target `manifest_words_kb.tsv` is unchanged by this run.

## Claim-word statistic (Ideal Scene point 13)

| Set | Rows | Distinct `rel` keys | Fused relation keys | Multi-word modifiers |
|---|---:|---:|---:|---:|
| Legacy `manifest.tsv` | 60 | 52 | 24 | 5 |
| Word manifest (all 60 converted) | 60 | 49 | **0** | **0** |
| HalluMix atom manifest | 12 | 12 | **0** | **0** |

The FEVER word manifest now meets the point 13 target of 0 fused relation keys
and 0 multi-word modifiers. Every predicate is a single lemma word; every other
word is a constant, a named slot value, a copula/tense word, a determiner, or a
separate single-word modifier predicate (`Best`, `Male`, `Film`, `On`,
`Located`, ...).

## Ideal Scene point 13 status

Point 13 asks that every claim be represented as a predicate-calculus atom built
from single words. On the claim manifests, this is now attained:

- FEVER word manifest: 60 of 60 rows are atom rows, single-word predicates,
  named slots, time slot, separate modifier conditions; 0 fused keys, 0
  multi-word modifier strings.
- HalluMix atom manifest (`manifest_atoms.tsv`): 12 rows, 0 fused keys.

The legacy `manifest.tsv` stays legacy by design as the comparison baseline. The
remaining limit is on the evidence side and on accuracy: atom claims decline
against legacy evidence KBs, so the word-manifest score is 20/60 and the atom
evidence targets stay FEVER 22/61 and HalluMix 6 of 12. Legacy receipts are
unchanged (FEVER 23/60, HalluMix 11/12).

## Limits and named KUs

- **No atom evidence for 48 claims.** Converting the evidence facts to atom keys
  is the next path; until then the atom claims decline `predicate absent` against
  `kb/`. Do not report point 13 as an accuracy gain: the measured score fell.
- **C9 high-arity gate unchanged.** The evidence emitter still rejects atom
  records with more than 2 non-time slot values. Two claim atoms use more:
  104152 `Grouping` (3 non-time slots) and 32266 `Become` (4 non-time slots);
  72578 `Have` (3 non-time slots) was already in the sample. They validate as
  manifest rows but cannot be emitted as evidence facts until decision D6.
- **Optional slots use `-` wildcards** (for example `Have` with `in=-`, `Direct`
  with `by=-`/`near=-`, `Write` with `by=-`/`for=-`), matching the sample's
  `Born` `in=-` convention.
- **KU: predicate-word collision between noun and verb senses.** The verb
  "filmed" (claim 26359) uses predicate `Filmed` so the noun `Film` frame (A1,
  TIMELESS, used as a modifier predicate) stays unchanged. A sense-aware
  frame-per-sense scheme is future work.
- **KU: compound modifiers** are split to single-word modifier predicates (for
  example "best-selling" → `Best`, "all-male" → `Male`); the exact compound
  semantics stays a claim-side approximation.
- **No label tuning.** Atoms come from the claim text only; gold labels are
  recorded for scoring, not used to choose a predicate, slot, or frame.
- Only the claim manifests are converted. Evidence KBs, the held-out split, and
  the NLI/LLM baselines are outside this step.

## DOX notes

- `tools/truth_fever.py`: new `words-template` subcommand (filled ATOMS
  template → validated claim-atom JSON); `words-manifest` gains `--extra-sample`
  to merge the Target 1 sample with the 48 new atoms.
- `resources/data/lexicon.tl`: 34 new general predicate frames + slot rows,
  word forms, and prepositions; engine lexicon test still passes.
- Receipts: `evals/truth/words_sample/template_48_filled.txt`,
  `evals/truth/words_sample/claims_remaining48.json`,
  `evals/truth/fever/manifest_words.tsv`,
  `evals/truth/fever/verify_results_words.csv`,
  `evals/truth/fever/verify_summary_words.txt`.
- `python tools/doc_check.py`: clean (15 docs, 0 mismatches).
- OC-ORG-56 captured: stale 370/370 engine count in `tools/AGENTS.md` and
  `evals/truth/AGENTS.md` (fixed to 372/372).
