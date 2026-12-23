# ai_hero_skills — AI Hero Skills Adapted for C Stack

## Purpose

This directory contains a curated set of AI coding skills adapted from [aihero.dev/skills](https://www.aihero.dev/skills) for the C development stack. Each skill is modified to work with C codebases, following the existing Data Series skill conventions in this repository. The skills focus on strategic programming, domain modeling, codebase improvement, and building trust with AI agents in a C context.

## Organization

Skills are grouped into six categories. During a main session the groups are used in this order:

1. **Getting Started** — decide what to do (optional)
2. **Main Flow** — run 2.1 → 2.6 **in sequence, one after another**, from what is wanted to the deliverable
3. **Shaping** — create the shape of features
4. **Engineering** — good engineering practices
5. **Productivity** — operational/helpful utilities
6. **Reference** — lookup material

Within each group, skills are numbered (1.1, 1.2, ...) and files are named with that prefix so the intended sequence is visible on disk.

### Group 1 — Getting Started

| # | Skill | File | Status |
|---|-------|------|--------|
| 1.1 | /setup-matt-pocock-skills | `01-getting-started/01.1-setup-matt-pocock-skills.md` | Present |
| 1.2 | /ask-matt | `01-getting-started/01.2-ask-matt.md` | Present |

### Group 2 — Main Flow (sequential: 2.1 → 2.6, one after another)

| # | Skill | File | Status |
|---|-------|------|--------|
| 2.1 | /grill-with-docs | `02-main-flow/02.1-grill-with-docs.md` | Present |
| 2.2 | /to-spec | `02-main-flow/02.2-to-spec.md` | Present |
| 2.3 | /to-tickets | `02-main-flow/02.3-to-tickets.md` | Present |
| 2.4 | /implement | `02-main-flow/02.4-implement.md` | Present |
| 2.5 | /code-review | `02-main-flow/02.5-code-review.md` | Present |
| 2.6 | /retro | `02-main-flow/02.6-retro.md` | Present |

### Group 3 — Shaping

| # | Skill | File | Status |
|---|-------|------|--------|
| 3.1 | /wayfinder | `03-shaping/03.1-wayfinder.md` | Present |
| 3.2 | /prototype | `03-shaping/03.2-prototype.md` | Present |
| 3.3 | /research | `03-shaping/03.3-research.md` | Present |

### Group 4 — Engineering

| # | Skill | File | Status |
|---|-------|------|--------|
| 4.1 | /improve-codebase-architecture | `04-engineering/04.1-improve-codebase-architecture.md` | Present |
| 4.2 | /diagnosing-bugs | `04-engineering/04.2-diagnosing-bugs.md` | Present |
| 4.3 | /triage | `04-engineering/04.3-triage.md` | Present |
| 4.4 | /wizard | `04-engineering/04.4-wizard.md` | Present |
| 4.5 | /implement-spec | `04-engineering/04.5-implement-spec.md` | Present |

### Group 5 — Productivity

| # | Skill | File | Status |
|---|-------|------|--------|
| 5.1 | /grill-me | `05-productivity/05.1-grill-me.md` | Present |
| 5.2 | /handoff | `05-productivity/05.2-handoff.md` | Present |
| 5.3 | /to-questionnaire | `05-productivity/05.3-to-questionnaire.md` | Present |
| 5.4 | /teach | `05-productivity/05.4-teach.md` | Present |
| 5.5 | /wait-what | `05-productivity/05.5-wait-what.md` | Present |
| 5.6 | /writing-for-agents | `05-productivity/05.6-writing-for-agents.md` | Present |

### Group 6 — Reference

| # | Skill | File | Status |
|---|-------|------|--------|
| 6.1 | /pr | `06-reference/06.1-pr.md` | Present |
| 6.2 | /codebase-design | `06-reference/06.2-codebase-design.md` | Present |
| 6.3 | /domain-modeling | `06-reference/06.3-domain-modeling.md` | Present |
| 6.4 | /grilling | `06-reference/06.4-grilling.md` | Present |
| 6.5 | /tdd | `06-reference/06.5-tdd.md` | Present |

**Totals: 27 present skills / 0 placeholder slots / 27 total slots.**

## Ownership

- Skills are maintained by the project owner and adapted from Matt Pocock's aihero.dev skills
- Each skill documents its C-specific adaptations and C-specific work patterns
- Skills follow the Data Series skill format (Skills 1-32 per the repository convention)

## Local Contracts

- All skills must be valid markdown following the skill template found in `skills/09_self_audit_and_known_unknowns.md`
- Each skill documents its C-specific adaptations and C-specific work patterns (struct definitions, function signatures, include management, ownership conventions)
- Skills should be stack-agnostic but provide C-specific guidance where relevant
- Skills are composable — any skill may be revisited as needed during a development session
- Skill files live in their group subfolder; the numeric prefix in the filename matches the slot number above
- All 27 slots are now filled — no placeholders remain

## Work Guidance

- **Main session flow:** `/ask-matt` (01.2) → `/grill-with-docs` (2.1) → `/to-spec` (2.2) → `/to-tickets` (2.3) → `/implement` (2.4) → `/code-review` (2.5) → `/retro` (2.6). The six main-flow skills run one after another; do not skip a step because its output feeds the next.
- Start with **grill-with-docs** to establish domain language before C implementation
- Use **wayfinder** (03.1) to chart the C project as a map of decisions before implementation
- Use **domain-modeling** (06.3 reference) to create C-specific glossaries and ADRs
- Follow **improve-codebase-architecture** (04.1) to organize C code into deep modules
- Use **code-review** (02.5) to enforce C coding standards and verify correctness (memory management, const-correctness, include guards, opaque types, ownership)
- Apply **retro** (02.6) after each session to ratchet up automated checks
- Use **teach** (05.4) when encountering unfamiliar C concepts or patterns
- Reference **software-factory** concepts for automating repetitive C tasks

## Child DOX Index

No child AGENTS.md files yet. This directory is flat within each group subfolder.

### Skill Index

The Organization tables above are the authoritative index. The old flat `Skill List (21 total)` table has been superseded by the six-group organization; note that `to-tickets` was present in the directory but was missing from the old index.