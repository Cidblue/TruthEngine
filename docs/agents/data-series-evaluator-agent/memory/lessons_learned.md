# Memory — Lessons Learned

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


## Purpose

This folder stores persistent notes, insights, and lessons learned from Data Series evaluations conducted by this agent.

## Entry Format

Each entry should include:

- Date
- Subject/area evaluated
- Key finding or insight
- Stat movement (if measurable)

## Past Evaluations

### Entry 1: July 10, 2026 — Code Bug Priority Over Documentation

**Subject:** HoloVecSumMem — T7 N-scaling cliff and Gaussian noise in dead function

**Key Finding 1 (Priority):** When evaluating a system, the PRIMARY outpoint is always the code bug, not the documentation error. Documentation is secondary — it only becomes a problem because it fails to report the real problem. Don't mistake the symptom for the cause.

**Key Finding 2 (Verification):** A code path that looks like a bug may be dead code. Check whether the function is actually called before declaring it the cause of observed problems.

**What happened:**

- T7 N-scaling data showed NN improvement drops from +0.48 (N=5) to +0.015 (N=20) to +0.006 (N=50)
- The initial evaluation identified "documentation is out of date" as the Situation (4 outpoints in docs)
- But the REAL problem was a code bug: `holo_nn_train_on_memory()` was still using Gaussian noise (line 497) even though T6 proved Gaussian noise is theoretically inappropriate for superposition noise
- The documentation was just a symptom — it was wrong because it was describing a system with a bug
- HOWEVER: the function was **never called** from main.c, phase5_eval.c, or tests.c
- The actual T7 data came from `holo_nn_train_on_query_noise()` which already used real query noise
- The N-scaling cliff is a **real phenomenon** of the bottleneck autoencoder, not a bug
- The fix was still correct (preventative — prevents future bugs if someone calls the function), but it didn't change any observed behavior

**Lessons:**

1. Always check the code first. Documentation errors are usually symptoms of code errors. Fix the code, then update the docs.
2. Before declaring a code bug as the cause of a problem, verify the code path is actually executed. Dead code with wrong behavior is a latent bug, not an active one.

**Stat movement:** None — the fix was preventative, not curative.

---
_This memory file created: July 9, 2026_