---
name: session-closeout-archiving
description: Automatically archive generated files that are no longer needed at session closeout, into the appropriate archive/ subfolder of their parent directory. Runs alongside the DOX pass. Conservative by default — never archives files still in use or planned for future use.
---

# Session Closeout Archiving

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


Keep the workspace decluttered by moving superseded or obsolete generated files into the appropriate `archive/` subfolder at the end of each session. This is an operational/meta skill (like Skill 14) that runs at session closeout, alongside the DOX pass.

## Core Principle

**When in doubt, do NOT archive.** Archiving is irreversible in practice (files are moved out of the working area). Only archive files that are clearly no longer needed. If a file is still referenced, still in use, or might be used in the future, leave it in place.

## When This Skill Runs

- **At session closeout** — after the DOX pass, as a final cleanup step.
- **On request** — when the user asks to declutter, archive, or clean up the workspace.

## The Archiving Decision

For each candidate file, run this checklist. **Any "no" means do NOT archive.**

1. **SUPERSEDED?** — Is there a newer file that replaces it? (e.g., a newer handoff, a newer report, a newer model)
2. **NOT REFERENCED?** — Is it no longer referenced by any current doc, AGENTS.md, or code path?
3. **NOT ACTIVE?** — Is it not the current/live version of anything (e.g., not the current handoff, not the live model)?
4. **NOT PLANNED?** — Is it not mentioned in `docs/Next_Steps.md` or any current plan as something to be used/continued?
5. **HISTORICAL VALUE?** — Is it worth keeping for the record (even if not needed day-to-day)?

**Archive only if ALL of 1-4 are true AND 5 is true.** If any of 1-4 is false, the file is still needed — leave it.

## Where to Archive

Archive into the `archive/` subfolder of the file's **parent directory**:

| File location                           | Archive to              |
| --------------------------------------- | ----------------------- |
| `docs/agents/handoff_*.md` (older)      | `docs/agents/archive/`  |
| `evals/data/test_results_*.txt` (older) | `evals/archive/`        |
| `evals/*.bin` (older models)            | `evals/archive/models/` |
| `evals/*.md` (older reports)            | `evals/archive/`        |
| Any other generated file                | `<parent>/archive/`     |

**Rules:**

- Create the `archive/` subfolder if it does not exist.
- Keep the archive chronological (oldest first).
- Do NOT delete archived files — they are the durable record.
- If a parent already has an `archive/` folder with an AGENTS.md, follow its local contracts.

## What to Archive (Common Cases)

- **Older handoffs** — when a new handoff is written, archive the previous current handoff (keep only the newest in the working area).
- **Older test result logs** — timestamped logs that have been superseded by newer runs (keep the latest / the CI stable path).
- **Older model files** — superseded trained models (keep only the most recent live model).
- **Older reports** — superseded evaluation reports or research notes that have been replaced by a current version.

## What NOT to Archive

- **The current/live version** of anything (current handoff, live model, current report).
- **Files referenced by any current AGENTS.md, doc, or code path.**
- **Files mentioned in `docs/Next_Steps.md` or any current plan** as to-be-used/continued.
- **Files the user explicitly wants kept.**
- **Source code** — never archive source files; only generated artifacts.
- **Anything you are unsure about** — leave it and note it for the user.

## The Closeout Procedure

At session closeout, after the DOX pass:

1. **Inventory** — list generated files created or superseded this session (handoffs, logs, models, reports).
2. **Run the Archiving Decision** on each candidate.
3. **Archive** — move qualifying files into the appropriate `archive/` subfolder.
4. **Update the DOX chain** — if the archive move affects any AGENTS.md (ownership, index, or local contracts), update it (this is part of the DOX pass).
5. **Report** — tell the user what was archived and why, and what was intentionally left in place.

## Verification

- No active/current/referenced file was archived.
- All archived files are in the correct `archive/` subfolder of their parent.
- The DOX chain reflects any archive moves.
- The user was informed of what was archived and what was left.

## Relationship to Other Skills

- **Skill 9 (Self-Audit)** — applies the same metadata rigor: check source, target, time, and importance before archiving.
- **Skill 14 (Token-saver)** — archiving keeps the workspace lean, reducing future context bloat.
- **DOX pass** — the archiving skill runs alongside the DOX pass; DOX updates the AGENTS.md chain for any archive moves.
