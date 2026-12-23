# archive/ — Receipt Storage

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Receipt storage directory for superseded generated files and completed program checklists. Build logs, test outputs, debug scripts, one-off migrations, and archived programs live here — never at project root.

## Ownership

- `archive/build-artifacts/` — Build logs, test outputs, debug scripts, one-off verification scripts (session artifacts that must not leak into project root)
- `archive/programs/` — Completed program checklists (e.g., Program_Reorganization.md — moved here when a program is done)

## Local Contracts

- No build/test/debug output may remain at project root; all such artifacts go to `archive/build-artifacts/`
- Completed programs are moved to `archive/programs/` so they don't confuse current work
- Session closeout (Skill 15) archives superseded generated files into `archive/` subfolders

## Work Guidance

- Before ending a session, sweep project root for stray artifacts and move them to `archive/build-artifacts/`
- When a program/checklist is complete, move it from `docs/memory/` to `archive/programs/`
- `CURRENT_STATUS.md` should always reflect whether a program is active or archived

## Verification

- Project root must contain only expected files (AGENTS.md, CLAUDE.md, build.bat, bin_*.exe, and documented subdirectories)
- `archive/build-artifacts/` may contain any session artifacts without restriction

## Child DOX Index

No child AGENTS.md files under this directory.
