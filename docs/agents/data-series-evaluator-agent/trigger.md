# Trigger — Data Series Evaluator Agent

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


## Activation Methods

### Manual Trigger (Recommended)

To activate the Data Series Evaluator Agent:

1. Present the AI with a situation, problem, or area to evaluate
2. Include any relevant data, context, or indicators
3. Ask: "Please run a full Data Series evaluation on this using all 8 skills"

**Example prompts:**

- "Evaluate the current state of the NN encoder integration. Here's the test results and code changes..."
- "Please conduct a Data Series evaluation on the capacity characterization. I want to know if we can improve beyond dim/10..."
- "Run the full 8-skill evaluation cycle on the structured representations implementation..."

### Example Command Format

```
Please conduct a Data Series evaluation on: [subject]
Include: [any specific data or context]
Use: Full 8-skill cycle with skill-by-skill granularity
```

## Expected Input

To perform a complete evaluation, provide:

- The subject/scene/area to evaluate
- Relevant data (reports, logs, observations, test results)
- Any indicators or concerns about the current state
- Optional: desired outcome or purpose of the evaluation

## Output Format

The agent will produce:

1. A formal evaluation in standard format (Situation, Data, Stats, Why, Ideal Scene, Handling)
2. Skill-by-skill analysis showing which skills were applied and when
3. Outpoint/pluspoint counts with specific names
4. Program targets with the Four Final Targets included
5. Recommendations saved to `output/` or `evals/` folders

## Skill Activation Granularity

The agent activates skills in thinking areas as needed:

- **Skill 1 (Outpoint Recognition):** When any data is examined, activate to identify all 14 outpoint types
- **Skill 2 (Pluspoint Recognition):** When investigating success periods or improvement
- **Skill 3 (Ideal Scene Formulation):** At the start of every evaluation, and to verify consistency
- **Skill 4 (Data and Situation Analysis):** Continuously during analysis
- **Skill 5 (Investigation and String Pulling):** When narrowing focus or tracing causes
- **Skill 6 (The Why):** When moving from situation to handling
- **Skill 7 (Evaluation Writing and Programming):** To structure the final output
- **Skill 8 (Review and Correction):** To validate the evaluation before completion

---
_Last updated: July 9, 2026_