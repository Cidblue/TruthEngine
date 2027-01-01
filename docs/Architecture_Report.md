# Architecture Report: TruthEngine

**Generated:** Nov 21, 2026  
**Scope:** Layer 1 (TL Framework) + Layer 2 (Truth Engine) + Layer 3 (Python tools)  
**Method:** global skill `engineering-01-improve-codebase-architecture` scan (old local path `skills/ai_hero_skills/04-engineering/04.1-improve-codebase-architecture.md`, removed 2027-01-01)

---

## Before — Current Module Structure

### Physical layout

```
include/                          Layer 1 + Layer 2 headers
  tensor_logic.h                  TL tensor math, TlDB3 engine, TlSparseRel   (single-header, ~1080 lines)
  tl_lang.h                       TL language: tokenizer, parser, Datalog KB, AD engine  (single-header, ~3130 lines)
  truth_engine.h                  Outpoint rule library + audit API              (~3980 lines, declarations + ALL static implementations)
  sem_synonymy.h                  Semantic-synonymy service                    (clean: opaque handle + declarations only)
src/                              Layer 2 C sources
  truth_bench.c                   Outpoint-injection benchmark harness         (defines TRUTH_ENGINE_IMPLEMENTATION)
  truth_engine_test.c             Acceptance tests                             (defines TRUTH_ENGINE_IMPLEMENTATION)
  truth_verify.c                  Claim-verification runner (Target D)         (defines TRUTH_ENGINE_IMPLEMENTATION + includes sem_synonymy.h)
  sem_synonymy.c                  Semantic-synonymy implementation             (defines SEM_SYNONYMY_IMPLEMENTATION)
  sem_synonymy_test.c             Semantic-synonymy tests
tools/                            Layer 3 Python tooling (stdlib-only)
docs/                             Design docs
evals/truth/                      Training data + program record
```

### Layering

```
Layer 3  Ingestion & tooling      tools/truth_*.py   (Python, stdlib-only)
         ---------------------------------------------
Layer 2  Truth Engine             include/truth_engine.h, src/truth_*.c
         ---------------------------------------------
Layer 1  TL Framework             include/tl_lang.h -> include/tensor_logic.h
```

---

## Before — C Analysis Metrics

| Metric | Finding | Severity |
|--------|---------|----------|
| **Include depth** | `truth_bench.c` → `tl_lang.h` → `tensor_logic.h` = 3 levels deep. `truth_engine.h` itself includes `tl_lang.h` which includes `tensor_logic.h`. Every `.c` that includes `truth_engine.h` transitively pulls in both Layer 1 headers. | Medium |
| **Header coupling** | `truth_engine.h` (3980 lines) is included by `truth_bench.c`, `truth_engine_test.c`, `truth_verify.c`. All three pull in the **entire** implementation (14 detectors + claim-side + provenance-chain + pluspoint layer + verdict derivation + all helpers) as `static` functions — duplicated in every TU. | High |
| **Module independence** | `truth_bench.c`, `truth_engine_test.c`, `truth_verify.c` **cannot** be compiled in isolation. Each must `#define TRUTH_ENGINE_IMPLEMENTATION` and `#include "truth_engine.h"`, dragging in the full implementation. Only `sem_synonymy.c` compiles cleanly from its own header. | High |
| **Opaque pattern** | **Violated** across Layer 2. `TruthFinding`, `TruthClaim`, `TruthVerdictDerivation` are fully exposed structs with direct member access. Callers manipulate `out[n].relation`, `out[n].args[i]`, etc. directly. `TlDB3` in `tensor_logic.h` is also fully exposed (all members public). `sem_synonymy.h` is the **only** header that follows the opaque pattern correctly (`typedef struct SemSynonymy SemSynonymy;` defined in `.c`). | High |
| **Include guards** | Present on all headers (`TENSOR_LOGIC_H`, `TL_LANG_H`, `TRUTH_ENGINE_H`, `SEM_SYNONYMY_H`). | OK |
| **Const-correctness** | Mixed. Public API functions correctly take `const TlKB *kb` (read-only). But internal helpers and some parameters in `truth_verify.c` / `truth_bench.c` lack `const` where appropriate (e.g., string buffers that are only read). | Medium |
| **Memory management** | `malloc`/`free` pairs exist in all init/free functions (`tl_kb_init`/`tl_kb_free`, `tl_ad_init`/`tl_ad_free`, `sem_synonymy_create`/`sem_synonymy_free`). However: `truth_verify.c` uses `strdup()` without NULL checks in several places; `tl_lang.h` implementation has `malloc` paths without error handling; `realloc` in `truth_bench.c` `sb_add` exits on OOM (acceptable for a benchmark). | Medium |

