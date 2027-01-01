# include/ — Layer 1 + Layer 2 Headers

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01 (Target 5 atom matcher API)  

## Purpose

Contains the Tensor Logic (TL) framework headers and Truth Engine rule library headers. Layer 1 (TL Framework) and Layer 2 (Truth Engine) live here. These headers define the data structures, parsing, Datalog KB, audit API, and semantic-synonymy service that the rest of the project depends on.

## Ownership

- `tensor_logic.h` — Dense/sparse tensor store, bilinear joins, TlDB3 engine, TlSparseRel (Layer 1)
- `tl_lang.h` — TL language: tokenizer, parser, Datalog KB (forward/backward chaining), AD engine (Layer 1)
- `truth_engine.h` — Outpoint rule library, audit API, per-finding confidence, pluspoint layer, verdict derivation, evaluation-only detector disable mask (Target 11), word-level lexicon loader/lookup (Target 2), claim atom canonical key `truth_atom_key()` (Target 3), word-level atom parse/match API `TruthAtom`/`truth_atom_parse_fields()`/`truth_atom_match()` (Target 5) (Layer 2)
- `sem_synonymy.h` — Semantic-synonymy service (Layer 2, stdlib-only)

## Local Contracts

- Layer 1 includes nothing from Layers 2–3
- Layer 2 includes ONLY: `tl_lang.h`, `tensor_logic.h`, C stdlib headers
- `sem_synonymy.h` includes ONLY C stdlib (no dependency on any Layer 1 or Layer 2 header)
- Header changes that affect the Layer 1/2/3 dependency rule require a DOX pass and parent AGENTS.md update

## Work Guidance

- When editing a header, verify that all including files still compile via `build.bat`
- Do not add dependencies from Layer 1 to Layers 2–3
- Do not add dependencies from `sem_synonymy.h` to any project header

## Verification

- `build.bat` must produce all four binaries without errors after any header change
- `bin_truth_engine_test.exe` must pass 372/372 after any header change

## Child DOX Index

No child AGENTS.md files under this directory.
