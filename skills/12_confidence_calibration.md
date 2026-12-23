# Skill 12: Confidence Calibration

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Data Series 2 (Logic), DS 2-1 (Further Illogics), DS 4 (Data and Situation Analyzing), DS 18 (Summary of Outpoints), DS 34 (Situation Correction), DS 38 (Pluspoint List)

## Purpose

To assign and adjust confidence levels to conclusions based on the metadata quality of supporting data, and to express uncertainty in output accurately. This skill operationalizes the CONFIDENCE field in the Known-Unknown Log (Skill 9) — turning it from a subjective feeling into a structured, auditable computation.

A confident conclusion built on poor metadata is still a poor conclusion. The goal is **calibration**: high confidence when metadata is complete and verified, low confidence when metadata is missing or contradictory.

## The Confidence Calibration Scale

### Three Tiers

**HIGH CONFIDENCE**

All 8 metadata dimensions are populated and verified:

- SOURCE: Known, credible per Skill 10 assessment
- TARGET: Known and correct
- TIME: Known and plausible
- SEQUENCE: Known and logical
- CLASSIFICATION: Known and correct
- COMPLETENESS: All relevant facts present
- IMPORTANCE: Correct relative importance
- IDENTITY vs SIMILARITY vs DIFFERENCE: Correctly distinguished

No outpoints are present in the data. If multiple sources exist, they are independent and consistent.

_Use for:_ Final conclusions, actionable recommendations, program steps.

**MEDIUM CONFIDENCE**

1-2 metadata dimensions are missing or ambiguous, but the core data is likely sound:

- SOURCE is unknown but the data is corroborated by independent lines of evidence
- TIME is inferred rather than known (via the Anchor Method from Skill 11)
- COMPLETENESS has minor gaps that do not affect the conclusion
- One outpoint is present but it is minor and well-understood

_Use for:_ Working hypotheses, areas requiring further investigation, provisional conclusions.

**LOW CONFIDENCE**

3+ metadata dimensions are missing or contradictory, or a critical dimension (SOURCE or TIME) is unknown:

- SOURCE is unknown and cannot be verified
- TIME is unknown and cannot be inferred
- CONTRARY FACTS exist and cannot be resolved
- Multiple outpoints converge on the same data
- The datum is internally generated (AI output) without provenance

_Use for:_ Speculative hypotheses, data flagged for investigation, areas marked as Known-Unknowns. Do NOT base conclusions on low-confidence data unless no alternative exists and the uncertainty is explicitly stated.

### The Confidence Statement

For any conclusion, produce a confidence statement of the form:

```
CONCLUSION: [the claim]
CONFIDENCE: [High / Medium / Low]
BASIS: [which metadata supports this conclusion]
GAPS: [which metadata dimensions are missing or flagged]
KNOWN-UNKNOWNS: [references to relevant Known-Unknown Log entries]
```

#### Example (High Confidence):

```
CONCLUSION: The NN denoising autoencoder improves reconstruction quality by 18% on average.
CONFIDENCE: High
BASIS: Source = test_suite.exe run with deterministic seed. Time = measured during current session.
       Data = 177/177 tests passing, measured across multiple dimensions (256, 512, 1024, 2048, 4096).
       Sequence = training completed before evaluation. Classification = NN evaluation data.
GAPS: None identified.
KNOWN-UNKNOWNS: None.
```

#### Example (Medium Confidence):

```
CONCLUSION: Phase 6 denoising architecture is superior to Phase 4 architecture for all memory dimensions.
CONFIDENCE: Medium
BASIS: Source = phase5_eval.exe capacity curves. Time = current evaluation session.
       Sequence = direct comparison run.
GAPS: Only 3 test runs per dimension. Dim > 4096 not tested. Real-world data not tested (synthetic only).
KNOWN-UNKNOWNS: KUE-20260722-003 (high-dim extrapolation not verified), KUE-20260722-007 (real data not tested)
```

#### Example (Low Confidence):

```
CONCLUSION: The system will scale to 100,000 items at dim=16384.
CONFIDENCE: Low
BASIS: Extrapolation from capacity curves at dim=4096 with N=200.
GAPS: Source = extrapolation only (no empirical data at this scale). Time = projection, not measurement.
       No testing done at N > 200 for any dimension. Assumed Identities (treating dim=4096 behavior
       as identical to dim=16384 behavior).
KNOWN-UNKNOWNS: KUE-20260722-005 (no empirical data above N=200), KUE-20260722-008 (dim scaling
                assumption unverified)
```

## Confidence Degradation Factors

Each factor reduces confidence by one level. If 2+ factors apply, confidence drops to Low.

### Metadata Gaps

- **Missing source:** Confidence drops one level. Low if no source can be established.
- **Missing time:** Confidence drops one level. Low if time is unknown AND cannot be inferred.
- **Missing target:** Confidence drops one level. Conclusion may be answering a different question.
- **Missing classification:** Confidence drops one level. Data may be in the wrong context.

### Outpoints Present

- **Omitted data:** Confidence drops one level. One level per critical omission.
- **Altered sequence:** Confidence drops one level. More if sequence is completely absent (no sequence).
- **Falsehood identified:** Confidence drops to Low. Data known to be false cannot support conclusions.
- **Altered importance:** Confidence drops one level. The weight of the evidence is not what it appears.
- **Contrary facts:** Confidence drops to Medium for the entire set of contradictory data. Cannot resolve which is factual.

