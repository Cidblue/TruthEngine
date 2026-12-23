# Data Series Evaluator Agent

**Date:** 2026-11-30
**Created:** 2026-11-30 (copied from D:\C++\Dev\HoloVecSumMem archive)
**Revised:** 2026-11-30

## Quick Reference

A complete Data Series evaluation agent using all 8 skills in the proper sequence.

## Folder Structure

```
data-series-evaluator-agent/
├── instructions/
│   └── main.md          # Core system prompt with evaluation cycle
├── connections.md       # Tools and file access documentation
├── trigger.md           # How to activate the agent
├── memory/              # Persistent notes, insights, lessons
└── output/              # Evaluation reports and recommendations
```

## What This Agent Does

Performs full-cycle Data Series evaluations on any subject presented:

1. **Outpoint Recognition** (Skill 1) — Identifies all 14 types of illogical data
2. **Pluspoint Recognition** (Skill 2) — Recognizes logical data and successes
3. **Ideal Scene Formulation** (Skill 3) — Defines what should be there
4. **Data/Situation Analysis** (Skill 4) — Core evaluation cycle
5. **Investigation** (Skill 5) — Narrows focus, finds causes
6. **The Why** (Skill 6) — Finds real reason for problems/successes
7. **Programming** (Skill 7) — Writes formal evaluations and programs
8. **Review/Correction** (Skill 8) — Validates and debugs evaluations

## Activation

Ask: "Please run a Data Series evaluation on: [subject]"

The agent will use skills from `../skills/` as modular thinking tools during the analysis.

## Example Output

Evaluations are saved to `evals/` or `output/` in the standard format:

```
SITUATION: ______
DATA: ________
STATS: ________
WHY: _________
IDEAL SCENE: _
HANDLING: ____
```

_With Four Final Targets and dated completion status._