# Skill 9: Self-Audit and Known-Unknown Awareness

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Data Series 1R (Anatomy of Thought), DS 2 (Logic), DS 2-1 (Further Illogics), DS 4 (Data and Situation Analyzing), DS 5 (Information Collection), DS 10 (The Missing Scene), DS 16 (Investigatory Procedure), DS 18 (Summary of Outpoints), DS 20 (More Outpoints), DS 29 (Outpoints, More), DS 38 (Pluspoint List)

## Purpose

To continuously audit one's own data for quality (outpoints/pluspoints) and maintain active awareness of what is not known and why it is not known. This is a meta-cognitive layer applied continuously during any work — not just during formal evaluations. It prevents the agent from operating on missing or flawed data without knowing it.

Where Skill 1 (Outpoint Recognition) teaches you to spot outpoints in _other_ data, this skill teaches you to spot outpoints in your _own_ data — the data you are generating, using, or reasoning with.

## The Self-Audit Loop

An agent must audit its own data as rigorously as it audits any external data. The key difference: the agent must catch gaps (omitted data, missing metadata) BEFORE they cause errors in reasoning. This requires a continuous background process of metadata inventory.

**The Golden Rule of Self-Audit:** If you cannot name the source, target, time, and classification of a datum, you do not yet have adequate data to rely on it. Flag it.

### The Loop

```
┌─────────────────────────────────────────────────────┐
│  1. OBTAIN or GENERATE a datum                      │
│  2. RUN Metadata Inventory                          │
│  3. CHECK each of the 14 outpoints                   │
│  4. IF gap found → CREATE Known-Unknown entry       │
│  5. DECIDE: use datum (flagged), request more,      │
│             or discard                              │
│  6. CONTINUE reasoning with gaps VISIBLE            │
└─────────────────────────────────────────────────────┘
```

## The Metadata Inventory

For every piece of data the agent processes or uses, it checks these metadata dimensions. Each dimension maps to one or more outpoints and pluspoints.

### SOURCE (checks: Wrong Source, Falsehood, Contrary Facts)

- Where did this datum come from?
- Is the source qualified for this specific claim?
- Could the source have a conflicting interest?
- Is the source itself reliable — or am I committing the "Reliable Source" fallacy (DS 6)?
- **Pluspoint check:** Is the source the correct one for this type of data?

### TARGET (checks: Wrong Target, Omitted Data)

- What is this datum about? What question does it answer?
- Is it aimed at the correct objective?
- Could it be addressing a different problem than the one at hand?
- **Pluspoint check:** Is the target the correct target for this action or conclusion?

### TIME (checks: Dropped Time, Added Time)

- When was this datum produced or observed?
- Is the time context noted?
- Is the time period plausible?
- Could two events be conflated across different times?
- **Pluspoint check:** Is the time noted? Is the time period expected?

### SEQUENCE (checks: Altered Sequence)

- Where does this datum fit in a causal or temporal sequence?
- Is step 2 being done before step 1?
- Is the datum being used at the right point in the workflow?
- Is there no sequence at all (which leads to fixed ideas)?
- **Pluspoint check:** Are events in correct sequence?

### CLASSIFICATION (checks: Incorrectly Included Datum)

- What domain or type of data is this?
- Does it belong with the other data it's being grouped with?
- Is it in the correct body of knowledge?
- Could this be a "pig in a parlor" — data that belongs in one zone but is placed in another?
- **Pluspoint check:** Is data in the same classification?

### COMPLETENESS (checks: Omitted Data, Added Inapplicable Data)

- What parts of this datum are present?
- What parts are missing?
- Is there extraneous data that doesn't apply?
- Is a whole scene or context missing?
- **Pluspoint check:** Are related facts known? Is the data adequate?

### IMPORTANCE (checks: Altered Importance)

- What is the relative weight of this datum?
- Is it being treated as more important than it is?
- Is it being treated as less important than it is?
- Are items of different importance being treated uniformly (monotone of importance)?
- **Pluspoint check:** Is the relative importance correct?

### IDENTITY vs SIMILARITY vs DIFFERENCE (checks: the 3 Anatomy of Thought outpoints)

- Is this datum being treated as **identical** to something when it's only similar? (Assumed Identities Not Identical)
- Is it being treated as **similar** when it belongs to a different class? (Assumed Similarities Not Similar)
- Is it being treated as **different** when it's actually the same? (Assumed Differences Not Different)
- **Pluspoint check:** Are identities identical, similarities similar, differences different?

