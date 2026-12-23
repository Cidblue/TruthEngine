# Connections — Data Series Evaluator Agent

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


## Local Files and Folders

### Input Sources (Read Access)

- `skills/` — The 8 Data Series skill files that provide the evaluation framework
  - `01_outpoint_recognition.md` — Skill: Recognize the 14 types of illogical data
  - `02_pluspoint_recognition.md` — Skill: Recognize logical data and what is going right
  - `03_ideal_scene_formulation.md` — Skill: Define what should be there
  - `04_data_and_situation_analysis.md` — Skill: Core evaluation cycle
  - `05_investigation_and_string_pulling.md` — Skill: Investigatory procedure
  - `06_the_why.md` — Skill: Find the real reason
  - `07_evaluation_writing_and_programming.md` — Skill: Write formal evaluations and programs
  - `08_evaluation_review_and_correction.md` — Skill: Check evaluations, debug, apply final targets

### Output Destinations (Write Access)

- `evals/` — Evaluation reports and data
- `memory/` — Persistent notes, insights, lessons learned
- `output/` — Draft evaluations, reviewed reports

### Reference Materials

- `docs/ARCHITECTURE.md` — Project architecture and design decisions
- `docs/NN_Integration_Postmortem.md` — Lessons learned from past evaluations
- `evals/Phase5_Report.md`, `evals/Phase6_Evaluation.md` — Past evaluation reports

## Available Tools

The agent uses these tools via the AI assistant:

| Tool              | Purpose                                               |
| ----------------- | ----------------------------------------------------- |
| `read_file`       | Read data, code, reports, documentation               |
| `write_to_file`   | Write evaluation reports, notes, recommendations      |
| `search_files`    | Find patterns in codebase, locate relevant data       |
| `list_files`      | Explore directory structure, find available materials |
| `execute_command` | Run builds, tests, evaluations, data analysis         |

## External Systems

None currently. The agent works with local workspace data only.

## Authentication/Setup

No special authentication required. The agent operates within the current workspace with read/write access to project files.