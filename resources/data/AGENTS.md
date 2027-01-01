# resources/data/ — Runtime Assets

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01 (FEVER claim frames for full word-level conversion)  

## Purpose

Holds runtime assets for the TruthEngine project. The canonical Data Series source document lives here and can never be altered. The word-level lexicon (program Target 2) also lives here and is loaded through the existing TL parser.

## Ownership

- `DataSeries(mostly cleaned).txt` — The Data Series source text (HCO Policy Letter of 26 April 1970R, revised 15 March 1975). **Can never be altered.** Reference it when designing or reviewing outpoint detectors.
- `Harness-Loop-Graph-Essay.md` — The "7 levels" essay (renamed from Harness-Loop-Graph.md to avoid confusion with docs/Harness-Loop-Graph.md)
- `lexicon.tl` — Word-level lexicon as plain TL facts (`LexWord`, `LexSense`, `LexFrame`, `LexSlot`, `LexPrep`, `LexModifier`, `LexHypernym`, `LexCompound`, `LexTemporal`). Loaded into its own `TlKB` by `truth_lexicon_load()` in Layer 2; queried by `truth_lexicon_lookup()` and the Target 5 atom matcher. Word forms, lemmas, predicate symbols, and classes are uppercase. Numeric values use N-tokens (`A1`..`A4` arity, `P1`..`P4` slot position) because TL fact arguments are identifiers. Multi-word values use an underscore (`tap_dancer`). Includes `MINUTE` and `READ` frames for the Target 4/5 homonym and sense tests, 31 general HalluMix atom-corpus frames (47 frames total), and 34 general FEVER claim frames for the 48 later-converted claims (81 frames total).

## Local Contracts

- `DataSeries(mostly cleaned).txt` is the canonical source document — it can never be altered
- No code changes may modify `DataSeries(mostly cleaned).txt`
- `lexicon.tl` must parse and load with the existing TL parser (`tl_parse` / `tl_kb_load`) — no new dependency and no Layer 2 rule change
- Lexicon relations use the `Lex` prefix and load into a separate KB from the world KB, so detectors do not scan them

## Work Guidance

- Reference `DataSeries(mostly cleaned).txt` when designing or reviewing outpoint detectors; do not edit it under any circumstances
- Extend `lexicon.tl` from real claims in small steps (program Targets 1–5); keep `LexWord`, `LexFrame`, and `LexSlot` consistent: a frame's arity equals its slot count, and a `TIME` frame ends with a `time` slot
- Test lexicon changes through `bin_truth_engine_test.exe` (`test_lexicon_sample_words`)

## Verification

- `DataSeries(mostly cleaned).txt` must remain byte-identical to the original copy from D:\C++\Dev\HoloVecSumMem
- `bin_truth_engine_test.exe` loads `lexicon.tl` and passes 372/372

## Child DOX Index

No child AGENTS.md files under this directory.
