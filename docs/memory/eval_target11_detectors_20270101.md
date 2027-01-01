# TruthEngine Evaluation — Target 11 Detector Marginal Contribution (2027-01-01)

**Date:** 2027-01-01  
**Program:** archive/programs/program_sonnet_critique_20261214.md — Target 11 (Marginal contribution per detector)  
**Status:** COMPLETE — each of the 14 outpoint detectors (plus 3 auxiliary detectors) measured on real data (FEVER + HalluMix); zero-finding detectors are **parked, not cut**, with reason and path recorded.

---

## Rule (user directive, 2027-01-01)

No detector is cut. All 14 outpoints are part of the final vision. A detector
with no measured real-data contribution yet is **parked**: it stays implemented
and enabled in the code; the report records its measured result, the reason it
does not fire now, and the path to make it contribute later. "Not yet
producible" — never "cut".

## Method

- Added an evaluation-only leave-one-out mask: `--disable "<outpoint name>"`
  on `bin_truth_verify.exe` (C API `truth_engine_disable_detector` /
  `truth_engine_clear_disabled_detectors` in `truth_engine.h`). Default state
  is all detectors enabled.
- Tool: `tools/detector_marginal.py` (stdlib only). For FEVER (3-way, 60
  claims) and HalluMix (`--binary`, 12 claims):
  - run full baseline twice (determinism check, both true),
  - run once per detector with `--disable "<exact finding name>"`,
  - record findings and claims_with on real data, accuracy with/without the
    detector, accuracy delta, fixed/broken/verdict-changed claims.
- Frozen build: rebuilt all 4 binaries from the current sources; baselines
  reproduce the committed receipts (FEVER 23/60, HalluMix 11/12).
- Measured scope: the two real corpora in this standalone repo (FEVER +
  HalluMix). Design §4.4 reports historical findings for Dropped Time and
  Contrary Facts on corpora not in this repo (TIME, crossdoc).

Receipts: `evals/truth/detector_marginal/fever_marginal.csv`,
`hallumix_marginal.csv`, `summary.txt`.

## Results — the 14 outpoint detectors

FEVER baseline 23/60 (38.33%); HalluMix baseline 11/12 (91.67%).
"Delta" = accuracy when the detector is DISABLED minus baseline accuracy
(negative delta = the detector adds accuracy; positive delta = removing it
helps).

| # | Detector | FEVER findings / claims | HalluMix findings / claims | Verdict delta | Status |
|---|----------|-------------------------|----------------------------|---------------|--------|
| 1 | Omitted Data | 57 / 57 | 4 / 4 | 0 / 0 | ACTIVE |
| 2 | Altered Sequence | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 3 | Dropped Time | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 4 | Falsehood | 2 / 2 | 2 / 2 | 0 / 0 | ACTIVE |
| 5 | Altered Importance | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 6 | Assumed "Identities" Not Identical | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 7 | Assumed "Similarities" Not Similar | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 8 | Assumed Differences Not Different | 1 / 1 | 1 / 1 | 0 / 0 | ACTIVE |
| 9 | Wrong Target | 0 / 0 | 37 / 11 | 0 / 0 | ACTIVE (HalluMix only) |
| 10 | Wrong Source | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 11 | Contrary Facts | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 12 | Added Time | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| 13 | Added Inapplicable Data | 3 / 3 | 6 / 4 | 0 / **-8.33pp** | ACTIVE |
| 14 | Incorrectly Included Datum | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |

Auxiliary detectors (not one of the 14 outpoints):

| Detector | FEVER findings / claims | HalluMix findings / claims | Verdict delta | Status |
|----------|-------------------------|----------------------------|---------------|--------|
| Provenance Chain | 16 / 6 | 0 / 0 | 0 / 0 | ACTIVE (FEVER) |
| Fact Time | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |
| Nested Provenance | 0 / 0 | 0 / 0 | 0 / 0 | PARKED |

