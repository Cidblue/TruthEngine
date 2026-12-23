# Skill 11: Temporal Reasoning

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Data Series 2 (Logic), DS 2-1 (Further Illogics), DS 10 (The Missing Scene), DS 16 (Investigatory Procedure), DS 29 (Outpoints, More), DS 42 (Date Coincidence)

## Purpose

To systematically handle time-related metadata: detecting dropped time, added time, and altered sequence in complex multi-source data; constructing timelines; detecting anachronisms; and handling data without timestamps. This skill expands the TIME and SEQUENCE dimensions of the Metadata Inventory in Skill 9 into a full operational procedure.

Time is the most frequently mishandled metadata dimension. Dropped time produces a "peculiarly ferocious effect" (DS 2) — data from different time periods read consecutively without time assigned produces otherwise undetectable madness.

## The Three Time-Related Outpoints

### 1. DROPPED TIME (DS 2, DS 18)

Time that should be noted and isn't. A special case of omitted datum.

**Effect:** Data from different time periods is treated as if it belongs to the same time context. This produces false conclusions without any false data — the data is true, but its time context is missing.

**Example (DS 2):** "The whole country is torn by riots" — a discouraging statement about visiting in 1970 if one didn't know the report date of 1919.

**Detection:**

- Is there a timestamp on this datum?
- If not, can the time be inferred from context?
- What time period is the data _actually from_ vs. what time period is it being _treated as_?
- Could dropping the time change the meaning of the data?

### 2. ADDED TIME (DS 29)

The reverse of dropped time. Something taking longer than it possibly could, or two events occurring at the same moment involving the same person who could not have experienced both.

**Effect:** Physically impossible or implausible time relationships are presented as factual.

**Example (DS 29):** "I left for Saigon at midnight on April 21st, 1962, by ship from San Francisco. I took over my duties at Saigon on April 30th, 1962." — a ship would take two or three weeks.

**Detection:**

- Is the stated time period physically plausible for the action described?
- Can the same person/entity be in two places at the stated time?
- Does the duration match the nature of the event (e.g., a transatlantic flight vs. a cross-country walk)?

### 3. ALTERED SEQUENCE (DS 2, DS 18)

Things, events, objects, sizes in a wrong sequence. Doing step two before step one. The basic outness is **no sequence at all** — which leads to fixed ideas and disassociation.

**Effect:** Causal relationships are inverted. Effects appear before causes. The order of operations is scrambled.

**Example (DS 2):** "The ship left the dock and was loaded." — plainly made crazy by altering sequence.

**Detection:**

- Is there a clear sequence of events, or is there no sequence at all?
- Does the stated sequence match the logical or causal order?
- Could a cause appear after its effect?
- Is there a step missing between two events that would explain the transition?

## Temporal Reasoning Procedures

### Procedure A: Constructing a Timeline

When working with multiple data points from different times:

1. **Collect all timestamps.** For each datum, note: when it occurred, when it was recorded, and when it was received.
2. **Order by time.** Arrange all data points chronologically by their actual occurrence time.
3. **Identify gaps.** Where are the intervals between data points? Could something have happened in the gaps?
4. **Identify overlaps.** Do any data points claim to occupy the same time span? If so, are they compatible?
5. **Identify impossibilities.** Does any data point claim an impossible time (added time)?
6. **Identify ambiguities.** Does any data point lack a timestamp entirely (dropped time)?

### Procedure B: Detecting Dropped Time

1. For each untimestamped datum, ask: "When did this happen?"
2. If the time cannot be determined, this is dropped time. Flag it.
3. If the time can be inferred, note the inference and its certainty level.
4. Check if any two untimestamped data points are from different times but being treated as contemporaneous.
5. **The most dangerous form of dropped time** is when two pieces of data, each true in their own time, are placed side by side without time context — they produce a false picture.

#### The News Bulletin Test (DS 2)

Take two news bulletins from different years. Read them consecutively without dates. If the result seems plausible but is actually impossible (the events could not have occurred at the same time), dropped time was the cause.

### Procedure C: Detecting Added Time

1. For any stated time period, ask: "Is this physically plausible?"
2. Consider the mode of travel, communication, or action involved.
3. Consider whether the same person/entity can be in two places at the stated times.
4. Consider whether a process (manufacturing, healing, learning) takes less time than physically possible.
5. **Added time can also take the form of compression:** events that took weeks being described as happening in days.

### Procedure D: Sequence Analysis

1. **Identify the expected sequence.** For any process or chain of events, what is the logical order?
2. **Compare to the stated sequence.** Does the data match, reverse, or scramble the expected order?
3. **Check for no sequence.** If events are presented without any sequence at all, this is the most severe form — it indicates disassociation or fixed ideas.
4. **Check for missing steps.** If A is followed by C without B, there may be a hidden event in the gap.
5. **Look for reverse causality.** Is an effect presented as a cause, or a cause presented as an effect?

