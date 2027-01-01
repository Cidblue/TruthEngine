# TruthEngine — Target 6 Re-baseline with Word-Level Claims (2027-01-01)

**Date:** 2027-01-01  
**Program:** `archive/programs/program_predicate_calculus_claims_20270101.md` — Target 6  
**Branch:** `feature/predicate-calculus-claims`  
**Status:** COMPLETE — FEVER and HalluMix re-run on the Target 5 engine; 12 FEVER claims re-emitted with word-level atom fields; 48 marked `not_yet_converted`; complementary eval re-run; claim-word statistic measured.

---

## What was re-emitted

The only word-level extraction sample is the Target 1 hand annotation
(`evals/truth/words_sample/claims.json`, 12 claims). `tools/truth_fever.py
words-manifest` combines that sample with the legacy 60-row FEVER manifest:

- **12 converted claims:** 22195, 179029, 100038, 55444, 54164, 53320,
  119875, 32958, 72578, 43608, 90589, 212317. These rows carry the atom
  columns `pred`, `arity`, `slots`, `time`, `mods`, `sense` and
  `conversion=converted`. Their `rel`/`modifier` columns use the single-word
  predicate and a single-word slot label (for example `Work` + `with`,
  `Study` + `at`).
- **48 not yet converted claims:** these keep the legacy `rel`, `modifier`,
  `arg1`, `arg2` columns; the atom columns are `-` and
  `conversion=not_yet_converted`.
- **Evidence KBs were not re-emitted.** The sample annotates claims only; it
  has no word-level annotations for the evidence facts in
  `evals/truth/fever/kb/`. Those KBs keep the legacy predicate keys.
- Output: `evals/truth/fever/manifest_words.tsv` (60 rows, 17 columns).

Regenerate and verify:

```
python tools/truth_fever.py words-manifest
bin_truth_verify.exe evals/truth/fever/manifest_words.tsv evals/truth/fever/verify_results_words.csv evals/truth/fever/verify_summary_words.txt
```

## Before / after accuracy (Wilson 95% CI)

| FEVER manifest | Correct | Accuracy | Wilson 95% CI |
|---|---:|---:|---|
| Before — legacy `manifest.tsv` (fresh run, updated engine) | 23/60 | 38.33% | [27.09%, 50.98%] |
| After — `manifest_words.tsv` (12 atom rows + 48 legacy rows) | 22/60 | 36.67% | [25.62%, 49.32%] |
| HalluMix — legacy manifest (fresh run, updated engine) | 11/12 | 91.67% | [64.61%, 98.51%] |

**Result: FEVER moved from 23/60 to 22/60 (−1 claim, −1.67 pp).** No claim of
improvement is made.

One claim changed correctness: **54164** (`Janet Leigh was an actress`,
gold SUPPORTS) changed from SUPPORTS to UNKNOWN with basis
`structural_absent`.

The atom matcher was called for all 12 converted rows and declined all 12:

| Decline reason | Rows |
|---|---:|
| `predicate absent` | 11 |
| `slot absent` | 1 |

Cause: the evidence KBs still use legacy relation names (`Worked__with`,
`IsActress`, `Studied__at_school`, ...), while the atom matcher looks for the
new atom predicate key (`Work__with`, `Actress`, `Study__at`, ...). The
evidence side is not yet converted. The remaining 48 rows use the legacy
verifier path and are unchanged.

Receipts:
- `evals/truth/fever/verify_results.csv` + `verify_summary.txt` (23/60)
- `evals/truth/fever/verify_results_words.csv` + `verify_summary_words.txt` (22/60)
- `evals/truth/hallumix/verify_results.csv` + `verify_summary.txt` (11/12)

## Complementary eval (standing Target 12 test, re-run)

Command: `python tools/complementary_eval.py llm --model
Qwen/Qwen2.5-0.5B-Instruct` then `python tools/complementary_eval.py analyze`.

| System | Correct | Accuracy | Wilson 95% CI | Macro F1 | Abstain |
|---|---:|---:|---|---:|---:|
| LLM baseline (Qwen2.5-0.5B-Instruct, raw evidence) | 29/60 | 48.33% | [36.18%, 60.69%] | 0.3911 | 78.33% |
| NLI baseline (Target 10, raw evidence) | 39/60 | 65.00% | [52.36%, 75.83%] | 0.6462 | 63.33% |
| Symbolic engine (legacy FEVER manifest) | 23/60 | 38.33% | [27.09%, 50.98%] | 0.2663 | 93.33% |
| LLM + symbolic veto (R1) | 29/60 | 48.33% | [36.18%, 60.69%] | 0.3911 | 78.33% |
| LLM + symbolic veto + attested support (R1+R2) | 30/60 | 50.00% | [37.74%, 62.26%] | 0.4257 | 76.67% |

