# TruthEngine Evaluation — Target 10 Baseline Comparison Experiment (2027-01-01)

**Date:** 2027-01-01  
**Program:** archive/programs/program_sonnet_critique_20261214.md — Target 10 (Baseline comparison experiment)  
**Status:** COMPLETE — baseline scored on dev60 and on a held-out split; symbolic engine compared on the same 60 claims; confidence intervals, calibration, and abstention reported; experiment reproducible.

---

## Question

The Sonnet critique warned that the FEVER accuracy claim may be uninformative
because the 60-claim subset is both dev set and test set, extraction was label
leaky until Targets 1/4, and NEI KBs were near-empty until Target 4. Target
10 asks: what does a dumb, strong, off-the-shelf baseline score, and how does
the symbolic engine compare on the same claims and the same evidence?

## Freeze (snapshot before scoring)

`evals/truth/fever/baseline/FREEZE.json` holds SHA-256 hashes and byte sizes
of the code, threshold-bearing sources, synonym data, dev subset, and local
data files used by the experiment, plus the git HEAD. Thresholds (e.g. `tsyn`
in `src/truth_verify.c`) are constants inside the hashed source files.
The local NLI model was fixed to `MoritzLaurer/DeBERTa-v3-base-mnli-fever-anli`
(3 labels: entailment / neutral / contradiction; max length 512).

## Held-out split

Built by `tools/fever_baseline.py split --seed 20270101 --n-per-label 194`
from `evals/truth/fever/paper_dev.jsonl` (9,999 claims, balanced 3,333 per
label) and the local `evals/truth/fever/wiki-pages.zip` (51-page excerpt;
SHA-256 in `split_meta.json`). The 60 dev claim ids (`subset.jsonl`) are
excluded.

Candidate pool (deterministic, no labels used for selection beyond label
balance):

- SUPPORTS / REFUTES claims whose gold evidence pages all exist in the local
  wiki dump, with at least one evidence sentence resolved from the dump
  (page=None rows skipped; same rule as `truth_fever.py resolve`).
  175 SUPPORTS and 143 REFUTES resolve (318 claims). 85 more claims have all
  evidence pages present but their sentence pointers do not resolve in this
  wiki excerpt; they are dropped, not guessed.
- NOT ENOUGH INFO claims whose claim text matches a local page title
  (entity retrieval, same rule as `truth_fever.py retrieve_nei_evidence`):
  420 available. This is the only NEI evidence available offline; it biases
  NEI toward claims that mention a local page, and is stated as a limit.

Sampled with `random.Random(20270101)`: 175 SUPPORTS, 143 REFUTES, 194 NEI
of 420 (all 318 gold-evidence claims are used; NEI is capped at 194).
**Total: 512 held-out claims.**

Receipts: `evals/truth/fever/baseline/heldout_evidence.json` (blind: id,
claim, evidence text, no label), `heldout_gold.json` (id -> label only),
`split_meta.json`. Re-running `split` reproduces byte-identical files.

## Baseline method

Off-the-shelf NLI (entailment model, already fine-tuned on FEVER-ANLI/MNLI
train data; no TruthEngine training). Premise = the claim's evidence
sentences joined in order (NER tails stripped), hypothesis = the claim text.
Three-class probability from the model; argmax map: entailment -> SUPPORTS,
contradiction -> REFUTES, neutral -> NOT ENOUGH INFO. A confidence threshold
t is tuned on the **60-claim dev subset only** (max prob < t -> NOT ENOUGH
INFO; grid 0.00..0.95 step 0.05) and then applied unchanged to the held-out
split. Tuned value: **t = 0.55** (dev accuracy 0.6500 at t=0.55).

## Results

### Dev60 (same 60 claims, same blind evidence as the symbolic engine)

| System | Correct | Accuracy | Wilson 95% CI |
|--------|---------|----------|---------------|
| NLI baseline (tuned t=0.55) | 39/60 | 65.00% | [52.36%, 75.83%] |
| Symbolic engine (`verify_results.csv`) | 23/60 | 38.33% | [27.09%, 50.98%] |
| Trivial all-NEI floor | 20/60 | 33.33% | — |

Baseline minus symbolic: **+26.67 pp, 95% CI [8.79, 42.28] (Newcombe)** —
the baseline is significantly better on these 60 claims.

Per-label (dev60):

| Gold label | n | Baseline correct | Baseline acc | Symbolic correct | Symbolic acc |
|------------|---|------------------|--------------|------------------|--------------|
| SUPPORTS | 20 | 8 | 40.00% | 1 | 5.00% |
| REFUTES | 20 | 12 | 60.00% | 2 | 10.00% |
| NOT ENOUGH INFO | 20 | 19 | 95.00% | 20 | 100.00% |

### Held-out split (512 claims, seed 20270101, threshold from dev60)

