# Skill 18: Evidence-Anchored Verdicts (Receipt + Counter-Evidence + KUs)

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** E3.5 audit v2 review (Sep 2, 2026, user-forced). The v1 audit's
narrative verdicts ("none broken", "works as designed") carried no receipts and
survived until the user challenged them — while the same session's numeric
cross-checks (`claims_with` counter) caught a real bug UNPROMPTED. Numeric
verification self-executes; narrative verdicts do not. This skill makes verdict
integrity procedural instead of attitudinal. See `docs/memory/outpoint_exemplars.md`
for the case history.

## Purpose

Every verdict of the form "works / done / complete / correct / not broken /
impossible" must be anchored to evidence AT THE TIME IT IS WRITTEN. Narrative
verdicts are where unprompted self-audit fails; checking the plan is not
checking the premise.

## The Three-Question Rule

Every verdict answers:

1. **RECEIPT** — What artifact demonstrates this? Quote it (file:line, run
   output). A receipt must CONSTRUCT or DEMONSTRATE the claim, not merely fail
   to contradict it.
2. **COUNTER** — What is the strongest evidence AGAINST this verdict, and why
   doesn't it overturn it? Search deliberately; if nothing found, record WHAT
   you searched.
3. **KUS** — What was NOT verified? Attach known-unknowns. A COMPLETE with no
   KUs attached is unverified by definition (OC-003).

## Checklists by Verdict Type

- **"Detector works as designed"** — quote the injector AND the unit test that
  construct the canonical Data Series pattern; confirm bench recall on the
  detector's OWN type > 0 (OC-001: recall 0.000 with "works" claimed); confirm
  the pattern means what the outpoint's name claims (story rule, root
  AGENTS.md).
- **"Target COMPLETE"** — every acceptance criterion mapped to a receipt; KUs
  attached; milestone reconciled against the program's Ideal Scene, not just
  the checklist (OC-003).
- **"0 false positives / clean corpus"** — the run output.
- **"Deterministic"** — two-run byte comparison.
- **"Benchmark label matched"** — the story: what was measured, why the signal
  means that.
- **"Structurally impossible / cannot fire"** — name the component OUTSIDE our
  control. If none, restate as "not yet producible" + the path (conventions
  are ours; outpoints are the world's) (OC-002).

## Failure Signatures

- Two independent summary counters always equal (OC-004).
- "The unit test passes" as the receipt when the unit test was written from
  the same misunderstanding as the detector (OC-001).
- Recall 0.000 on a detector's own injection type while claiming it works.
- "COMPLETE" / "unblocked" with no KUs attached.
- Impossibility language without an external-constraint receipt.

## Verification

- Given any verdict in the repo's records, one can find (or establish the
  absence of) receipt + counter-evidence + KUs.
- Verdicts failing the rule are flagged and re-derived before further work
  builds on them (with Skill 19 for the load-bearing ones).
