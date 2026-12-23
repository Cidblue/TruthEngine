# Skill 17: Pull the Thread On

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Data Series investigation technique (Skill 5 / DS 16-17). "Pull the thread" = follow one causal lead as far as it goes before switching to another. A thread is any single suspect, variable, clue, or chain of causation. You pull it until it breaks (proven false or exhausted) — then you pick up the next thread.

## Purpose

To systematically resolve an issue by tracing a single causal chain to its end, rather than bouncing between hypotheses. The discipline is: **one thread at a time, pulled all the way to its conclusion** — this prevents the common error of abandoning a promising lead halfway to switch to another, which is how root causes get missed.

## When to Use It

Use "pull the thread on X" when:

- You have identified a specific suspect/variable/datum and want to establish whether it is the cause.
- A test failed and you need to trace the failure back to its source.
- You want to verify a chain of reasoning end-to-end.
- The investigation is turning circular — this skill forces linear depth.

## How to Use It

1. **Name the thread.** State which specific item you are pulling (e.g., "the W1 gradient path", "the flat-parser precedence of `Loss`", "the value of X at step s=2"). Be precise — a thread is one specific thing.
2. **State the prediction.** "If I follow this thread, I expect to reach \_\_\_\_." (This is the Scientific Method hypothesis at thread scale.)
3. **Follow the chain.** Step through each link in the causal chain in sequence, examining the actual state at each link. Do not skip links. Record the finding at each link.
4. **Reach the end.** The thread ends when:
   - it terminates in a root cause (a specific, correctable action or datum), OR
   - you have proven the thread does NOT connect (it exits to nothing), OR
   - it loops (returns to a prior state) — which is itself a finding: record the cycle and stop.
5. **Conclude.** State whether the thread connected or not, and what that means for the overall question. Update the known-unknowns (Skill 9).
6. **Next thread only after this one is exhausted.** Do not start a new thread until the current one has resolved (connected, proven-disconnected, or looped).

## Example

- Thread: "the `Loss` value in the `test_backprop_through_structure` equation."
- Pull: read the parsed statements → confirm the flat parser assembled `Loss = (((Y1-T1)*(Y1-T1)) + (Y2-T2))*(Y2-T2)` → the term `(Y2-T2)` is multiplied into the whole expression → W1/B1 gradients are polluted by the wrong cross-term → thread resolves: the parser has no operator precedence, so `+` and `*` share a level.
- Result: the thread connected and ended in a root cause.

## Rules

1. **One thread at a time.** Do not hold two threads open.
2. **Never abandon a thread early** — you must reach an end state (connected, disconnected, looped). Abandoning early is the primary outpoint (Skill 1: dropped time / omitted data).
3. **Push to the source.** "Software does not fail alone." If the software changed, ask what changed its input. Trace back past the symptom to the actual causal link.
4. **Record each link.** The trail must be reconstructible from the notes or the code state.
5. **The end state is a specific fact, not a feeling.** If you cannot state precisely what the thread ended at, you have not reached the end.

## Relationship to the Scientific Method (Skill 16)

- Use Skill 16 to frame the question and hypothesis.
- Use Skill 17 to execute step 4 (the experiment / investigation) by following the causal chain one link at a time.
- When a thread disconnects, you return to Skill 16 step 6 (analyze) and form a new hypothesis — then pull the new thread with Skill 17.

## Verification

- You named one specific thread before starting.
- You can list each link in the chain and what was found at that link.
- The thread reached a defined end state.
- You did not start a second thread until the first was finished.
- The conclusion states the exact link that resolved the chain.