Accuracy delta vs LLM baseline (paired bootstrap 20,000 resamples, seed 20270101):

| Comparison | Delta | 95% CI | Fixed | Broken |
|---|---:|---|---:|---:|
| NLI baseline | +16.67 pp | [+3.33, +30.00] | 14 | 4 |
| Symbolic engine | −10.00 pp | [−20.00, 0.00] | 2 | 8 |
| LLM + R1 veto | +0.00 pp | [0.00, 0.00] | 0 | 0 |
| LLM + R1 + R2 | +1.67 pp | [0.00, +5.00] | 1 | 0 |

Audit value (unchanged): symbolic verdict basis distribution
`claim_falsehood` 2, `attested_support` 1, `no_record_decides` 56,
`semantic_fallback` 1; confidence HIGH 3 / MEDIUM 56 / LOW 1; findings
Omitted Data 57, Provenance Chain 16 (6 claims), Added Inapplicable Data 3,
Falsehood 2, Assumed Differences 1. Strict error flag covers 4 of 31 LLM
errors (12.9%) with 10 of 29 LLM-correct claims flagged (34.5%); broad flag
covers 31/31 errors and 29/29 correct claims. Decision stays **KEEP as a
complementary audit layer, not an accuracy driver**.

Receipts: `evals/truth/fever/complementary/llm_baseline_dev60.csv`,
`per_system_metrics.csv`, `complementary_summary.txt` (regenerated; content
unchanged).

## Claim-word statistic

Definition (Ideal Scene point 13): distinct fused CamelCase relation keys and
distinct multi-word modifier strings in the FEVER manifest.

| Set | Rows | Distinct `rel` keys | Fused relation keys | Multi-word modifiers |
|---|---:|---:|---:|---:|
| Before — legacy `manifest.tsv` | 60 | 52 | 24 | 5 |
| After — `manifest_words.tsv` | 60 | 52 | 18 | 3 |
| Converted subset | 12 | 12 | **0** | **0** |
| Not-yet-converted subset | 48 | 41 | 18 | 3 |

The converted 12 rows meet the target of 0 fused relation keys and 0
multi-word modifiers. Remaining fused keys (18):
`AreSportsGroup`, `BecameStarter`, `BestSellingSingle`, `DirectorialDebut`,
`HasArms`, `HasCast`, `IsAmericanMusician`, `IsBalloon`, `IsDoctor`,
`IsGhibliFilm`, `IsHome`, `IsNthMostPopulous`, `IsTour`, `PromotesInformation`,
`WasGrouping`, `WasPrimeMinister`, `WasWhen`, `WonAward`.
Remaining multi-word modifiers (3): `on for`, `on television show in`,
`with altering`.

## Limits and next path

- Only 12 of 60 FEVER claims have a word-level extraction annotation. The
  other 48 need new lexicographer extraction (Target 4 template contract).
- The evidence KBs are still legacy-schema. Re-emitting the evidence facts to
  atom predicate keys and matching time values is the next path; until then
  converted claims decline on legacy evidence (`predicate absent` / `slot
  absent`).
- HalluMix was re-baselined on the updated engine only; it has no word-level
  claim conversion yet.
- The symbolic engine still has no held-out score (no extraction backend; OC-ORG-35).
- Small samples: n=60 FEVER, n=12 HalluMix. CIs are wide.

## DOX notes

- `tools/truth_fever.py`: new `words-manifest` subcommand and `claim_word_stats`.
- New receipts in `evals/truth/fever/`: `manifest_words.tsv`,
  `verify_results_words.csv`, `verify_summary_words.txt`.
- `evals/truth/fever/AGENTS.md`, `tools/AGENTS.md`,
  `docs/TruthEngine_Manifest.md`, `docs/TruthEngine_Pipelines.md` updated.
- OC-ORG-49 captured during closeout: `CURRENT_STATUS.md` current lines still
  showed old engine/outpoint counts and a pre-run HalluMix note; fixed.
- No new outpoint came from this target's measurement itself; the drop is a
  documented conversion limit, not a hidden result.
