# Skill 19: Adversarial Re-Derivation (Fresh-Context Audit)

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** E3.5 audit v2 review (Sep 2, 2026). The v1 audit's false verdicts
were found by the user, not the author. The author's knowledge of their own
intentions makes document gaps invisible — the author fills them from memory,
a fresh reader cannot. Separating author and auditor IN TIME removes the
intention-knowledge advantage. Once triggered, finding the outpoints was
mechanical (the evidence was already in the artifacts): the expensive part is
TRIGGERING the audit, not performing it. This skill is the trigger.

## Purpose

Before the current session builds on the previous session's conclusions,
re-derive the load-bearing ones from artifacts in fresh context.

## The Rule

At session start, after reading the handoff and program record:

1. **Select** the 1-2 most LOAD-BEARING claims of the previous session's work —
   the verdicts the current session's plan stands on (e.g., "E3 complete, all
   REFUTES paths exercised", "detector X validated", "no regressions").
2. **Re-derive** each from its artifacts, not from the handoff's summary:
   - Re-run or re-quote the receipt (bench re-run, summary re-read, code
     re-quote at file:line).
   - Deliberately search for contrary evidence (Skill 18, question 2).
3. **On failure** — if a claim fails re-derivation or cannot be re-derived:
   log a known-unknown in the program record and adjust the session plan
   BEFORE proceeding. Never silently build on an unverifiable claim.

## Scope Control

1-2 claims, timeboxed. Re-auditing everything every session is prohibitive.
Load-bearing = what the current session's targets depend on. Claims already
re-derived in a prior session need not repeat unless new contrary evidence
appeared. Prefer claims whose failure would silently corrupt downstream work
(those are the ones worth the adversarial stance).

## Why Fresh Context Works

- No intentions to defend — the auditor role has no stake in the claim.
- The author's summary compresses away exactly the details that would
  contradict it; the artifacts do not.
- It converts "be more vigilant" (attitude, unreliable) into "re-run this
  receipt" (procedure, reliable).

## Verification

- Each session's log shows which claims were re-derived and the outcome.
- A claim that later turns out false should be traceable to either "was not
  load-bearing" or "re-derivation missed it" — the second is a Skill 18
  checklist gap, the first means selection was wrong.
