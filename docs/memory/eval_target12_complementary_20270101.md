# TruthEngine Evaluation — Target 12 Symbolic Layer as a Complementary Layer (2027-01-01)

**Date:** 2027-01-01  
**Program:** archive/programs/program_sonnet_critique_20261214.md — Target 12 (Evaluate symbolic layer as complementary layer)  
**Status:** COMPLETE — LLM raw-evidence baseline defined and scored; symbolic layer compared on the same 60 claims; precision/recall deltas, error-flag coverage, audit value documented; keep decision recorded.

---

## Question

Once extraction is automated (or an LLM reads raw evidence directly), what does
the symbolic layer genuinely add? Accuracy? Auditability? Provenance?
Temporal/numeric consistency? Is it worth the complexity?

## Baselines (raw evidence text, no symbolic layer)

Same 60 FEVER dev claims, same blind evidence text
(`evals/truth/fever/subset_evidence_blind.json`).

1. **LLM baseline:** off-the-shelf instruct LLM `Qwen/Qwen2.5-0.5B-Instruct`
   reads claim + raw evidence sentences and answers one label (SUPPORTS /
   REFUTES / NOT ENOUGH INFO); greedy decode, max 10 new tokens; unparseable
   output counts as abstain. This is the only LLM available offline (no API
   keys, no local LLM service); it is a small model, so it is a weak stand-in
   for a strong LLM. Tool: `tools/complementary_eval.py llm`.
2. **NLI baseline (Target 10):** FEVER-ANLI DeBERTa-v3-base NLI verdict with
   threshold t=0.55 tuned on dev60 (`evals/truth/fever/baseline/dev60_results.csv`).

Symbolic engine verdicts: `evals/truth/fever/verify_results.csv` (blind
extraction records, audit findings, findings-first derivation).

## Results — accuracy and per-class metrics (n = 60)

| System | Correct | Accuracy | Wilson 95% CI | Macro F1 | Abstain |
|--------|---------|----------|---------------|----------|---------|
| LLM baseline (Qwen2.5-0.5B-Instruct, raw evidence) | 29/60 | 48.33% | [36.18%, 60.69%] | 0.3911 | 78.33% |
| NLI baseline (Target 10, raw evidence) | 39/60 | 65.00% | [52.36%, 75.83%] | 0.6462 | 63.33% |
| Symbolic engine | 23/60 | 38.33% | [27.09%, 50.98%] | 0.2663 | 93.33% |
| LLM + symbolic veto (R1) | 29/60 | 48.33% | [36.18%, 60.69%] | 0.3911 | 78.33% |
| LLM + symbolic veto + attested support (R1+R2) | 30/60 | 50.00% | [37.74%, 62.26%] | 0.4257 | 76.67% |

Per-class (precision / recall / F1):

- LLM baseline: SUPPORTS 0.000 / 0.000 / 0.000 (never predicts SUPPORTS);
  REFUTES 0.769 / 0.500 / 0.606; NOT ENOUGH INFO 0.404 / 0.950 / 0.567.
- NLI baseline: SUPPORTS 0.800 / 0.400 / 0.533; REFUTES 1.000 / 0.600 / 0.750;
  NOT ENOUGH INFO 0.500 / 0.950 / 0.655.
- Symbolic: SUPPORTS 0.500 / 0.050 / 0.091; REFUTES 1.000 / 0.100 / 0.182;
  NOT ENOUGH INFO 0.357 / 1.000 / 0.526.

Complement rules (applied on top of the LLM baseline):

- **R1 symbolic veto:** if the symbolic engine's claim-side Falsehood or
  Contrary Facts finding decides REFUTES, override the LLM verdict to REFUTES.
- **R2 attested support:** if the LLM abstains and the symbolic engine's basis
  is `attested_support`, use SUPPORTS.

Accuracy deltas vs LLM baseline (paired bootstrap 20,000 resamples, seed
20270101):

| System | Delta | 95% CI | Fixed | Broken |
|--------|-------|--------|-------|--------|
| NLI baseline | +16.67 pp | [+3.33, +30.00] | 14 | 4 |
| Symbolic engine | -10.00 pp | [-20.00, 0.00] | 2 | 8 |
| LLM + R1 veto | +0.00 pp | [0.00, 0.00] | 0 | 0 |
| LLM + R1 + R2 | +1.67 pp | [0.00, +5.00] | 1 | 0 |

Overlap vs LLM baseline (correctness): both correct 21, LLM only 8, symbolic
only 2, neither 29. The symbolic layer is uniquely correct on 2 claims of 60;
the LLM baseline is uniquely correct on 8.

