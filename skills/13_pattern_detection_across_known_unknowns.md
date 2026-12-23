# Skill 13: Pattern Detection Across Known-Unknowns

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Data Series 4 (Data and Situation Analyzing), DS 10 (The Missing Scene), DS 11 (The Situation), DS 17 (Narrowing the Target), DS 18 (Summary of Outpoints), DS 30 (Situation Finding), DS 34 (Situation Correction), DS 50 (The Stages of Analysis)

## Purpose

To analyze the Known-Unknown Log (Skill 9) itself for patterns — finding the situation in the agent's own gaps. If the same metadata dimension keeps coming up missing across different data points, that is a situation. If confidence is consistently low in one area, that is a situation. This skill teaches the agent to do meta-analysis on its own unknown territory.

Where Skill 4 (Data and Situation Analysis) analyzes external data for outpoints and situations, this skill analyzes the agent's own data quality for patterns. It is the meta-cognitive layer that answers: "What don't I know, and what does that pattern of not-knowing tell me about the situation?"

## The Core Insight

A single Known-Unknown entry is a gap. Three Known-Unknown entries with the same missing metadata dimension is a **situation**.

The pattern of gaps is itself data. It tells you:

- Where your data collection is weak
- Which metadata dimensions you habitually neglect
- Where your reasoning is built on unverified foundations
- What you need to investigate next

## The Pattern Detection Framework

### Step 1: Cluster by Metadata Dimension

Take all open entries in the Known-Unknown Log. Group them by which metadata dimension is missing:

| Dimension                      | Entries                            | Count |
| ------------------------------ | ---------------------------------- | ----- |
| SOURCE                         | KUE-001, KUE-004, KUE-007, KUE-012 | 4     |
| TIME                           | KUE-002, KUE-008                   | 2     |
| TARGET                         | KUE-003                            | 1     |
| SEQUENCE                       | KUE-005, KUE-010                   | 2     |
| CLASSIFICATION                 | KUE-006                            | 1     |
| COMPLETENESS                   | KUE-009, KUE-011                   | 2     |
| IMPORTANCE                     | —                                  | 0     |
| IDENTITY/SIMILARITY/DIFFERENCE | —                                  | 0     |

**Rule:** Any dimension with 3+ entries is a pattern. Investigate it.

### Step 2: Cluster by Source

Group entries by the source of the data (if known):

| Source                 | Entries                   | Count |
| ---------------------- | ------------------------- | ----- |
| AI internal generation | KUE-001, KUE-003, KUE-007 | 3     |
| phase5_eval.exe output | KUE-002, KUE-005          | 2     |
| User statement         | KUE-004                   | 1     |

**Rule:** Any source with 3+ entries is a pattern. The source may be unreliable or the data from it may be systematically incomplete.

### Step 3: Cluster by Outpoint Type

Group entries by which outpoint was detected:

| Outpoint                   | Entries                   | Count |
| -------------------------- | ------------------------- | ----- |
| Omitted Data               | KUE-001, KUE-004, KUE-009 | 3     |
| Dropped Time               | KUE-002, KUE-008          | 2     |
| Wrong Target               | KUE-003                   | 1     |
| Altered Sequence           | KUE-005, KUE-010          | 2     |
| Incorrectly Included Datum | KUE-006                   | 1     |
| Wrong Source               | KUE-007                   | 1     |
| Contrary Facts             | KUE-011                   | 1     |

**Rule:** Any outpoint type appearing 3+ times is a pattern. It indicates a systematic problem in that area.

### Step 4: Cluster by Impact Level

Group entries by their IMPACT on conclusions:

| Impact | Entries                            | Count |
| ------ | ---------------------------------- | ----- |
| HIGH   | KUE-001, KUE-003, KUE-007, KUE-009 | 4     |
| MEDIUM | KUE-002, KUE-005, KUE-010          | 3     |
| LOW    | KUE-004, KUE-006, KUE-008, KUE-011 | 4     |

**Rule:** If 3+ HIGH impact entries are unresolved, do not finalize conclusions that depend on them. Investigate first.