Tally: **5 of 14** outpoint detectors produce findings on FEVER + HalluMix
(#1, #4, #8, #9, #13); **9 of 14** are parked. **1 of 14** (#13, on HalluMix)
changes accuracy when disabled: disabling it changes h009 from UNKNOWN
(correct for gold=1) to SUPPORTS (wrong), dropping HalluMix 11/12 → 10/12.
The other active detectors change the **audit findings and basis** (for
example Omitted Data carries the findings-layer basis for 57 FEVER claims)
but not the accuracy count on these corpora, because their verdict equals
the structural verdict or the structural proposal.

Note on #9 Wrong Target: FEVER 0 findings is the intended honest decline
after Target 5 removed Target auto-generation; HalluMix still has legacy
`Target` declarations and fires 37 findings across 11 claims with no
accuracy change.

## Parked detectors — reason and path

All parked detectors stay compiled and enabled. Each declines because the
prerequisite structure or declaration is absent from the FEVER + HalluMix
KBs (the emission backlog, design §4.4 and §4.14).

| # | Detector | Reason it does not fire now (FEVER + HalluMix) | Path to make it contribute later |
|---|----------|-----------------------------------------------|----------------------------------|
| 2 | Altered Sequence | No ORDERING / `Before` declarations in these KBs; no timed chain to violate | Extraction emits ORDERING or ordering facts; corpora with time-ordered events |
| 3 | Dropped Time | No time-requirement declarations; relation time requirements not declared | Extraction emits time-requirement declarations (SchemaTime/ExpectedTime); corpora whose relations require a time |
| 5 | Altered Importance | No `Importance(rel, tier)` declarations; no importance weights in the KBs | Extraction emits declared importance tiers |
| 6 | Assumed "Identities" Not Identical | No `SameAs` declarations | Extraction emits `SameAs` when source text equates two mentions |
| 7 | Assumed "Similarities" Not Similar | No `EntityClass` + `SlotClass` declarations | Extraction emits both class declarations |
| 10 | Wrong Source | No `SourceRank` + `RelReq` declarations | Extraction emits source-rank and relation-requirement conventions |
| 11 | Contrary Facts | No conflicting evidence rows and no declared conventions on these corpora | Conflict-bearing corpora (contradictory sources/values) or extraction emitting conflicting source assertions |
| 12 | Added Time | No `ExpectedWindow(rel, Wmin, Wmax)` declarations; too few dated spans for the median band | Extraction emits `ExpectedWindow` and dated spans |
| 14 | Incorrectly Included Datum | No `SlotClass(rel, Arg2/Time, class)` declarations | Extraction emits `SlotClass` + `EntityClass` for non-arg0 slots |
| aux | Fact Time | No fact-time declarations / dated spans | Same as #12 |
| aux | Nested Provenance | No nested provenance chains in these KBs | Corpora with nested provenance records |

Standing rule restated: these are "not yet producible", not "impossible".
The binding constraint is prerequisite-structure emission, not the detector
layer (design §4.4).

## Interpretation

1. The Sonnet critique (#14) is confirmed on this data: 9 of 14 outpoints are
   unexercised on FEVER + HalluMix. The measured active set is #1 Omitted
   Data, #4 Falsehood, #8 Assumed Differences, #9 Wrong Target (HalluMix
   only), #13 Added Inapplicable Data, plus the Provenance Chain auxiliary.
2. Only #13 changes accuracy on these corpora (HalluMix +8.33pp); the others
   contribute audit findings and classification but not the accuracy count.
   That is expected while verdict derivation uses claim-side findings and the
   rule-1 grounding check; the other findings are audit value.
3. No detector is cut. All parked detectors remain enabled and are listed
   with the declaration/structure that would make each contribute.
4. The `--disable` mask is evaluation-only: default behavior is unchanged
   (full baselines are byte-reproducible, determinism check true).

## Reproduce

From the project root:

```
gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src/truth_verify.c src/truth_engine.c src/sem_synonymy.c -lm
python tools/detector_marginal.py
```

## DOX notes

- New tool `tools/detector_marginal.py` (Layer 3; stdlib only; calls the C
  binary via files).
- `tools/AGENTS.md`, `evals/AGENTS.md`, `evals/truth/fever/AGENTS.md` updated
  for the receipts directory.
- Program file: Target 11 acceptance amended to "parked, not cut".
- Outpoint OC-ORG-36 captured (Target 11 acceptance allowed cutting
  detectors; user directive 2027-01-01 forbids cutting).
