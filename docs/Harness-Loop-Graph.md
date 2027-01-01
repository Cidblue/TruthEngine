# Harness-Loop-Graph.md

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2027-01-01 (engine test count 372)


**Project:** TruthEngine — standalone structural truth auditor
**Purpose:** Document the harnesses, loops, and graphs that constitute the project's operational structure.
**Layer rule:** Nothing in this document may violate the Layer 1/2/3 dependency rule (design doc §2).

---

## 1. Harnesses

A harness is an executable entry point that drives a specific mode of the TruthEngine.

| Harness | Binary | Purpose | Build |
|---------|--------|---------|-------|
| Build harness | `build.bat` | Compiles all four standalone binaries from source | `build.bat` |
| Bench harness | `bin_truth_bench.exe` | Synthetic outpoint-injection benchmark; injects outpoints into clean corpus and measures detection rate | `gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_bench.exe src/truth_bench.c -lm` |
| Engine test harness | `bin_truth_engine_test.exe` | Per-outpoint unit tests; acceptance gate for the truth engine | `gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_engine_test.exe src/truth_engine_test.c src/sem_synonymy.c -lm` |
| Verify harness | `bin_truth_verify.exe` | Claim verification runner (Target D); 3-way verdict (SUPPORTS/REFUTES/UNKNOWN) with E2 semantic fallback | `gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src/truth_verify.c src/sem_synonymy.c -lm` |
| SemSynonymy test harness | `bin_sem_synonymy_test.exe` | Standalone tests for the semantic-synonymy service | `gcc -O2 -Wall -Wextra -Iinclude -o bin_sem_synonymy_test.exe src/sem_synonymy_test.c src/sem_synonymy.c -lm` |
| Ingest harness | `tools/truth_ingest.py` | CSV/JSON → .tl conversion with declaration and ordering flags | `python tools/truth_ingest.py <input.csv> <output.tl>` |
| Extract-validate harness | `tools/truth_extract_validate.py` | Filled template → validated .tl with declaration + ordering resolvers | `python tools/truth_extract_validate.py <template.txt> <output.tl>` |
| FEVER harness | `tools/truth_fever.py` | FEVER JSONL → .tl with E3 contradiction mining + ProvTime mining | `python tools/truth_fever.py ...` |
| HalluMix harness | `tools/truth_hallumix.py` | HalluMix parquet → .tl with document chunk fetching | `python tools/truth_hallumix.py ...` |
| Grade check harness | `tools/truth_grade_check.py` | Per-claim grading-export validator (schema `truth-grades/1`) | `python tools/truth_grade_check.py ...` |

---

## 2. Loops

A loop is a repeating operational cycle with defined entry/exit conditions.

### Loop A: Session Start Cycle (per AGENTS.md §Session Start Requirements)

**Entry:** New chat session begins.

1. Activate Skill 9 — Read `skills/09_self_audit_and_known_unknowns.md` as continuous background process.
2. Activate Skill 14 — Read `skills/14_token-saver-SKILL.md` as continuous background process.
3. Activate Skill 19 — Re-derive the 1-2 most load-bearing claims from their artifacts in fresh context.
4. Activate Skill 20 — Sweep session work for uncaptured outpoints; append to `docs/memory/outpoint_exemplars.md`.
5. Verify build: `build.bat` produces all four binaries without errors.
6. Verify engine tests: `bin_truth_engine_test.exe` passes (target: 372/372; current run 2027-01-01; authoritative stats in `evals/current/TruthEngine_Program.md`).

**Exit:** Session context is established; work can proceed.


### Loop B: Build-Test-Verify Loop

**Entry:** Code change to Layer 1 or Layer 2.

1. Build: `build.bat` → all four binaries.
2. Test engine: `bin_truth_engine_test.exe` → all PASS.
3. Run bench: `bin_truth_bench.exe` → clean corpus 0 findings; injection corpora detect injected outpoints.
4. Verify: `bin_truth_verify.exe` on FEVER/HalluMix → target accuracy maintained.
5. Check receipts: results CSV + summary byte-identical vs prior run (unless intentional change).

**Exit:** Change is verified; no regressions.

### Loop C: Data Series Self-Evaluation Loop (Skill 4–8 cycle)

**Entry:** Subject/area selected for self-evaluation.

1. **Observe & Ideal Scene (Skills 2→3):** Define what should be there; assign a stat.
2. **Outpoint/Pluspoint Analysis (Skills 1→2):** Grade all data; name each outpoint precisely.
3. **Situation Analysis (Skill 4):** Area with most outpoints = Situation (major departure from Ideal Scene).
4. **Investigation (Skill 5):** Narrow by discarding areas without outpoints; use Who-Where via outpoint counts.
5. **Find the Why (Skill 6):** Test "does this open the door to handling?" and "when corrected, do stats recover?"
6. **Program Handling (Skill 7):** Write handling with terminable targets + Four Final Targets.
7. **Review & Correction (Skill 8):** Apply Six Duties of Evaluation Reviewer; check against DS 33 criteria.

**Exit:** Evaluation report written to `docs/memory/` or `docs/agents/data-series-evaluator-agent/output/`.