### Step 5: Cross-Cluster Analysis

Look for intersections between clusters:

- **SOURCE + TIME:** Entries where both source and time are missing. These are the most unreliable data points.
- **SOURCE + HIGH IMPACT:** Entries where source is unknown AND the impact on conclusions is high. These are the most dangerous gaps.
- **OMITTED DATA + HIGH IMPACT:** Entries where a critical fact is missing. These are the most likely to cause wrong conclusions.
- **AI INTERNAL + any outpoint:** Entries where the agent generated the data itself. These are hallucination risk indicators.

## The Pattern-to-Situation Mapping

Once patterns are identified, map them to situations:

| Pattern                                 | Likely Situation                   | Action                                                                        |
| --------------------------------------- | ---------------------------------- | ----------------------------------------------------------------------------- |
| 3+ entries missing SOURCE               | Operating on unverified data       | Investigate sources. Cross-reference. Reduce confidence.                      |
| 3+ entries missing TIME                 | Temporal context ignored           | Construct timeline. Check for dropped time across all data.                   |
| 3+ entries from AI internal generation  | Hallucination risk in this area    | Require external verification. Flag all conclusions in this area.             |
| 3+ entries with HIGH impact unresolved  | Conclusion is not yet supportable  | Do not finalize. Investigate gaps first.                                      |
| 3+ entries with same outpoint type      | Systematic error in that dimension | Check if the outpoint is in the data or in the agent's processing.            |
| 3+ entries from same source             | Source may be unreliable           | Evaluate source credibility (Skill 10). Seek alternative sources.             |
| Confidence consistently LOW in one area | Area is not well understood        | This IS the situation. The Why may be "inadequate data collection in area X." |

### The Ironbound Rule Applied to Known-Unknowns

**WHERE YOU FIND OUTPOINTS, YOU WILL THERE ALSO FIND A SITUATION.** (DS 30)

Applied to the Known-Unknown Log: Where you find a cluster of gaps in one metadata dimension, you will there also find a situation in the agent's data quality. The situation is the systematic failure to populate that metadata dimension.

## The Meta-Situation Report

When a pattern is detected, produce a Meta-Situation Report:

```
META-SITUATION REPORT
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
PATTERN:      [which cluster was detected — e.g., "3+ entries missing SOURCE"]
AFFECTED AREA: [which part of the work is affected]
ENTRIES:      [list of relevant Known-Unknown entry IDs]
SITUATION:    [the situation indicated by the pattern]
WHY:          [why this pattern exists — e.g., "relying on AI internal generation without verification"]
IMPACT:       [how this affects current conclusions]
HANDLING:     [what to do about it — investigate, cross-reference, reduce confidence, etc.]
STATUS:       [Open / In Progress / Resolved]
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

### Example Meta-Situation Report

```
META-SITUATION REPORT
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
PATTERN:      3+ entries missing SOURCE dimension
AFFECTED AREA: NN denoising performance claims
ENTRIES:      KUE-001, KUE-004, KUE-007
SITUATION:    Operating on unverified source data for NN performance claims
WHY:          Relying on AI internal generation for performance numbers
              instead of running test_suite.exe with deterministic seed
IMPACT:       HIGH — NN improvement claims may be inflated or incorrect
HANDLING:     1. Run test_suite.exe to get empirical performance data
              2. Compare AI-generated claims to empirical results
              3. Update or discard claims that don't match
STATUS:       Open
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

## The Pattern Detection Cycle

This skill operates as a periodic check during work, not a continuous process:

### When to Run Pattern Detection

1. **After every 5 Known-Unknown entries created** — Check for emerging patterns.
2. **Before finalizing any conclusion** — Check if the conclusion depends on a patterned gap.
3. **When confidence is consistently Medium or Low in one area** — The pattern may be the situation.
4. **When a new piece of data resolves one gap but reveals another** — Check if the new gap fits an existing pattern.
5. **At the end of a session** — Archive the pattern analysis with the Known-Unknown Log.

### The Pattern Detection Procedure