## Using Date Coincidence (DS 42)

Date coincidence is an investigatory technique — how you locate causes by aligning events in time.

### The Core Method

1. **Find a change point.** When did a stat go up? When did a stat go down? When did a behavior change?
2. **Identify the time of change.** Note the exact date if possible.
3. **Look for coincident events.** Who arrived or left at that time? What decision was made? What external event occurred?
4. **Narrow by discarding.** Of all coincident events, which ones are not plausible causes? Discard them.
5. **Test the candidate.** If person X arrived and stats went up, did stats go down when person X left? This is the double-check.

### Example (DS 42):

An evaluator traced when a certain person came to Flag and when the person went back. This showed the person was the genius of that org — when this person left, the roof fell in. When she was put on the right post, the org did well ever since.

### Date Coincidence as Source Evaluation

When a source claims a causal relationship, check:

- Does the timing support the claim? (Cause must precede effect.)
- Could the claimed cause be an effect of something else that happened earlier?
- Is there a coincident event that is a more plausible cause?

## The Temporal Metadata Matrix

```
┌────────────────────────┬─────────────────────────────┬─────────────────────────────┐
│  Metadata Item         │  Pluspoint (Present)        │  Outpoint (Absent/Bad)      │
├────────────────────────┼─────────────────────────────┼─────────────────────────────┤
│ Event Time             │  Timestamp noted            │  Dropped Time               │
│ Duration               │  Plausible for activity     │  Added Time                 │
│ Sequence               │  Logical order              │  Altered Sequence           │
│ Time Source            │  Clock, document, witness   │  Unknown                    │
│ Time Zone              │  Specified                  │  Ambiguous                  │
│ Relative Time          │  "Before X", "After Y"      │  "Sometime" (no anchor)     │
│ Time Regularity        │  Regular intervals          │  Irregular, unexplained     │
│ Time Consistency       │  Agrees with other data     │  Contradicts other data     │
└────────────────────────┴─────────────────────────────┴─────────────────────────────┘
```

## Handling Data Without Timestamps

When a datum has dropped time (no timestamp and no inferable time):

1. **Flag the datum** in the Known-Unknown Log (Skill 9) under the TIME dimension.
2. **Do not assume it belongs to the current time context.** It could be from any period.
3. **If the datum must be used, state the time assumption explicitly** and note the confidence level.
4. **Look for time anchors.** Does the datum reference events, people, or technologies that have known time periods? (e.g., mentioning "smartphone" anchors to post-2007; mentioning "typewriter" anchors to pre-1990s in most contexts.)
5. **If multiple untimestamped data are used together, check if they could be from different times.** This is the most common error — assuming two things are contemporaneous when they are not.

### The Anchor Method

When a timestamp is missing but can be inferred:

| Anchor Type             | Example                                   | Strength |
| ----------------------- | ----------------------------------------- | -------- |
| **Named event**         | "After the merger" → post-merger date     | Strong   |
| **Technology**          | "Using a Model T" → 1908-1927             | Strong   |
| **Person's age/role**   | "When I was CEO" → specific tenure period | Medium   |
| **Cultural reference**  | "Like in Friends" → post-1994             | Medium   |
| **Setting description** | "The city had no streetlights" → pre-1900 | Weak     |
| **Language/style**      | "Groovy" → 1960s-1970s                    | Weak     |

## Integrating with Other Skills

- **Skill 1 (Outpoint Recognition):** Temporal reasoning is a specialized application of outpoint recognition for time-related data.
- **Skill 4 (Data and Situation Analysis):** Temporal outpoints often cluster around a situation. If multiple data points from the same source have dropped time, the source credibility (Skill 10) should be evaluated.
- **Skill 5 (Investigation and String Pulling):** Date coincidence (DS 42) is an investigatory technique — this skill provides the structured method for applying it.
- **Skill 9 (Self-Audit):** The time and sequence dimensions of the Metadata Inventory are expanded here into full procedures.
- **Skill 10 (Source Credibility):** A source that consistently drops time or has implausible time claims is less credible.

## Verification

- Given any set of data points, you can construct a timeline ordering them by time.
- You can identify dropped time (missing timestamps) and flag it.
- You can identify added time (implausible durations or simultaneous impossible events) and flag it.
- You can identify altered sequence (wrong order, missing steps, no sequence) and flag it.
- You can use date coincidence to identify candidate causes for changes in metrics or behavior.
- You can distinguish between data with known time, inferred time, and unknown time.
- You can articulate the time-related outpoints present in a body of data and their likely effects on conclusions.