| Gold label | n | Correct | Accuracy | Wilson 95% CI |
|------------|---|---------|----------|---------------|
| SUPPORTS | 175 | 68 | 38.86% | [31.95%, 46.24%] |
| REFUTES | 143 | 77 | 53.85% | [45.68%, 61.81%] |
| NOT ENOUGH INFO | 194 | 146 | 75.26% | [68.73%, 80.80%] |
| **Overall** | **512** | **291** | **56.84%** | **[52.51%, 61.06%]** |

Trivial all-NEI floor on this split: 194/512 = 37.89%.
The symbolic engine has **no held-out score yet** — its facts come from
manual/LLM extraction (`extracted_claims.json`, 60 claims only); an
extraction backend for new claims is not yet producible (OC-ORG-29). Per
the standing rule this is "not yet producible", not "impossible".

## Calibration and abstention

Baseline confidence calibration (max prob bins), held-out split:

| Bin | n | Mean confidence | Accuracy |
|-----|---|------------------|----------|
| [0.4, 0.6) | 22 | 0.5352 | 45.45% |
| [0.6, 0.8) | 34 | 0.6913 | 35.29% |
| [0.8, 1.0) | 456 | 0.9761 | 58.99% |

Expected calibration error (ECE): **0.3698** held-out (0.3016 dev60). The
model is badly overconfident at high probability: 456 of 512 claims fall in
the top bin at mean confidence 0.98 with accuracy 0.59. Raw NLI probability
is not a usable confidence signal on FEVER claims.

Abstention (verdict NOT ENOUGH INFO):

- Baseline, held-out: overall abstain 309/512 (60.35%); gold NEI abstention
  rate 146/194 (75.26%); wrongly abstained on gold SUPPORTS/REFUTES
  163/318 (51.26%).
- Baseline, dev60: overall abstain 38/60 (63.33%); gold NEI 19/20 (95.00%);
  wrongly abstained on gold S/R 19/40 (47.50%).
- Symbolic engine, dev60: UNKNOWN on gold NEI 20/20 (100.00%); UNKNOWN on
  gold SUPPORTS/REFUTES 36/40 (90.00%). Its NEI score is still almost free:
  it abstains on 90% of decidable claims too.

## Interpretation

1. The dev60 subset is small and the symbolic engine's 23/60 is not
   competitive with a strong off-the-shelf NLI baseline on the same claims
   (38.3% vs 65.0%, CI on the gap excludes 0). The gap is largely an
   extraction gap: the baseline reads raw evidence text; the symbolic engine
   reads 60 claims of blind LLM extraction (mostly Omitted Data / UNKNOWN).
2. The held-out split gives a generalization number for a baseline: 56.84%
   (CI [52.5, 61.1]) on 512 claims, below the dev60-tuned 65.0% — evidence
   that tuning on the small dev set inflates the dev figure.
3. Raw NLI confidence is poorly calibrated (ECE 0.37). A confidence
   threshold calibrated on dev60 does not make the probabilities reliable.
4. Abstention is the strongest part of the baseline: 75% of gold NEI claims
   abstain, but it also abstains on half of gold SUPPORTS/REFUTES claims.
5. The symbolic engine's main advantage on this data is auditability
   (findings, provenance, basis), not accuracy. Whether that complementary
   value justifies the layer is Target 12's question.

## Limitations / Known Unknowns

- Local wiki dump is a 51-page excerpt, so the held-out split is a filtered
  census (claims whose evidence resolves locally), not a random FEVER sample.
- NEI evidence in the split is entirely retrieved (no gold evidence exists
  for NEI claims in FEVER); NEI accuracy here measures retrieval +
  abstention, not gold-evidence verification.
- Baseline uses a FEVER-ANLI-trained NLI model, a strong but standard
  off-the-shelf choice; a generic MNLI-only model would be weaker.
- No symbolic-engine number on the held-out split (no extraction records).
- Single NLI model, single seed, single threshold grid; no paired bootstrap.

## Reproduce

From the project root (Python with torch + transformers installed):

```
python tools/fever_baseline.py split --seed 20270101 --n-per-label 194
python tools/fever_baseline.py freeze
python tools/fever_baseline.py run --model MoritzLaurer/DeBERTa-v3-base-mnli-fever-anli
```

Receipts written to `evals/truth/fever/baseline/`:
`FREEZE.json`, `split_meta.json`, `heldout_evidence.json`, `heldout_gold.json`,
`dev60_results.csv`, `dev60_summary.txt`, `heldout_results.csv`,
`heldout_summary.txt`.

## DOX notes

- New tool `tools/fever_baseline.py` (Layer 3; file-based only; `run` is the
  only tool that imports torch + transformers).
- `tools/AGENTS.md`, `evals/AGENTS.md`, `evals/truth/fever/AGENTS.md`
  updated for the new receipts directory.
- Outpoint OC-ORG-35 captured (held-out symbolic-engine comparison cannot be
  produced without an extraction backend).