```
1. Collect all open Known-Unknown entries
2. Cluster by metadata dimension → any dimension with 3+ entries?
3. Cluster by source → any source with 3+ entries?
4. Cluster by outpoint type → any outpoint with 3+ entries?
5. Cluster by impact → any impact level with 3+ HIGH entries?
6. Cross-cluster analysis → any dangerous intersections?
7. If patterns found → create Meta-Situation Report
8. If no patterns found → note "No patterns detected" and continue
9. Re-check after each new entry or after gaps are closed
```

## The Pattern Resolution Sequence

When a pattern is detected, resolve it before continuing with work that depends on it:

### Step 1: Investigate the Pattern

- For SOURCE patterns: Run Skill 10 (Source Credibility Assessment) on the affected data.
- For TIME patterns: Run Skill 11 (Temporal Reasoning) to construct timelines.
- For AI internal generation patterns: Run empirical tests or cross-reference with external sources.
- For HIGH impact patterns: Prioritize resolution over new work.

### Step 2: Close or Reduce Entries

- Resolve individual entries by acquiring the missing metadata.
- If an entry cannot be resolved, reduce its impact level if possible (e.g., the conclusion doesn't actually depend on it).
- If an entry remains HIGH impact and cannot be resolved, the conclusion that depends on it must be flagged.

### Step 3: Update the Meta-Situation Report

- Mark the report as "In Progress" while investigating.
- Mark as "Resolved" when the pattern is broken (fewer than 3 entries in the cluster).
- If the pattern cannot be broken, the situation is confirmed and must be handled.

### Step 4: Handle the Situation

- If the pattern reveals a systematic data quality problem, the handling is to fix the data collection process.
- If the pattern reveals a hallucination risk area, the handling is to require external verification for all work in that area.
- If the pattern reveals a source reliability problem, the handling is to find alternative sources.

## Integrating with Other Skills

- **Skill 1 (Outpoint Recognition):** The outpoints detected in external data are the raw material for Known-Unknown entries. Patterns in outpoint types across entries indicate systematic problems.
- **Skill 4 (Data and Situation Analysis):** This skill applies the same data/situation analysis methodology to the Known-Unknown Log. The Log is the data; the Meta-Situation Report is the situation analysis.
- **Skill 5 (Investigation and String Pulling):** The patterns detected tell the agent WHERE to investigate next. "3+ entries missing SOURCE" = investigate sources. "3+ entries from AI internal" = investigate by running empirical tests.
- **Skill 6 (The Why):** The pattern IS the Why for repeated errors. If every conclusion in an area is built on flagged data, the Why is "operating without adequate source data in area X."
- **Skill 9 (Self-Audit):** This skill is the periodic analysis of the Known-Unknown Log that Skill 9 produces. Skill 9 creates the entries; Skill 13 finds the patterns in them.
- **Skill 10 (Source Credibility):** SOURCE patterns feed directly into source credibility assessment. A pattern of missing sources across multiple data points is a source credibility situation.
- **Skill 11 (Temporal Reasoning):** TIME patterns feed into temporal reasoning. A pattern of dropped time across multiple data points is a temporal reasoning situation.
- **Skill 12 (Confidence Calibration):** Confidence patterns — consistently low confidence in one area — are detected by this skill and mapped to situations.

## Verification

- Given a Known-Unknown Log with 5+ entries, you can cluster entries by metadata dimension, source, outpoint type, and impact level.
- You can identify patterns (3+ entries in any cluster) and articulate what pattern exists.
- You can produce a Meta-Situation Report for each pattern detected.
- You can distinguish between:
  - **No pattern:** Gaps are isolated and unrelated
  - **Emerging pattern:** 2 entries in a cluster — monitor
  - **Confirmed pattern:** 3+ entries in a cluster — situation exists
- You can trace a pattern back to its root cause (the Why of the pattern).
- You can recommend handling for each pattern type.
- You can update the Meta-Situation Report as entries are resolved or new patterns emerge.
- You can determine when a pattern is resolved (fewer than 3 entries in the cluster).
