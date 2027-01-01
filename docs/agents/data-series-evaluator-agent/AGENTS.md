# docs/agents/data-series-evaluator-agent/ — Data Series Evaluator Agent Operational Home

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Operational home for the Data Series Evaluator Agent. This agent performs full-cycle Data Series evaluations using Skills 1–8 on any subject presented; those skills live in the Freebuff global skills list (01-outpoint-recognition through 08-evaluation-review-and-correction).

## Ownership

- `agent.md` — Agent overview: quick reference, folder structure, what the agent does, activation, example output
- `trigger.md` — How to activate the agent
- `connections.md` — Tools and file access documentation
- `instructions/main.md` — Core system prompt with evaluation cycle
- `memory/lessons_learned.md` — Persistent notes, insights, lessons
- `output/demo_evaluation_example.md` — Demo evaluation showing how the agent applies all 8 skills in sequence
- `output/template.md` — Evaluation output template
- `skills/index.md` — Skill index for the agent

## Local Contracts

- Skills are used by the Data Series Evaluator Agent from the Freebuff global skills list (`01-outpoint-recognition` through `08-evaluation-review-and-correction`)
- The agent applies Skills 1–8 in sequence: Outpoint Recognition → Pluspoint Recognition → Ideal Scene Formulation → Data/Situation Analysis → Investigation → The Why → Programming → Review/Correction
- Evaluation output format: SITUATION, DATA, STATS, WHY, IDEAL SCENE, HANDLING (with Four Final Targets and dated completion status)

## Work Guidance

- When using the agent for project self-evaluation, capture outpoints per Skill 20 into docs/memory/outpoint_exemplars.md
- Evaluation reports should be saved to output/ or evals/
- Follow the Four Final Targets (DS 31) at the close of every evaluation

## Verification

- `agent.md` must reference skills from `../skills/` as modular thinking tools
- Evaluation output must follow the SITUATION/DATA/STATS/WHY/IDEAL SCENE/HANDLING format

## Child DOX Index

No child AGENTS.md files under this directory.
