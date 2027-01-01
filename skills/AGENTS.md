# skills/ — Project-Only Skills

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2027-01-01


## Purpose

This folder holds skills that are specific to this project. All shared skills live in the Freebuff global skills list, not here. The only project-only skill is `ask-advisor.md`.

## Ownership

- `ask-advisor.md` — `/ask-advisor`: helps pick the right skill for the task. Project-only; not in the global skills list.

## Local Contracts

- All shared skills are global Freebuff skills, available in every project:
  - Data Series evaluation skills: `01-outpoint-recognition` through `23-checklist-program` (includes `14-token-saver`, `session-closeout-archiving`, `18-evidence-anchored-verdicts`, `19-adversarial-rederivation`, `20-outpoint-case-capture`, `21-chat-log-survey`, `23-checklist-program`). Skill 17 (Pull the Thread) is merged into `05-investigation-and-string-pulling`. `17-pull-the-thread` and `22-skill-system-map` are not global skills.
  - Language-agnostic engineering skills, group-prefixed: `getting-started-01-setup-skills`, `main-flow-01-grill-with-docs` through `main-flow-06-retro`, `shaping-01-wayfinder` through `shaping-03-research`, `engineering-01-improve-codebase-architecture` through `engineering-05-implement-spec`, `productivity-01-grill-me` through `productivity-06-writing-for-agents`, `reference-01-pr` through `reference-05-tdd`.
- Global copies are the source of truth for shared skills. Do not keep local copies in this folder.
- Any new skill file added to this folder is project-only by default. To share it with every project, add it to the global skills list separately.
- Session-start skills are global: read `09-self-audit-and-known-unknowns` and `14-token-saver` from the global skills list.
- No local skill document may contradict the Data Series source material.

## Work Guidance

- Use `/ask-advisor` when unsure which global skill fits the current task.
- The main delivery flow is global: `/setup-skills` → `/grill-with-docs` → `/to-spec` → `/to-tickets` → `/implement` → `/code-review` → `/retro`.

## Verification

- [ ] Only project-only skill files (currently `ask-advisor.md`) exist in this folder
- [ ] `skills/AGENTS.md` lists every local skill and says which skills are global
- [ ] No stale references to removed local skill files remain in AGENTS docs

## Child DOX Index

No child AGENTS.md files. This directory is flat.
