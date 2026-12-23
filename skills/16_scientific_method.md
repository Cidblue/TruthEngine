# Skill 16: The Scientific Method

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**Source:** Universal scientific practice (hypothesis-driven investigation). Compliments the Data Series evaluation sequence — it is the operational research methodology used to TEST a hypothesis once one is formed (Skill 4/6/7 territory), and to DEBUG outpoints (Skill 1) in code, data, or behavior.

## Purpose

To give the agent a complete, explicit, step-by-step method for resolving a hypothesis-driven question — including test failures, unexplained results, and new territory. Ensures conclusions are evidence-based and reproducible, never guessed.

## The Complete Steps of the Scientific Method

1. **Observe / Ask a Question.** Look at the current scene (Skill 3 Ideal Scene, Skill 1 outpoints). Formulate a specific, answerable question about what is observed and why it is wrong or unknown.
2. **Research / Gather Background.** Review existing data, prior lessons, documentation, and reports. Determine what is already known and what data is missing (Skill 9 known-unknowns).
3. **Form a Hypothesis.** State a tentative, testable, falsifiable explanation for the question. A hypothesis must be specific enough to be confirmed or negated by a test, and should predict the outcome.
4. **Test the Hypothesis (Experiment).** Design and run the smallest experiment that can discriminate between the hypothesis and the alternatives:
   - isolate the variable,
   - change one thing at a time, keep everything else constant,
   - record observations and measurements.
5. **Collect Data.** Record the results objectively and completely, without omitting inconvenient data. Use timestamps, sequences, and concreteness (Skill 11 temporal reasoning).
6. **Analyze the Results.** Interpret the data — do they support, contradict, or partially support the hypothesis? Identify what the test actually showed, including negative results (negative results are data, not failures).
7. **Draw a Conclusion.** Commit to the data: accept, reject, or refine the hypothesis. State what is now known and what is NOT yet known (Known-Unknown Log, Skill 9).
8. **Communicate / Next Action.** Report the result and update the persistent record (lessons, docs, AGENTS.md, handoffs). If the hypothesis was rejected, iterate — return to step 3 or step 2. If accepted, state the new knowledge and plan the next incremental step — do not declare a root cause proven beyond a single test.

## Cycles

The Scientific Method is NEVER a single linear pass. It is a loop:

```
Observe → Research → Hypothesize → Test → Compare → Conclude → Communicate
                                     ↑                        │
                                     └── (reject/refine) ─────┘
```

When a test fails, the method requires you to cycle back with the new data — never to force the outcome to match the hypothesis.

## How and When to Use It

- **When:** ANY test fails, ANY behavior surprises, ANY hypothesis needs verification, ANY data needs interpretation.
- **How:** First frame the question (step 1). Then gather what's known (step 2). Then STATE THE HYPOTHESIS IN WRITING before testing (step 3) — this is what separates science from bug-chasing: a written prediction + a discriminating experiment. Then run the minimal test.
- **The test must discriminate:** if the predicted result and some other result would both produce the same observation, the test is not valid. A hypothesis is only accepted after a test that would have CONTradicted it if it were false.
- **Negative result = data:** when a test fails your hypothesis, record the failure, add the lesson, and re-cycle. Do not silently try the next experiment.

## Relationship to the Data Series Skills

- Skill 1 (outpoint recognition) supplies the observation for step 1.
- Skill 4 (data & situation analysis) and Skill 6 (the Why) supply the hypothesis-forming and reasoning steps.
- Skill 5 (investigation/string pulling) supplies step 2 and the "pull on a thread" investigation within a test.
- Skill 9 (self-audit + known-unknowns) applies as the meta-layer continuously.
- The final conclusion always goes through the closeout process (DOX pass, lessons, docs).

## Verification

- The question at step 1 is specific and singular.
- The hypothesis is written and falsifiable — it predicts a specific observable outcome.
- The test changed exactly one variable and ran without interference.
- The conclusion follows from the recorded data and states the limitation.
- A rejected hypothesis produced a NEW hypothesis, not a discarded test.
