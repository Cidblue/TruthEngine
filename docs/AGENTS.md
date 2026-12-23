# docs/ — Design Documentation

**Date:** 2026-12-05  
**Created:** 2026-12-05  
**Revised:** 2026-12-05  

## Purpose

Contains the design documentation, pipeline documentation, manifest, and operational reference for the TruthEngine project. These are durable design docs that define the architecture, conventions, and operating procedures.

## Ownership

- `TruthEngine_Design.md` — Canonical design doc (architecture, outpoint/pluspoint specs, ingestion workflows)
- `TruthEngine_Manifest.md` — Portability manifest: exact minimal file set, build recipe, dependency contract, data artifacts
- `TruthEngine_Pipelines.md` — Six pipelines: Synthetic Benchmark, Direct Ingestion, Template-Based Ingestion, FEVER, HalluMix, Cross-Document Claims
- `TruthEngine_Outpoint_Pluspoint_Nuance.md` — Outpoint/pluspoint reference + detection nuance
- `Truth_Algorithm_Feasibility.md` — Feasibility & market research (context)
- `Architecture_Report.md` — Architecture report
- `Harness-Loop-Graph.md` — Harnesses, loops, graphs, directory layout, receipts (project operational structure)
- `OPERATIONS.md` — Single operator map: all harnesses, loops, graphs, pipelines
- `tl_lang_api.md` — TL language API documentation

## Local Contracts

- Design docs define the stable contracts that code must follow
- When code and docs conflict, the DOX closeout process must resolve which is authoritative
- The Layer 1/2/3 dependency rule (design doc §2) is enforced by review and must not be violated

## Work Guidance

- Before changing any design doc, check if it affects code contracts in `include/` or `src/`
- After changing a design doc, update affected child AGENTS.md files and the root Child DOX Index if needed
- The manifest (`TruthEngine_Manifest.md`) is the source of truth for what files belong in the project

## Verification

- `build.bat` must still produce all four binaries after doc changes that reference code behavior
- Design doc references to file paths must exist on disk (verified via `dir`)

## Child DOX Index

| Child AGENTS.md | Scope | Owns |
|-----------------|-------|------|
| `docs/memory/AGENTS.md` | Project memory manager | CURRENT_STATUS.md, Ideal_Scene.md, outpoint_exemplars.md, TruthEngine_Meta_Evaluation.md |
| `docs/agents/data-series-evaluator-agent/AGENTS.md` | Data Series Evaluator Agent operational home | agent.md, trigger.md, connections.md, instructions/, memory/, output/, skills/ |
| `docs/SampleInputs/` | Source input files | Time_article_text.txt, US_Constitution_text.txt (no AGENTS.md needed — data directory) |
