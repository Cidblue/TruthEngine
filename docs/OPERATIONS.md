# TruthEngine Operations Manual — Single Operator Map

**Date:** 2026-12-03
**Purpose:** Consolidated reference for all project harnesses, loops, graphs, and pipelines. One page the operator can read to understand how to run the TruthEngine project.
---Harnesses (entry points)---

| Harness | Binary / Tool | Purpose | Loop | Graph(s) |
|---------|---------------|---------|------|----------|
| Build harness | `build.bat` | Compiles all four standalone binaries from source | Loop B step 1 | Dependency graph |
| Bench harness | `bin_truth_bench.exe` | Synthetic outpoint-injection benchmark; injects outpoints into clean corpus and measures detection rate | Loop B step 3 | KB graph (synthetic) |
| Engine test harness | `bin_truth_engine_test.exe` | Per-outpoint unit tests; acceptance gate for the truth engine | Loop B step 2 | KB graph (unit) |
| Verify harness | `bin_truth_verify.exe` | Claim verification runner (Target D); 3-way verdict (SUPPORTS/REFUTES/UNKNOWN) with E2 semantic fallback | Loop B step 4 | KB graph (real corpora) |
| SemSynonymy test harness | `bin_sem_synonymy_test.exe` | Standalone tests for the semantic-synonymy service | — | — |
| Ingest harness | `tools/truth_ingest.py` | CSV/JSON → .tl conversion with declaration and ordering flags | Pipeline 2 | KB graph (conventions) |
| Extract-validate harness | `tools/truth_extract_validate.py` | Filled template → validated .tl with declaration + ordering resolvers | Pipeline 3 | KB graph (template) |
| FEVER harness | `tools/truth_fever.py` | FEVER JSONL → .tl with E3 contradiction mining + ProvTime mining | Pipeline 4 | KB graph (FEVER) |
| HalluMix harness | `tools/truth_hallumix.py` | HalluMix parquet → .tl with document chunk fetching | Pipeline 5 | KB graph (HalluMix) |
| Grade check harness | `tools/truth_grade_check.py` | Per-claim grading-export validator (schema truth-grades/1) | Loop B step 5 (receipts) | — |
| Cross-Doc harness | `tools/truth_crossdoc.py` → `bin_truth_verify.exe` | Verifies claims whose evidence is spread across two or more .tl KBs merged into one evidence pool | Pipeline 6 | KB graph (cross-doc) |
| Chat-survey harness | `tools/chat_survey.py` | Mine saved Cline/Claude-Dev chat stores for model attribution, session continuity, and outpoint/pluspoint candidates | Loop D step (Skill 21) | — |

---Loops (operational cycles)---

| Loop | Entry | Exit | Owning Skill | Cadence |
|------|-------|------|------------|-------|
| Loop A: Session Start | New chat session begins | Context established; ready to work | Skills 9, 14, 19, 20 | Every session start (per Harness-Loop-Graph.md §2) |
| Loop B: Build-Test-Verify | Code change to Layer 1 or Layer 2 | No regressions; all tests pass | Skill 12, Skill 18 | After any code change; run `build.bat` + engine tests |
| Loop C: Self-Evaluation | Subject/area selected for self-evaluation | Evaluation report written to `docs/memory/` or `docs/agents/data-series-evaluator-agent/output/` | Skills 1–8 (full eval cycle) | Every 2 weeks per cadence rules (blocking: in-progress, 3-day minimum gap after completion) |
| Loop D: Outpoint Case Capture | Outpoint discovered in project's own work | Case captured as OC-ME-XXXX in `docs/memory/outpoint_exemplars.md` | Skill 20 | Triggered by finding; append to outpoint_exemplars.md; verify re-derivable wrongness |


---Graphs (structured representations)---