---

## Before — Include Dependency Graph

```
truth_bench.c
  ├── tl_lang.h          (TL_LANG_IMPLEMENTATION)
  │     └── tensor_logic.h
  └── truth_engine.h     (TRUTH_ENGINE_IMPLEMENTATION)
        └── tl_lang.h
              └── tensor_logic.h

truth_engine_test.c
  ├── tl_lang.h          (TL_LANG_IMPLEMENTATION)
  │     └── tensor_logic.h
  ├── truth_engine.h     (TRUTH_ENGINE_IMPLEMENTATION)
  │     └── tl_lang.h
  └── sem_synonymy.h     (opaque, C stdlib only)

truth_verify.c
  ├── truth_engine.h     (TRUTH_ENGINE_IMPLEMENTATION)
  │     └── tl_lang.h
  │           └── tensor_logic.h
  └── sem_synonymy.h     (opaque, C stdlib only)

sem_synonymy.c
  └── sem_synonymy.h     (C stdlib only — fully independent)
```

**Problem:** `truth_engine.h` is the coupling hub. Every Layer 2 `.c` file that uses the audit API gets the **full implementation** (all ~3100 lines of static detector code) injected into its translation unit. This means:
- Binary bloat: each of `truth_bench.exe`, `truth_engine_test.exe`, `truth_verify.exe` carries its own duplicate copy of every detector.
- Compile time: changes to any detector force recompilation of all three TUs.
- No sharing: a bug fix in one detector's static code must be recompiled into every binary separately.

---

## Before — Key Structural Problems (detailed)

### 1. `truth_engine.h` is a 3980-line monolith

The header contains, under `#ifdef TRUTH_ENGINE_IMPLEMENTATION`:

- All helper functions (`entity_class`, `prov_val`, `prov_has`, `prov_is_neg`, `pair_val`, `level_of`, `rel_declared_1arg`, `entity_class_of`, `before_holds`, `add_finding`, `prov_field_for_arg`, `claim_content_from_prov`)
- Pluspoint layer plumbing (`truth_scope_mark`, `truth_scope_log_*`, `truth_scope_totals`, `truth_scope_*`)
- All 14 outpoint detectors (`audit_omitted_data`, `audit_dropped_time`, `audit_added_time`, `audit_altered_sequence`, `audit_contrary_facts`, `audit_wrong_source`, `audit_incorrectly_included_datum`, `audit_falsehood`, `audit_ungrounded_assertion`)
- All 4 claim-side detectors (`audit_claim_contrary_facts`, `audit_value_exclusive`, `audit_claim_falsehood`, `audit_claim_omitted_data`)
- All 3 provenance-chain detectors (`audit_provenance_chain`, `audit_fact_time`, `audit_nested_provenance`)
- Both verdict derivation functions (`truth_engine_derive_verdict`, `truth_engine_derive_verdict_ex`)

All are `static`. Each `#include` of `truth_engine.h` with `TRUTH_ENGINE_IMPLEMENTATION` defined produces a complete private copy.

### 2. No `.c` file for Layer 2 implementation

