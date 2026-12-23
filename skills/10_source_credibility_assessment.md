# Skill 10: Source Credibility Assessment

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Data Series 5 (Information Collection), DS 6 (Data Systems), DS 16 (Investigatory Procedure), DS 20 (More Outpoints), DS 29 (Outpoints, More), DS 34 (Situation Correction), DS 39 (Who-Where Finding), DS 45 (Examining Resources)

## Purpose

To systematically evaluate the credibility of any source of data, detect source-related outpoints (Wrong Source, Falsehood, Contrary Facts), and determine how much weight to give information based on its provenance. This skill expands the SOURCE dimension of the Metadata Inventory in Skill 9 into a full operational procedure.

Without source credibility assessment, the agent operates on data without knowing whether it can be trusted. A confident conclusion built on an unreliable source is still unreliable.

## The Source Credibility Framework

Every datum has a source chain. The source chain must be evaluated at every link.

### The Source Chain

```
[Original Source] → [Relay 1] → [Relay 2] → ... → [Current Agent]
```

Each link in the chain can introduce outpoints. The longer the chain, the more opportunities for data degradation.

#### Example:

- Original source: A sensor reading
- Relay 1: The person who read the sensor
- Relay 2: The person who wrote the report
- Relay 3: The person who summarized the report
- Current agent: Reading the summary

An outpoint at any link makes the datum less reliable. A Falsehood introduced at link 2 cannot be corrected by subsequent links.

## The 5 Source Credibility Factors

For every source in the chain, evaluate these 5 factors:

### 1. PROXIMITY — How close is this source to the original event or datum?

- **Primary source:** Direct observation, original document, sensor data. Highest credibility.
- **Secondary source:** Report from someone who talked to a primary source. Lower — introduces potential for altered sequence, dropped time, altered importance.
- **Tertiary or beyond:** Summary of summaries. Lowest credibility — each relay layer adds distortion.

**Pluspoint check:** Source is primary. Data comes directly from the event or original document.
**Outpoint check:** Source is tertiary+ without access to primary data. Heavy reliance on hearsay.

### 2. COMPETENCE — Is this source qualified to report on this specific subject?

- **Domain expertise:** Does the source have training, experience, or certification in the area?
- **Access:** Did the source have access to the data they're reporting?
- **Context:** Is the source reporting within their area of competence or outside it?

**Example (DS 6):** A source may be a "reliable source" on one subject but totally unreliable on another. Philby was a "reliable source" on Soviet espionage for 30 years while being a Russian spy — the error was his competence was never re-examined.

**Pluspoint check:** Source competence is established and matches the domain of the datum.
**Outpoint check:** Source is relied on for claims outside their known competence.

### 3. MOTIVE — Does this source have a reason to distort the data?

- **Direct interest:** Would the source benefit from the datum being believed or disbelieved?
- **Institutional bias:** Is the source representing an organization with a stake in the matter?
- **Personal investment:** Has the source publicly committed to a position on this topic?
- **Hidden agenda:** Could there be a reason the source wants to be believed that is not openly stated?

**Example (DS 20):** A president using the opinions of Soviet leaders to make a point with American voters — Wrong Source combined with questionable motive.

**Pluspoint check:** Source motive is transparent and aligned with truth-telling.
**Outpoint check:** Source has a known or discoverable stake in the outcome.

### 4. CONSISTENCY — Is this source consistent with other sources and with itself?

- **Internal consistency:** Does the source contradict itself across different statements?
- **External consistency:** Does the source agree with other independent sources on the same facts?
- **Temporal consistency:** Does the source's story change over time without explanation?

**Contrary Facts (DS 20):** Two statements from the same source on one subject that are contrary. One must be false, and the source's credibility is damaged regardless of which one.

**Pluspoint check:** Source is consistent internally, externally, and temporally.
**Outpoint check:** Source contradicts itself, other sources, or changes its story.

### 5. TRACK RECORD — What is this source's history of accuracy?

- **Verified claims:** How many of this source's past claims have been verified as true?
- **Known falsehoods:** How many of this source's past claims have been proven false?
- **Corrections:** Does the source acknowledge and correct errors when discovered?
- **Longevity:** Has the source been providing data for long enough to evaluate track record?

