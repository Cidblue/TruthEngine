# src/ — Layer 2 C Sources

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2027-01-01  

## Purpose

Contains the Layer 2 C source files that implement the Truth Engine: outpoint detectors, audit API, claim verification, synthetic benchmark, and semantic-synonymy service implementation. These files are compiled into the four standalone binaries.

## Ownership

- `truth_engine.c` — TruthEngine Layer 2 implementation (all outpoint detectors, claim-side detectors, pluspoint layer, verdict derivation, word-level lexicon loader/lookup, claim atom canonical key `truth_atom_key()` Target 3, atom parser/matcher `truth_atom_parse_fields()`/`truth_atom_match()` Target 5)
- `truth_verify.c` — Claim verification runner (Target D): 3-way verdict, E2 semantic fallback, findings-first derivation; `--disable "<outpoint name>"` leave-one-out mask (Target 11); relation pair key delegates to `truth_atom_key()` (Target 3); atom manifest columns + lexicon + named decline paths (Target 5)
- `truth_bench.c` — Outpoint-injection benchmark harness; clean-corpus pluspoint block
- `truth_engine_test.c` — Truth engine acceptance tests (372 checks)
- `sem_synonymy.c` — Semantic-synonymy service implementation
- `sem_synonymy_test.c` — Semantic-synonymy standalone tests
- `tl_lang_test.c` — TL Language acceptance tests (280 checks)

## Local Contracts

- Layer 2 C sources include ONLY: `tl_lang.h`, `tensor_logic.h`, C stdlib headers
- `sem_synonymy.c` includes only `sem_synonymy.h` and C stdlib
- Must compile via `build.bat` without errors

## Work Guidance

- When editing a C source, run `build.bat` and `bin_truth_engine_test.exe` to verify no regressions
- Never add Layer 3 or external dependencies to Layer 2 C sources
- Test files (`*_test.c`) are compiled into their respective test binaries

## Verification

- `build.bat` produces all four binaries: `bin_truth_bench.exe`, `bin_truth_engine_test.exe`, `bin_truth_verify.exe`, `bin_sem_synonymy_test.exe`
- `bin_truth_engine_test.exe` passes 372/372
- `bin_sem_synonymy_test.exe` passes with 0 failures

## Child DOX Index

No child AGENTS.md files under this directory.