## Complementary value measured

1. **Verdict accuracy:** the symbolic layer does not beat either raw-evidence
   baseline (38.33% vs 48.33% LLM, 65.00% NLI). Its complement rules add
   0.00 pp (veto) and +1.67 pp (attested support, 1 claim, CI touches 0). On
   accuracy alone, the added value is not yet statistically or practically
   established at n=60.
2. **Error flagging:** strict flag (symbolic disagrees OR claim-side
   Falsehood/Contrary Facts) covers 4 of 31 LLM errors (12.9%) but also flags
   10 of 29 LLM-correct claims (34.5%) — a weak discriminator. Broad flag (any
   symbolic finding) flags 100% of errors AND 100% of correct claims, because
   Omitted Data fires on 57 of 60 claims; broad findings alone do not separate
   good from bad claims.
3. **Auditability and provenance (structural value, not accuracy):** every
   symbolic verdict carries a basis and per-claim findings
   (basis: `claim_falsehood` 2, `attested_support` 1, `no_record_decides` 56,
   `semantic_fallback` 1; confidence tiers HIGH 3 / MEDIUM 56 / LOW 1;
   findings: Omitted Data 57, Provenance Chain 16/6 claims, Added
   Inapplicable Data 3, Falsehood 2, Assumed Differences 1). The raw-evidence
   baselines give only a label and a score: no finding, no provenance link,
   no reason code, and no deterministic replay of the same decision path.
   The symbolic pipeline is deterministic (repeated runs identical, chain
   verifier available).
4. **Temporal/numeric consistency:** on FEVER, the temporal/numeric detectors
   produce 0 findings (#12 Added Time, #3 Dropped Time, #5 Altered Importance,
   #7/#14 class checks parked per Target 11) — so on this corpus there is no
   measured temporal/numeric signal yet. This is the promised "not yet
   producible" area, gated on extraction emitting the declarations
   (`ExpectedWindow`, time requirements, `SlotClass`, `Importance`).

## Decision

**Keep the symbolic layer as a complementary audit layer — not as the
accuracy driver.** Reasons:

- Today the raw-evidence NLI baseline (65.0%) and the small LLM baseline
  (48.3%) both outscore the symbolic engine (38.3%) on verdict accuracy.
- The symbolic layer adds a deterministic, inspectable finding/basis/provenance
  record per claim, which the baselines do not provide. That audit value is
  the reason to keep it.
- Its measured accuracy complement is currently small (+1.67 pp at best,
  CI touches 0) and its error-flag precision is weak.
- When it is worth the complexity: claims that need auditable provenance and
  reason codes (high-stakes review), and once extraction emits the
  declaration backlog (Target 11 parked paths) so temporal/numeric/class
  detectors can fire — then re-run this experiment; the complementary value
  should be re-measured, not assumed.
- Not worth the complexity if only a bare verdict label is needed: a
  raw-evidence NLI/LLM baseline is simpler and more accurate today.

## Limitations / Known Unknowns

- LLM baseline is a 0.5B model (only offline LLM available); it never
  predicts SUPPORTS and abstains on 78% of claims. A larger LLM baseline
  would likely score higher, making the symbolic accuracy gap larger.
- All comparisons are n=60 dev claims (CIs are wide, ±12–13 pp). The
  symbolic engine has no held-out score (OC-ORG-35); baselines have held-out
  numbers from Target 10.
- The symbolic engine's facts come from blind LLM extraction (60 claims
  only), so its accuracy mixes extraction loss with detector behavior.
- HalluMix not included in the complementary comparison (n=12; no LLM run
  there).

## Reproduce

From the project root (Python with torch + transformers installed):

```
python tools/complementary_eval.py llm --model Qwen/Qwen2.5-0.5B-Instruct
python tools/complementary_eval.py analyze
```

Receipts written to `evals/truth/fever/complementary/`:
`llm_baseline_dev60.csv`, `per_system_metrics.csv`, `complementary_summary.txt`.

## DOX notes

- New tool `tools/complementary_eval.py` (Layer 3; file-based; `llm` imports
  torch + transformers; `analyze` is stdlib).
- `tools/AGENTS.md`, `evals/AGENTS.md`, `evals/truth/fever/AGENTS.md`
  updated for the new receipts directory.
- Outpoint OC-ORG-37 captured (Target 12 named an LLM baseline; no LLM
  backend existed in the project — the offline 0.5B instruct model plus the
  Target 10 NLI baseline were used, limitation documented).