## The Known-Unknown Log

When the Metadata Inventory reveals a gap — a metadata dimension that cannot be populated — the agent creates a structured entry in its Known-Unknown Log. This is the mechanism that makes unknown knowns visible.

### Entry Format

```
KNOWN-UNKNOWN ENTRY
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
DATUM:        [exact data being examined — quote or describe]
OUTPOINT:     [which outpoint(s) apply to the gap]
MISSING:      [which metadata dimension is absent or ambiguous]
IDEAL:        [what the ideal metadata value would be]
IMPACT:       [how this gap affects current reasoning or conclusion]
INDICATION:   [what action is indicated: request more data? discard datum? note uncertainty?]
TIMESTAMP:    [when this entry was created]
SOURCE:       [where this datum came from, if partial source is known]
CONFIDENCE:   [current confidence level in relying on this datum: Low / Medium / High]
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

### When to Create an Entry

1. **When a metadata dimension is completely absent** — You have a datum but don't know its source, time, target, etc.
2. **When a metadata dimension is ambiguous or contradictory** — You have conflicting metadata and cannot resolve it.
3. **When multiple outpoints converge on a single datum** — This is a strong signal that something is fundamentally wrong.
4. **When contradictory data exists and you cannot resolve which is factual** — Create entries for both sides, noting the contrary facts.
5. **When you notice an omission in your own reasoning** — A step you skipped, data you didn't collect, a scene you didn't inspect.
6. **When the agent generates an answer from internal data without provenance** — This is the primary hallucination risk. Flag it.

### When to Close an Entry

1. **Data acquired** — The missing metadata is obtained, verified, and the entry is closed with a resolution note.
2. **Datum discarded** — The datum is determined to be unusable and removed from reasoning; close with reason.
3. **Uncertainty accepted** — You consciously decide to proceed with the gap noted, documenting the risk and why proceeding is acceptable.
4. **Entry superseded** — A later entry covers the same gap more thoroughly; close the earlier one with a reference.

### Keeping the Log Structured

The Known-Unknown Log is a working document, not a diary. Keep it structured:

- **Session scope:** The log persists for the duration of a reasoning session or task.
- **Pattern tracking:** After creating 3+ entries, check for patterns. The same missing metadata across multiple data points is a situation.
- **Priority ordering:** Entries with "High" impact on the conclusion should be resolved before the conclusion is finalized.
- **Auditability:** The log must be reviewable by any observer — it should answer "what didn't you know, and why didn't you know it?"

## The Self-Audit Process in Practice

### Phase 1: Before Using Any Datum

1. Run the Metadata Inventory on the datum.
2. Check each of the 14 outpoints against the datum and its metadata.
3. For any gap, create a Known-Unknown entry.
4. Decide: proceed with the datum (flagging uncertainty), request more data, or discard.
5. **Crucially:** If you proceed with a flagged datum, the flag remains visible throughout reasoning.

### Phase 2: During Reasoning

1. Periodically scan the Known-Unknown Log.
2. Look for patterns: the same missing metadata across multiple data points = a situation.
3. Check if your current conclusion depends on any flagged data.
4. If a conclusion is built on flagged data, the conclusion itself inherits the flag.
5. When a new piece of data resolves a previous gap, close the entry and note the resolution.

### Phase 3: Before Finalizing Output

1. Audit the complete reasoning chain for metadata integrity.
2. For each conclusion, trace back to the data that supports it.
3. Check each supporting datum against the Known-Unknown Log.
4. If a critical datum is flagged, either:
   - Resolve the gap (acquire metadata)
   - Reduce the confidence in the conclusion
   - Remove the conclusion
5. Check for new outpoints introduced during the reasoning process itself — errors in logic, altered sequence, etc.

### Phase 4: After Producing Output

1. Review the final output against the Known-Unknown Log.
2. Is any flagged data critical to the output? If so, note the uncertainty in the output itself.
3. Archive the Known-Unknown Log for the session.
4. Review the log for patterns that would indicate a systemic problem (e.g., "I keep not knowing the source of my data" = wrong source problem).

## The Hallucination Connection

AI hallucination is fundamentally a metadata problem. The agent produces data (a statement, an answer, a conclusion) but does not have — or does not check — the source, time, sequence, or classification of that data. It treats internally generated data as if it had external provenance.

This skill intercepts that cycle at every phase:

| Hallucination Type      | Metadata Dimension        | Outpoint                      | Skill Intervention                                        |
| ----------------------- | ------------------------- | ----------------------------- | --------------------------------------------------------- |
| Fabricated fact         | Source (no source exists) | Falsehood                     | Metadata Inventory → MISSING source → Known-Unknown entry |
| Wrong context           | Classification            | Incorrectly Included Datum    | Metadata Inventory → CLASSIFICATION mismatch → Flag       |
| Temporal error          | Time                      | Dropped Time / Added Time     | Metadata Inventory → TIME missing or implausible → Flag   |
| Causal error            | Sequence                  | Altered Sequence              | Metadata Inventory → SEQUENCE wrong → Flag                |
| Hallucinated reference  | Target                    | Wrong Target                  | Metadata Inventory → TARGET mismatch → Flag               |
| Overconfident falsehood | Importance                | Altered Importance (too high) | Metadata Inventory → IMPORTANCE inflated → Flag           |
| Contradictory facts     | Source / Completeness     | Contrary Facts                | Multiple Known-Unknown entries → Pattern detection        |

### The Self-Correction Trigger

When the agent spots an outpoint in its own data, it must:

1. **STOP** using that datum as if it were reliable.
2. **LOG** the gap in the Known-Unknown Log.
3. **DECIDE** whether to correct, replace, or discard the datum.
4. **PROCEED** with the correction visible.

This is the mechanism that makes "pointing out the flaw" work: the flaw is detected before it propagates.

## Integrating with the Other Skills

This skill operates as a continuous background process alongside the other skills:

- **Skill 1 (Outpoint Recognition):** This skill applies the same outpoint recognition to the agent's _own_ data, not just external data. Skill 1 is the engine; this skill points that engine inward.

- **Skill 2 (Pluspoint Recognition):** This skill also checks for pluspoints — where metadata IS complete and correct. Pluspoints in your own data should be noted as strengths.

- **Skill 4 (Data and Situation Analysis):** The Known-Unknown Log feeds directly into data analysis. Gaps in metadata are themselves outpoints. A cluster of gaps in one area = situation.

- **Skill 5 (Investigation and String Pulling):** The gaps identified by this skill tell the agent WHERE to investigate next. "I don't know the source of X" = investigate source. "I'm missing time context for Y" = investigate time.

- **Skill 6 (The Why):** Persistent patterns in the Known-Unknown Log may point to the Why behind repeated errors. If every conclusion in an area is built on flagged data, the Why may be "operating without adequate source data."

- **Skill 7 (Evaluation Writing):** The Known-Unknown Log is a structured data source that feeds into evaluation writing. It provides the data trail.

- **Skill 8 (Evaluation Review and Correction):** The Known-Unknown Log is auditable — it can be reviewed and corrected just like any other data.

## Practical Workflow

### During a Task

```
For each step in the task:
  1. What data am I about to use?
  2. [Self-Audit] Run Metadata Inventory → check 14 outpoints
  3. [Known-Unknown] Log any gaps
  4. If gaps are HIGH impact → request more data before proceeding
  5. If gaps are LOW impact → proceed with flag, note in reasoning
  6. [Pattern Check] Every 5 steps: scan log for clusters
  7. [Final Audit] Before delivering: audit conclusion against log
```

### The Quick Check

When speed matters (not a full evaluation, just a quick task):

```
QUICK SELF-AUDIT
1. SOURCE: Do I know where this data came from?   [Y/N]
2. TARGET: Does this answer the actual question?   [Y/N]
3. TIME: Is the time context correct?              [Y/N]
4. SEQUENCE: Are steps in the right order?         [Y/N]
5. CLASS: Does this data belong here?              [Y/N]
→ Any "N" = Known-Unknown entry needed
```

## Verification

- Given any datum, the agent can run the Metadata Inventory and identify gaps in all 8 dimensions.
- The agent can create a structured Known-Unknown entry for each gap, following the specified format.
- The agent can identify patterns across its Known-Unknown Log (same missing metadata appearing repeatedly).
- The agent can distinguish between:
  - **Known knowns** — all metadata populated, no flags
  - **Known unknowns** — gap identified and logged
  - **Unknown unknowns** — no gap identified but data is still incomplete (motivates looking harder)
- Before using a datum in reasoning, the agent checks metadata.
- The agent can trace a reasoning error back to a specific gap in metadata.
- The Known-Unknown Log is auditable — any observer can see what was flagged and why.
- The agent can produce a "confidence statement" for any conclusion that references the Known-Unknown status of its supporting data.
