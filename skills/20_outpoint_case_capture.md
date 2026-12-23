# Skill 20: Outpoint Case Capture (Training Corpus Maintenance)

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** user directive (Sep 2, 2026): outpoints discovered in the project's
own work are future training data for the outpoint detectors — including
structurally computable ones. Corpus: `docs/memory/outpoint_exemplars.md`.

## Purpose

Convert outpoints found in the project's own work (self-audit or user-forced)
into context-rich labeled cases, for (a) agent recognition training and
(b) TruthEngine detector training/validation (E3.5 scope f).

## When to Capture

1. **At discovery** — immediately, while context is fresh (numeric self-audit
   hits, user corrections, review findings).
2. **At session closeout** — sweep `lessons_transient.md` and the session's
   work for outpoints not yet captured as cases (promoted rules capture the
   lesson; this captures the CASE).

## The Case Template

See `docs/memory/outpoint_exemplars.md` header for the full format:
OC-NNN / Title / Scene / Claim made (quoted) / Evidence available but
unweighed (receipts) / Outpoint (canonical # + why) / Correction / Catch
(procedural cue) / Detector label (what a future detector would need to
observe) / KU if partial.

## Rules

- **Sufficiency bar:** re-derivable wrongness — an independent reviewer could
  reconstruct why the mistake was attractive from the entry alone. Partial
  context (conversational work) → self-flag with a KU on the entry; never fake
  completeness.
- **Append-only; never consolidated away.** Rules live in the lessons files;
  cases live here — the case is the value.
- **User-forced discoveries count double:** record WHAT made the outpoint
  invisible to self-audit (the blind-spot mechanism is itself training data).
- **Capture numeric-audit successes too** (e.g., OC-004): contrast cases show
  which procedures work unprompted (numeric cross-checks) vs which need
  forcing (narrative verdicts) — that contrast calibrates Skills 18/19.
- **Detector label is mandatory** (or an explicit KU explaining why it can't
  be stated yet): the corpus exists to train detectors, so every case must say
  what an observer/detector would need to notice.

## Pluspoint Cases (deferred — user decision, Sep 2, 2026)

No pluspoint corpus yet. If a notable pluspoint occurs, record one line in the
relevant eval record — not a corpus. Revisit when pluspoint detectors are
designed (E5 confidence calibration will need them; harvestable retroactively
from eval records). Caution to preserve: absence of outpoint findings is NOT
evidence of a pluspoint — it means "no findings the current detector frame
knows to look for" (the frame-dependence trap, same class as OC-001).

## Verification

- Every case in the corpus has a receipt, a canonical-outpoint name, a catch,
  and a detector label (or explicit KU).
- Cases match the template; the corpus grows at closeout when outpoints were
  found during the session.