**Warning (DS 6):** The "Multiple Report" fallacy — if a report is heard from several areas or people it is "true." Frailty: Five informants could all have heard the same lie. Multiple reports from the same unreliable source chain do not increase credibility.

**Pluspoint check:** Source has a verified history of accurate reporting.
**Outpoint check:** Source has known falsehoods, or track record is unknown and unevaluated.

## The Source Evaluation Matrix

```
┌─────────────────┬─────────────┬─────────────┬─────────────┐
│   Factor        │  High (+)   │  Medium (=)  │  Low (-)    │
├─────────────────┼─────────────┼─────────────┼─────────────┤
│ 1. Proximity    │ Primary     │ Secondary   │ Tertiary+   │
│ 2. Competence   │ Domain      │ Related     │ Unrelated   │
│ 3. Motive       │ Transparent │ Unknown     │ Conflicting │
│ 4. Consistency  │ Full        │ Partial     │ Contradicts │
│ 5. Track Record │ Verified    │ Mixed       │ Unknown/Bad │
└─────────────────┴─────────────┴─────────────┴─────────────┘
```

### Scoring

- **4-5 High:** Source is highly credible. Data can be used with confidence, though the other 7 metadata dimensions must still be checked.
- **2-3 High:** Source is moderately credible. Data should be flagged with medium confidence. Cross-reference before relying on it for conclusions.
- **0-1 High or 3+ Low:** Source is low credibility. Data should not be used for conclusions without independent verification from a separate source chain.

## Source-Related Outpoints (from Skills 1 & 9)

| Outpoint                             | Source Dimension                                       | Detection Method                                                                                            |
| ------------------------------------ | ------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------- |
| **Wrong Source (DS 20, 29)**         | Information/orders from wrong source                   | Check if the source type matches the data. A private taking orders from a sergeant instead of a lieutenant. |
| **Falsehood (DS 2)**                 | Source may be fabricating                              | Check competence + motive + track record. Cross-reference with other sources.                               |
| **Contrary Facts (DS 20)**           | Two statements from same or different sources conflict | Compare statements. One must be false — cannot determine which from source alone.                           |
| **Added Inapplicable Data (DS 29)**  | Data from wrong source inserted to distract            | Check if source is relevant to the scene. If not, the data is likely inapplicable.                          |
| **"Reliable Source" Fallacy (DS 6)** | Source assumed reliable without re-evaluation          | Check if source credibility has been verified recently, or if it's being assumed.                           |
| **"Multiple Report" Fallacy (DS 6)** | Multiple reports assumed to confirm each other         | Check if the reports are from independent source chains or the same chain.                                  |

## How to Handle Unverifiable Sources

When source is unknown or cannot be verified (this is common in AI contexts):

1. **Note the gap** in the Known-Unknown Log (Skill 9).
2. **Reduce confidence** in the datum proportionally.
3. **Do not treat internally generated data as having external provenance.** An AI generating a statement from its training data cannot cite a specific source for that statement in most cases — this is a source gap.
4. **Cross-reference with other sources** if available. If two independent, verifiable sources agree, the datum is stronger.
5. **If the datum is critical and the source is unverifiable, require independent verification** before using the datum in a conclusion.

### The AI-Specific Source Problem

AI training data is a massive corpus without individual source tracking for most outputs. This means:

- **Most AI-generated statements have "Source: Unknown" as the default.** This is not a bug; it's a structural feature. The skill handles it by flagging every AI-generated statement that lacks source provenance.
- **The agent can cite specific sources when it has them** (e.g., from reading a file, from a tool output, from a web search result). These should be preferred.
- **When the agent generates data without specific provenance, it should flag itself** — this is the primary hallucination defense.

## Verification

- Given any piece of data, you can identify its source chain (or note that it has none).
- You can evaluate each link in the source chain across all 5 credibility factors.
- You can assign a credibility score (High/Medium/Low) based on the matrix.
- You can detect source-related outpoints: Wrong Source, "Reliable Source" fallacy, "Multiple Report" fallacy.
- You can distinguish between data from verifiable sources and internally-generated data without provenance.
- You can articulate why a source is or is not credible in terms of the 5 factors.