Layer 2 has **no implementation `.c` file of its own** (except `sem_synonymy.c`). The implementation lives entirely in the header, included textually by each consumer. This is the opposite of the opaque pattern the skill recommends.

### 3. `TlDB3` and other Layer 1 structs are fully exposed

`TlDB3` (in `tensor_logic.h`) exposes `Emb`, `EmbRel`, `Core`, `DB`, `DB_valid`, `rng` directly. `TlKB`, `TlADVar`, `TlFact`, `TlRelation`, `TlRule` (in `tl_lang.h`) are similarly fully exposed. While Layer 1 is designed as a self-contained single-header library (by intent), Layer 2 should not repeat this pattern.

---

## After — Proposed Module Structure

### Physical layout (proposed)

```
include/                          Layer 1 + Layer 2 headers
  tensor_logic.h                  (unchanged — Layer 1 single-header, by design)
  tl_lang.h                       (unchanged — Layer 1 single-header, by design)
  truth_engine.h                  **Declarations only** (~200 lines: structs, enums, function decls)
  sem_synonymy.h                  (unchanged — already clean)
src/                              Layer 2 C sources
  truth_engine.c                  **NEW** — all Layer 2 implementation (~3100 lines moved from header)
  truth_bench.c                   Benchmark (links truth_engine.c, no TRUTH_ENGINE_IMPLEMENTATION)
  truth_engine_test.c             Tests (links truth_engine.c, no TRUTH_ENGINE_IMPLEMENTATION)
  truth_verify.c                  Claim runner (links truth_engine.c, no TRUTH_ENGINE_IMPLEMENTATION)
  sem_synonymy.c                  (unchanged)
  sem_synonymy_test.c             (unchanged)
```

### Proposed layering (unchanged — already correct)

```
Layer 3  Ingestion & tooling      tools/truth_*.py
         ---------------------------------------------
Layer 2  Truth Engine             include/truth_engine.h + src/truth_engine.c
         ---------------------------------------------
Layer 1  TL Framework             include/tl_lang.h -> include/tensor_logic.h
```

---

## After � Include Dependency Graph (proposed)

```
truth_bench.c
  ├── tl_lang.h          (TL_LANG_IMPLEMENTATION)
  │     └── tensor_logic.h
  └── truth_engine.h     (declarations only)

truth_engine_test.c
  ├── tl_lang.h          (TL_LANG_IMPLEMENTATION)
  │     └── tensor_logic.h
  ├── truth_engine.h     (declarations only)
  └── sem_synonymy.h

truth_verify.c
  ├── truth_engine.h     (declarations only)
  │     └── tl_lang.h
  │           └── tensor_logic.h
  └── sem_synonymy.h

truth_engine.c           (compiled ONCE, linked into all three binaries)
  ├── truth_engine.h     (declarations only)
  │     └── tl_lang.h
  │           └── tensor_logic.h
  └── sem_synonymy.h     (optional, if E2 integration needed here)

sem_synonymy.c
  └── sem_synonymy.h     (C stdlib only — unchanged, fully independent)
```

**Benefit:** `truth_engine.h` no longer pulls in any implementation. Including it is cheap. All detector code lives in exactly one translation unit (`truth_engine.c`), compiled once and linked.

## After — Opaque Pattern (proposed)

| Struct | Before | After |
|--------|--------|-------|
| `SemSynonymy` | Opaque (forward-declared in `.h`, defined in `.c`) | **Unchanged** — already correct |
| `TruthFinding` | Fully exposed struct | Keep exposed (callers fill fields directly) — add accessor functions for read-only inspection |
| `TruthClaim` | Fully exposed struct | Keep exposed — same rationale |
| `TruthVerdictDerivation` | Fully exposed struct | Keep exposed — same rationale |
| `TlDB3` | Fully exposed in `tensor_logic.h` | **Leave as is** — Layer 1 is a self-contained single-header library by design; changing it breaks the Layer 1 contract |
| `TlKB`, `TlADVar`, `TlFact` | Fully exposed in `tl_lang.h` | **Leave as is** — Layer 1 contract |