### Source Issues (from Skill 10)

- **Source = self-generated without provenance:** Confidence is Low by default.
- **Source = tertiary or hearsay:** Confidence drops one level.
- **Source has conflicting motive:** Confidence drops one level.
- **Source track record unknown:** Confidence drops one level.
- **Single source with no corroboration:** Confidence drops one level.

### Temporal Issues (from Skill 11)

- **Dropped time (missing timestamp):** Confidence drops one level.
- **Added time (implausible duration):** Confidence drops to Low for the time claim.
- **Altered sequence:** Confidence drops one level for any conclusion relying on sequence.

## Multi-Conclusion Confidence

When a chain of reasoning involves multiple conclusions, the overall confidence is the **minimum** confidence of any link in the chain.

```
Conclusion A: High confidence (well-supported)
  → Supports Conclusion B: Medium confidence (A is used along with other data, one gap)
    → Supports Conclusion C: Medium confidence (inherits from B, no new gaps)
```

If Conclusion A were Low confidence, Conclusions B and C would also be Low — they cannot be more reliable than the data that supports them.

### The Chain Rule

```
Overall Confidence = min(Confidence of each supporting datum,
                          Confidence of each intermediate conclusion,
                          Confidence of the reasoning steps themselves)
```

### Reasoning Step Confidence

Not only data has confidence — the reasoning steps themselves can have outpoints:

- **Altered sequence** in reasoning: Are you concluding before you've analyzed? (Confidence drop)
- **Omitted data** in reasoning: Did you skip a step in the evaluation cycle? (Confidence drop)
- **Assumed identities** in reasoning: Are you treating two similar situations as identical? (Confidence drop)

## The Confidence Log

Alongside the Known-Unknown Log (Skill 9), maintain a Confidence Log for conclusions:

```
CONFIDENCE LOG ENTRY
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
CONCLUSION:    [the claim or finding]
CONFIDENCE:    [High / Medium / Low]
SUPPORTING DATA: [list of data items with their individual confidence levels]
REASONING:     [the reasoning chain from data to conclusion]
DEGRADATION:   [any confidence degradation factors that apply]
OVERALL:       [computed from chain rule]
UPDATED:       [timestamp of last update]
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

### When to Create a Confidence Log Entry

1. When forming a conclusion that will be used in further reasoning
2. When presenting a finding or recommendation
3. When a conclusion's confidence changes due to new data
4. When a conclusion is built on flagged data (it inherits the flag)

### When to Update

- New data arrives → re-evaluate confidence upward or downward
- A gap is closed → confidence may increase
- A metadata gap is discovered → confidence may decrease
- New outpoints are found in the reasoning chain → confidence may decrease

## Expressing Uncertainty in Output

When delivering conclusions to a user or downstream process, the confidence level must be explicitly stated.

### Output Templates

#### High Confidence Output

```
[Finding] — supported by [data] from [source] at [time]. Verified across [multiple sources/repetitions].
```

#### Medium Confidence Output

```
[Finding] — supported by [data], though [specific gap] remains. Recommendation: [action] with
[verification step] to confirm.
```

#### Low Confidence Output

```
[Preliminary finding] — based on [limited data]. The following gaps exist: [list]. Recommendation:
[investigation step] before using this conclusion. Do not act on this finding alone.
```

### The Uncertainty Budget

For any recommendation that involves action:

- **High confidence:** Action can be taken directly. Monitor results.
- **Medium confidence:** Action can be taken with a verification step built in. Have a fallback.
- **Low confidence:** Do not act. Investigate first. If action is unavoidable, minimize scope and have multiple fallbacks.

## Integrating with Other Skills

- **Skill 1 (Outpoint Recognition):** Each outpoint detected is a confidence degradation factor. Outpoints are the primary input to confidence computation.
- **Skill 2 (Pluspoint Recognition):** Pluspoints are confidence enhancers. Well-populated metadata dimensions increase confidence.
- **Skill 9 (Self-Audit):** The CONFIDENCE field of the Known-Unknown Log uses the calibration scale defined here. The Metadata Inventory feeds directly into confidence computation.
- **Skill 10 (Source Credibility):** Source-related degradation factors come from the Source Evaluation Matrix.
- **Skill 11 (Temporal Reasoning):** Time-related degradation factors come from the Temporal Metadata Matrix.
- **Skill 13 (Pattern Detection Across Known-Unknowns):** Confidence patterns — consistently low confidence in one area — feed into pattern detection as a situation indicator.

## Verification

- Given any conclusion, you can produce a confidence statement specifying the confidence level, basis, gaps, and relevant Known-Unknown entries.
- You can compute the overall confidence of a chain of reasoning using the chain rule (minimum confidence of any link).
- You can identify confidence degradation factors from metadata gaps and outpoints.
- You can distinguish between confidence levels (High/Medium/Low) using the defined criteria.
- You can express uncertainty in output appropriately for each confidence level.
- You do not present low-confidence conclusions as actionable recommendations without stating the limitations.
- You can update confidence levels as new data arrives or gaps are closed.