---

#### Cadence — When to Start a Self-Evaluation

**Base cadence:** Every 2 weeks — start a new self-evaluation if none of the blocking rules below apply.

**Blocking rules:**

1. **In progress:** An evaluation is already underway (started, not yet exited) — do NOT start a new one. Wait for the in-progress evaluation to complete.
2. **Just completed:** An evaluation exited within the last 3 days — do NOT start a new one. Wait until at least 3 days after the last completion.
3. **Count from completion:** Last evaluation completed on date D — next earliest start = D + 14 days (2 weeks), subject to the 3-day minimum gap above.

**How to check cadence at session start:**

1. Look at `docs/memory/` for the most recent evaluation report (filename pattern `eval_[subject]_[YYYYMMDD].md` or `draft_[subject]_[YYYYMMDD].md`).
2. If a `draft_*` file exists for the same subject without a matching `eval_*` file, an evaluation is in progress — do not start another.
3. If the most recent `eval_*` file is dated within the last 3 days, do not start a new one.
4. Otherwise, if 14 days have passed since the last completion, a new evaluation is due.

**Notes:**

- Some evaluations span multiple sessions. The "in progress" check prevents duplicate concurrent evaluations on the same subject.
- The 3-day minimum gap prevents starting a new evaluation immediately after finishing one (e.g., same day or next day).
- The 2-week cadence is a starting point; it can be relaxed to monthly/quarterly once the project stabilizes near the Ideal Scene (outpoint case count per session trends to 0).


### Loop D: Outpoint Case Capture Loop (Skill 20)

**Entry:** Outpoint discovered in project's own work.

1. Document the outpoint with: specific quoted claim, specific evidence of absence/wrongness, specific correction path.
2. Assign OC-ME-XXXX identifier.
3. Append to `docs/memory/outpoint_exemplars.md` (append-only; sufficiency bar = re-derivable wrongness).
4. Verify: case is re-derivable from the cited artifacts.

**Exit:** Case captured; future detectors can train on it.


---

## 3. Graphs

A graph is a structured representation of relationships among project artifacts.

### Graph 1: Knowledge Graph (KB)

**Nodes:** Entities (E00–En, T00–Tnn, S1–Sn), relations (ParentAt, KnowsAt, LikesAt, …), provenance records (Prov*).

**Edges:** ProvRel, ProvArg1, ProvArg2, ProvTime, ProvNeg, Before, BeforeC, EntityClass, SchemaArg1, SlotClass, SourceRank, RelReq, Target, ExpectedWindow, SameAs, Importance, MentionText, DocText.

**Governance:** Layer 2 C code (`truth_engine.h`, `truth_verify.c`) reads this graph; Layer 3 Python tools emit `.tl` files that constitute it. No Python bindings or FFI — communication only via `.tl`/CSV/JSON.

### Graph 2: Dependency Graph

```
Layer 3 (Python tools)
  │ communicates via .tl/CSV/JSON only
  ▼
Layer 2 (Truth Engine: truth_engine.h, truth_*.c, sem_synonymy.h/c)
  │ includes ONLY tl_lang.h, tensor_logic.h, C stdlib
  ▼
Layer 1 (TL Framework: tl_lang.h → tensor_logic.h)
  │ includes nothing from Layers 2–3
```

**Rule:** Any violation fails review. This is what makes the move to a minimized standalone folder mechanical.

### Graph 3: Timeline Graph

**Nodes:** Time entities T00..Tnn.

**Edges:** `Before(Ta, Tb)` — transitively closed total order.

**Source:** Generated from the timeline; provenance-level times ride ProvTime only (design doc §4.1).

### Graph 4: Outpoint → Finding Graph

**Nodes:** Outpoint types (DS #1–#14), findings (per-datum granularity keyed by prov id).

**Edges:** Implication rules (Datalog), e.g. `Outpoint(p, OmittedData) <- Outpoint(p, DroppedTime).`

**Governance:** Detector asserts direct findings as KB facts; forward chainer derives implied outpoints. Confidence stays in the C report layer.


---

## 4. Operational Directory Layout

```
include/     Layer 1 + Layer 2 headers (tensor_logic.h, tl_lang.h, truth_engine.h, sem_synonymy.h)
src/         Layer 2 C sources (truth_*.c)
tools/       Layer 3 Python tooling (truth_*.py)
docs/        Design docs + Harness-Loop-Graph.md + this document
evals/       Benchmark corpora, ground-truth labels, result CSVs
skills/      Data Series evaluation skills (01–21) + ai_hero_skills (21)
archive/     Receipt storage (referenced throughout design doc and program record)
docs/memory/ Outpoint case corpus (outpoint_exemplars.md, append-only per Skill 20)
docs/agents/ Data Series Evaluator Agent operational home
build.bat    Direct gcc build script (no premake needed)
```

---

## 5. Receipts

Receipts are stored in `archive/` (referenced throughout design doc §4, §13, and program record). Each receipt set includes: results CSV, summary TXT, grades JSONL, manifest TSV. Receipts are byte-identity verified against prior snapshots; any drift is investigated before acceptance.

---

**End of Harness-Loop-Graph.md**