---

## After — Const-Correctness (proposed gaps to fix)

1. In `truth_engine.c` (moved from header): audit every `char *` parameter that is only read — add `const char *`.
2. In `truth_verify.c`: `strdup()` call sites need NULL checks; `read_file()` returns `malloc`'d buffer with no caller-side NULL check on some paths.
3. `tl_kb_match` already takes `const TlKB *kb` — good. Verify all detector functions use `const TlKB *` (they do — already correct in the header declarations).

---

## After — Memory Management (proposed)

| Location | Before | After |
|----------|--------|-------|
| `truth_verify.c` `strdup()` calls | No NULL check | Add NULL check + graceful failure |
| `tl_lang.h` implementation `malloc` | No error handling on some paths | Add OOM checks where feasible |
| `truth_engine.c` `add_finding` | `snprintf` with `out` NULL-guarded | Already safe; keep |

---

## Wins from the Refactor

| Win | Before | After |
|-----|--------|-------|
| **Header coupling** | `truth_engine.h` = 3980 lines, includes all implementations | `truth_engine.h` ≈ 200 lines, declarations only |
| **Compile time** | Every detector change recompiles all 3 TUs | Detector changes recompile only `truth_engine.c` |
| **Binary size** | Each `.exe` has a private copy of every static detector | One shared copy, linked into all 3 `.exe`s |
| **Module independence** | `truth_bench.c`/`truth_engine_test.c`/`truth_verify.c` cannot compile standalone | All three compile standalone against `truth_engine.h` declarations |
| **Opaque pattern** | Layer 2 violates it (all structs exposed, impl in header) | `truth_engine.c` encapsulates implementation; header exposes only API surface |
| **Include depth** | 3 levels deep for every Layer 2 TU | Unchanged (3 levels), but the innermost layer no longer drags in implementation code |

---

## Recommended Next Steps (in order)

1. **Create `src/truth_engine.c`**: Move all code under `#ifdef TRUTH_ENGINE_IMPLEMENTATION` in `truth_engine.h` into this new file. Remove the `#ifdef TRUTH_ENGINE_IMPLEMENTATION` block from the header.
2. **Trim `truth_engine.h`**: Keep only struct definitions (`TruthFinding`, `TruthClaim`, `TruthVerdictDerivation`, `TruthDetector`, `TruthPluspointId`, `TruthScopeMark`, `TruthScopeLog`), function declarations, and macros (`TRUTH_PLUSPOINT_COUNT`, `TRUTH_SCOPE_MARKS_CAP`, `TRUTH_SCOPE_DATUM_CAP`).
3. **Update `build.bat`**: Add `src/truth_engine.c` to the compile lines for `truth_bench.exe`, `truth_engine_test.exe`, `truth_verify.exe`. Remove `TRUTH_ENGINE_IMPLEMENTATION` defines from those `.c` files.
4. **Fix const-correctness gaps**: Add `const` to read-only parameters in `truth_engine.c`.
5. **Fix memory-safety gaps**: Add NULL checks after `strdup()`/`malloc()` in `truth_verify.c`.
6. **Rebuild + rerun tests**: Verify `352/352` engine tests and `0` sem_synonymy failures still pass, with zero new warnings.

---

## Files NOT Recommended for Change

| File | Reason |
|------|--------|
| `include/tensor_logic.h` | Layer 1 single-header by design; changing it breaks the Layer 1 contract and every consumer |
| `include/tl_lang.h` | Same — Layer 1 contract |
| `include/sem_synonymy.h` / `src/sem_synonymy.c` | Already follow the opaque pattern perfectly; no changes needed |
| `tools/*.py` | Layer 3 — communicates via `.tl`/CSV/JSON only; out of scope for C architecture |
| `build.bat` | Needs updating to add `truth_engine.c` (see step 3 above) |