| Graph | Nodes | Edges | Governance |
|-------|-------|-------|------------|
| KB graph | Entities (E00–En, T00–Tnn, S1–Sn), relations (ParentAt, KnowsAt, LikesAt, …), provenance records (Prov*) | ProvRel, ProvArg1, ProvArg2, ProvTime, ProvNeg, Before, BeforeC, EntityClass, SchemaArg1, SlotClass, SourceRank, RelReq, Target, ExpectedWindow, SameAs, Importance, MentionText, DocText | Layer 2 C code (`truth_engine.h`, `truth_*.c`) reads this graph; Layer 3 Python tools emit `.tl` files that constitute it. No Python bindings or FFI — communication only via `.tl`/CSV/JSON. |
| Dependency graph | Layer 3 (Python tools) — communicates via .tl/CSV/JSON only ▼ | Layer 2 (Truth Engine: truth_engine.h, truth_*.c, sem_synonymy.h/c) — includes ONLY tl_lang.h, tensor_logic.h, C stdlib ▼ | Layer 1 (TL Framework: tl_lang.h → tensor_logic.h) — includes nothing from Layers 2–3. Rule: any violation fails review. This is what makes the move to a minimized standalone folder mechanical. |
| Timeline graph | Nodes: Time entities T00..Tnn. Edges: `Before(Ta, Tb)` — transitively closed total order. | Generated from the timeline; provenance-level times ride ProvTime only (design doc §4.1). |
| Outpoint→Finding graph | Nodes: Outpoint types (DS #1–#14), findings (per-datum granularity keyed by prov id). Edges: Implication rules (Datalog), e.g. `Outpoint(p, OmittedData) <- Outpoint(p, DroppedTime).` | Detector asserts its direct, high-precision findings as KB facts; forward chainer derives implied outpoints. Confidence stays in the C report layer. |

---Pipelines (6 entry points, common backend)---

| Pipeline | Entry point | Input | Gold labels | Verdict mode |
|----------|-------------|-------|-------------|--------------|
| Synthetic Benchmark | `src/truth_bench.c` | seeded generator | injected outpoints (CSV) | type-matched detection rate (Phase E1) |
| Direct Ingestion | `tools/truth_ingest.py` | CSV / JSON | user-supplied | audit findings |
| Template-Based Ingestion | `tools/truth_extract_template.py` → `tools/truth_extract_validate.py` | free text | user-supplied | audit findings |
| FEVER | `tools/truth_fever.py` | FEVER JSONL + Wikipedia dump | SUPPORTS / REFUTES / NOT ENOUGH INFO | 3-way (`truth_verify.c`) |
| HalluMix | `tools/truth_hallumix.py` | HalluMix parquet | faithful / hallucinated | binary (`truth_verify.c --binary`) |
| Cross-Document Claims | `tools/truth_crossdoc.py` → `bin_truth_verify.exe` | 2+ namespaced `.tl` KBs + bridge rules + manifest (`;`-list `kb_path`) | user-supplied | 3-way (`truth_verify.c`) |



---Quick Reference: Which Pipeline When---

| You have… | Use pipeline | Command |
|-----------|-------------|---------|
| Structured records (CSV/JSON) to audit | Direct Ingestion | `python tools/truth_ingest.py input.csv output.tl` |
| Free text to audit | Template Ingestion | `python tools/truth_extract_template.py text.txt template.txt` → fill → `python tools/truth_extract_validate.py template_filled.txt output.tl` |
| Want to test engine detection rates | Synthetic Benchmark | `bin_truth_bench.exe` |
| FEVER claims to verify | FEVER | `python tools/truth_fever.py download && ... && bin_truth_verify.exe manifest.tsv ...` |
| HalluMix claims to verify | HalluMix | `python tools/truth_hallumix.py download && ... && bin_truth_verify.exe --binary manifest.tsv ...` |
| Claims across 2+ documents | Cross-Document | `python tools/truth_crossdoc.py manifest --kbs A.tl B.tl --namespaces nsA nsB --bridge bridge.tl --claims claims.tsv --out manifest.tsv` → `python tools/truth_crossdoc.py verify --manifest manifest.tsv --results results.csv --summary summary.txt --grades grades.jsonl` |
| A new text corpus to verify | Template → FEVER-style | Extract → `truth_fever.py emit` or `truth_hallumix.py emit` → `truth_verify.c` |

---How to Use This Document---

1. **Start a session**: Run Loop A — activate Skills 9, 14, 19, 20 per Harness-Loop-Graph.md
2. **Make code changes**: Run Loop B — build + test + verify per the checklist above. **Never run `build.bat` while any `bin_*.exe` is running** — Windows file locking will cause `ld.exe: Permission denied` (OC-ORG-12). Sequence: build → verify → test. The engine test (`bin_truth_engine_test.exe`) takes longer than 30s due to in-process sem_synonymy training on 202 terms; it cannot be verified in a single bounded command. Use background execution + polling, or accept that verification exceeds the tool timeout (OC-ORG-13).
3. **Do evaluation work**: Use the pipeline that matches your data type (Quick Reference table)
4. **Capture outpoints**: When you find an outpoint in the project's own work, run Loop D — append to `docs/memory/outpoint_exemplars.md` per Skill 20
5. **Close out**: Session closeout (Skill 15) archives superseded generated files into `archive/` subfolders. Build logs, test outputs, debug scripts, and one-off verification scripts live in `archive/build-artifacts/` or are deleted — never left at project root (OC-ORG-11).


---Key Dependencies---

- Layer 1/2/3 dependency rule: Layer 2 includes ONLY `tl_lang.h`, `tensor_logic.h`, C stdlib. Layer 3 communicates with Layer 2 ONLY via `.tl`/CSV/JSON files.

---Revision History---

| Date | Change |
|------|--------|
| 2026-12-03 | Created as part of TruthEngine reorganization; consolidates Harness-Loop-Graph.md §1–3, Pipelines.md §Overview, and Manifest §Tooling into a single operator map. |
| 2026-12-04 | Added session verification notes: concurrency rule (never build while bin_*.exe running; OC-ORG-12), engine test runtime >30s requiring background+polling (OC-ORG-13), archive/build-artifacts/ as home for stray artifacts (OC-ORG-11). |
| 2027-01-01 | Corrected sem_synonymy term count in engine-test runtime note (202 terms, Target 9 docs reconciliation). |

- `resources/data/DataSeries(mostly cleaned).txt` is never altered.
- Outpoints/pluspoints #1–#14 are never merged — each pair is its own scale.
- Detectors are never tuned to benchmark labels; labels are evaluation data only.
- Nothing is "structurally impossible" — say "not yet producible" and identify the path.



