# TruthEngine Pipelines — Complete Reference

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2027-01-01 (atom evidence conversion for all 60 FEVER claims; HalluMix atom corpus; blockers OC-ORG-57/58/59)


_Aug 31, 2026; Pipeline 1 refreshed Sep 19, 2026 (P5 pluspoint layer + B1–B5
emitter conventions); Pipeline 6 (cross-document claims) added Oct 19, 2026
and the overview corrected to six pipelines Oct 20, 2026. Documents every data
pipeline in the TruthEngine system: what each
stage does, why it exists, what it consumes/produces, and where the known
boundaries are. For the architectural rationale (layer rules, KB conventions,
negation semantics) see the canonical design doc
[TruthEngine_Design.md](TruthEngine_Design.md). For the program record (targets,
status) see [../evals/current/TruthEngine_Program.md](../evals/current/TruthEngine_Program.md)._

---

## Overview: The Six Pipelines

The TruthEngine has **six distinct pipelines** that share a common backend
(the TL fact KB + forward chainer + outpoint audit in `include/tl_lang.h` /
`include/truth_engine.h`) but differ in how they acquire claims and evidence:

| Pipeline | Entry point | Input | Gold labels | Verdict mode |
|----------|-------------|-------|-------------|--------------|
| **Synthetic Benchmark** | `src/truth_bench.c` | seeded generator | injected outpoints (CSV) | type-matched detection rate (Phase E1) |
| **Ingestion (direct)** | `tools/truth_ingest.py` | CSV / JSON | user-supplied | audit findings |
| **Ingestion (template)** | `tools/truth_extract_template.py` → `tools/truth_extract_validate.py` | free text | user-supplied | audit findings |
| **FEVER** | `tools/truth_fever.py` | FEVER JSONL + Wikipedia dump | SUPPORTS / REFUTES / NEI | 3-way (`truth_verify.c`) |
| **HalluMix** | `tools/truth_hallumix.py` | HalluMix parquet | faithful / hallucinated | binary (`truth_verify.c --binary`) |
| **Cross-Document Claims** | `tools/truth_crossdoc.py` → `bin_truth_verify.exe` | 2+ namespaced `.tl` KBs + bridge rules + manifest (`;`-list `kb_path`) | user-supplied | 3-way (`truth_verify.c`) |

All pipelines converge on the same **corpus format** (`.tl` files following the
KB conventions in design doc §4) and the same **verification backend**
(`src/truth_verify.c` or the audit functions in `truth_engine.h`).

### The Shared Backend (common to all pipelines)

Every pipeline produces one or more `.tl` knowledge bases that feed into:

1. **`tl_kb_forward(kb)`** (`include/tl_lang.h`) — runs Datalog rules to
   fixpoint, deriving all implied facts. This is where domain rules (e.g.,
   `StudiedAtSchool(x) <- StudiedAt(x, y), IsSchool(y).`) fire.
2. **`tl_kb_match_neg`** — queries the KB for positive/negated facts matching
   a pattern. This is how the verifier checks whether the claim fact is
   present (SUPPORTS), its negation is present (REFUTES), or neither (UNKNOWN).
3. **`truth_engine_audit(kb, ...)`** (`include/truth_engine.h`) — runs all 14
   outpoint checks (Phase A's 7 + #5 Altered Importance, #6/#7/#8/#9 similarity
   family, #12 Added Time, #13 Added Inapplicable Data) over the provenance
   table; **5 of 14 fire on real data** (#1, #4, #8, #11, #13; #12 fires 3/3 on
   its own bench scene) — the rest decline honestly where the corpus lacks the
   detector's prerequisite structure (design doc §4.4/§4.15).
4. **Delivery formats (Phase 3, Sep 23, 2026)** — every verification run emits
   three artifacts: the **results CSV** (one row per claim: verdict, correct,
   `n_findings`, the findings NAMES, fallback sim/tlq/matched_rel, `demoted`,
   confidence tier, `basis`), the **summary text** (human report: per-gold
   confusion, per-outpoint findings/claims-with, the findings-first derivation
   split + basis distribution, E2 flips, E5 source track records, Skill-12
   tiers, the pluspoint pass), and — with `--grades <out.jsonl>` — the
   **per-claim grading export** (schema `truth-grades/1`, design doc §4.16):
   JSONL header + one `claim` record per manifest line + `summary` trailer,
   carrying the query, the structural `proposal`, the derived verdict + `basis`
   + derivation detail, the findings array (outpoint / confidence / args /
   time / source / location), the fallback block and the claim's pluspoint
   coverage incl. `not_judged` / `violated_names` (declines as data). The CSV +
   summary are byte-identical with or without the flag; the format's gate is
   `tools/truth_grade_check.py`, which recomputes the trailer from the claim
   records and cross-checks every claim against the CSV.



---

## Pipeline 1: Synthetic Benchmark (`src/truth_bench.c`)

**Purpose:** Generate a known-good corpus, inject specific outpoints, and
measure detection rate. This is the **primary eval** — it has ground truth
because the injector records exactly what it corrupted. Use this to validate
that the engine detects each outpoint type and produces zero false positives
on clean data.

**When to use:** During engine development (after any change to `tl_lang.h` or
`truth_engine.h`), to verify detection rates and false-positive rates. Not for
production claim verification.

### Stages

| # | Stage | Tool | Input | Output | Why |
|---|-------|------|-------|--------|-----|
| 1 | Generate clean corpus | `truth_bench.c` (generator) | seed | `corpus.tl` + `labels.csv` (clean) | Reproducible baseline with known structure (32 entities, T00-T31, S1-S5, ParentAt/KnowsAt/LikesAt + Prov table + Before facts) |
| 2 | Inject outpoints | `truth_bench.c` (injector) | `corpus.tl` + seed | `corpus_injected.tl` + `labels.csv` (with injected locations) | Creates ground truth: each injection recorded with type + location |
| 3 | Detect | `truth_engine_audit` | `corpus_injected.tl` | findings per outpoint type | Measures detection against ground truth |
| 4 | Score | `truth_bench.c` | findings + labels | per-type TP/FP/recall/precision + cross-type attribution log | The scorecard — **type-matched since Phase E1**: a detection counts only if the finding's outpoint type matches the injected type (`detected` = raw total, `matched` = type-matched in the results CSV); cross-type findings are attributed to their own type, never conflated into the injected type's rate |

**Key design choice:** The detector is a pluggable `TruthDetector` struct
(function pointer). Phase A shipped a stub (0% baseline); Phase B plugged in
the real `truth_engine_audit`. The benchmark harness is stable; only the
detector implementation changes.

**Pluspoint layer (P5, Sep 17, 2026) + emitter conventions (B1–B5, Sep 18–19,
2026):** Stage 4's scorecard also reports the pluspoint pass (dual-of-decline):
each of the 14 detectors emits **scope marks** at its own decision points via
`truth_engine_set_scope_mark`, so the clean corpus reports
judged/satisfied/violated per pluspoint, `n/14 present` (present = judged ≥ 1
AND violated == 0), density, and a by-name not-judged list. The clean corpus
now declares the conventions that make pluspoints judgeable: `EntityClass`/
`SchemaArg1` (B1 — Similarities Are Similar 79/79/0), `MentionText(e, surface)`
per entity (B2 — Differences Are Different 496/496/0 pairwise; the pairwise
cover is why `TRUTH_SCOPE_MARKS_CAP` went 512 → 2048), one `DocText` atom
per assertion (B3 — Data Proven Factual + Applicable Data 118/118/0),
`Target` rows (B4 — Correct Target 79/79/0), and `ExpectedWindow` + a
dynamic 1-step `ProvEnd` (B5 — Expected Time Period 31/31/0). Clean corpus
state: **1306 marks / 0 violated / dropped 0 / 11 of 14 present**; the label
CSV stays byte-identical across these emitter changes (regenerate, never
edit). The synthetic-corpus emission backlog is COMPLETE: the remaining 3
not-judged pluspoints are claim-side (OC-033) or need a corpus-model
change (`SameAs` — OC-034).

**Known limitations / future work:**
- All 14 outpoints are implemented (since P3, Sep 15, 2026), but only 5 of 14
  fire on real corpora (#1, #4, #8, #11, #13; #12 fires 3/3 on its own bench
  scene) — the rest decline honestly where the corpus lacks the detector's
  prerequisite structure; the path is extraction emitting those conventions
  (design doc §4.15).
- The clean corpus is small (N=32); scaling tests needed for the 185k-claim
  FEVER regime.
- No cross-document or multi-hop evidence (each claim's evidence is a single
  corpus).

---

## Pipeline 2: Direct Ingestion (`tools/truth_ingest.py`)

**Purpose:** Convert structured claim data (CSV or JSON) into a `.tl` corpus
following the TruthEngine KB conventions. Use this when you already have
structured records — relation names, arguments, timestamps, sources — and want
to load them into the engine for auditing.

**When to use:** Ingesting database exports, hand-curated claim sets, or any
data that's already in (relation, args, time, source) form. This is the
**simplest pipeline** — no LLM, no extraction, just structure → `.tl`.

### Stages

| # | Stage | Tool | Input | Output | Why |
|---|-------|------|-------|--------|-----|
| 1 | Load records | `truth_ingest.py` | `input.csv` or `input.json` | normalized record list | Parses and normalizes (relation names → uppercase-first identifiers, validates arity ≤ 2) |
| 2 | Mint IDs | `truth_ingest.py` (`mint_ids`) | records | records with `arg_ids` (E00, E01…), `time_id` (T00…), `src_id` (S1…) | Raw names become engine-safe constant IDs; entities minted in first-appearance order, times chronologically when ISO-parseable, sources in appearance order |
| 3 | Emit `.tl` | `truth_ingest.py` (`emit_tl`) | minted records | `.tl` corpus | Each assertion emitted twice: natural fact + Prov/ProvSrc/ProvRel/ProvArg1/ProvArg2/ProvTime/ProvNeg provenance rows. Timeline → Before chain + BeforeC closure rules when timed assertions exist |
| 4 | (optional) Entity map | `truth_ingest.py` (`--entities`) | records | `entity_map.csv` | Audit trail: raw name → minted ID mapping |

**CSV format:** `relation,arg1,arg2,time,source,neg` (header required; arg2/time/
source/neg optional, empty = absent).

**JSON format:** `[{"relation": "...", "args": [...], "time": "...", "source": "...", "neg": false}, ...]`

**Atom record form (2027-01-01):** a CSV row or JSON object may carry the
claim-atom fields instead of a legacy relation: `pred` (one word), `arity`,
`slots` (`label=value;...`), `time`, optional `mods` and `sense` (optional
`source`, `neg`, `time_prov_only`). One shared mapper
(`truth_ingest.map_atom_record`) maps every atom record from direct CSV/JSON,
template `ATOMS`, FEVER evidence, and HalluMix evidence to the same emitter
shape: relation key `Pred__slot` (first non-core slot label), args in lexicon
frame order, time `MentionText(T-id, token)` for date/month matching, and a
named rejection `atom evidence arity > 2 not yet producible` for more than two
non-time slot values. Frame slot labels are checked against the lexicon frame,
including order. A record mixing atom fields with legacy `relation`/`arg1` is
rejected. On a record that already has legacy fields, evidence atoms sit in a
nested `"atom": {...}` block so the legacy record `time` is not overwritten.

**Phase 2 — declared conventions (Sep 21, 2026).** The intake also carries the
DECLARATIONS the detectors check against. Every declaration is emitted with NO
Prov row (conventions are ours, evidence is the data's), and an absent
declaration makes its detector decline honestly rather than fire:

| Input | Shape | Emits |
|-------|-------|-------|
| record column `end` (with `time`) | the event window's close | `ProvEnd(P, T..)`; the span is measured in Before-chain steps against a declared `ExpectedWindow` (#12) |
| record column `time_prov_only` | dates the RECORD, not the relation's arguments | time rides the Prov table only, so 2-arg claims keep matching the natural fact |
| `--declarations <csv\|json>` | `relation,arg1,arg2,arg3` | `SourceRank(src, Ln)`, `RelReq(rel, Ln)`, `Importance(rel, Ln)`, `Target(rel, entity)`, `SchemaArg1(rel, Class)` (alias for `SlotClass(rel, Arg1, Class)`), `SlotClass(rel, slot, Class)` (design §4.18 — slot ∈ {Arg1, Arg2, Time}; Arg1 is #7's domain, Arg2/Time are #14's), `ExpectedWindow(rel, Wmin, Wmax)`, `SameAs(e1, e2)`, `TierAbove(a, b)` (§4.17 named-tier order), `SourceTime(src, time)` (§4.1a chain floor, Oct 6 2026) |
| `--classes <csv>` | `name,class` | `EntityClass(id, Class)` for the named entities (default `entity`) — the membership `SchemaArg1` constraints are checked against (#7) |
| `--doc-texts <txt>` | one document chunk per line | `DocText(D<i>, ...)` — the corpus's own text, so grounding (#13) is judgeable |
| `--ordering <txt\|csv\|json>` | `.txt`: `BEFORE \| arg1 \| arg2` (the template's own shape); `.csv`: `before,after`; `.json`: `{"before", "after"}` objects | `Before(e1, e2)` entity-pair sequencing rules (no Prov rows) — the ingestion side of the Altered Sequence check (#3), resolved through the SAME `resolve_ordering` the template path uses (C3) |

Validation is strict and refuses to invent: levels must be `L1..L5` tokens and
windows `W<n>` tokens (bare numerals are a parse error in this dialect —
OC-025); reversed windows, self-identities, non-identifier class names and
`end` without `time` are rejected, and nothing is written on any error. A
lowercase class name is case-normalized (`person` → `Person`), never mangled —
mangling would declare a standard no other row matches and turn a typo into a
spurious class-mismatch finding. Negative-path receipt:
`archive/scratch_20260920/_neg_cases_receipt.txt` (8 rejections + the
normalization control, 9/9).

**C3 — ordering rules (Sep 28, 2026).** `--ordering` carries the source's own
sequencing claims (`BEFORE | arg1 | arg2`: every dated record mentioning arg1
precedes every dated record mentioning arg2 — the Altered Sequence check's
ingested side). Both names must be entities that appear in at least one claim —
a rule about an entity the extract never mentions is REJECTED, never minted
(the check could never run); raw names and minted E-ids resolve through the
SAME `resolve_ordering` the template path uses, so both intakes accept and
reject identically. A self-rule is rejected, an exact duplicate row is
collapsed with a warning, and rules supplied with no timed records at all warn
that the check will decline. Negative-path receipt:
`archive/scratch_20260923/_c3_neg_cases_receipt.txt` (16/16, both intakes).

**Receipt (Sep 21, 2026):** the demo corpus `evals/truth/demo/conventions_demo.*`
(records + declarations + classes + doc texts + claim manifest) ingests through
this path and audits with **12 of 14 pluspoints JUDGED** (vs 6 judged on FEVER
and 5 judged on HalluMix — 3 and 1 respectively *present*, the rest judged and
violated by the corpora's own honest defects) and five convention-dependent
outpoint types firing on honest data
defects — Added Time, Wrong Source, Wrong Target, Assumed Identities Not
Identical, Assumed Similarities Not Similar — with the claim's verdict
SUPPORTS on basis `attested_support`
(`conventions_demo_summary.txt` / `conventions_demo_results.csv`).

**Known limitations / future work:**
- Max 2 args per relation (arg1 + arg2); temporal arg maps to ProvTime, not
  ProvArg3. Higher-arity relations need a schema extension.
- No free-text extraction — the input must already be structured. For prose,
  use Pipeline 3.
- No claim/evidence separation — everything in the input is asserted as
  evidence. The claim-as-query pattern (Pipelines 4-5) is not supported here.
- Ordering rules are entity-pair only (C3): a rule ranges over one entity's
  dated records vs another's. Occurrence-level ordering
  (`Before(record, record)`) is not yet producible — the detector compares
  per-entity record SETS; the path is a detector pass comparing two records'
  ProvTime directly plus a row shape naming records. Non-entity names are
  rejected at intake, so the gap cannot be silently accepted (design doc §7).

---

## Pipeline 3: Template-Based Ingestion (`tools/truth_extract_template.py` → `tools/truth_extract_validate.py`)

**Purpose:** Convert **free text** into a `.tl` corpus via an LLM-agnostic
extraction template. This is the pipeline for prose sources (articles,
reports, witness statements) where the facts aren't pre-structured.

**When to use:** Ingesting any free-text source. The template is the
**LLM-agnostic contract** (design doc §7) — any LLM fills it (Cline models,
Dolphin via copy-paste, future `--backend ollama|openai` HTTP client), and
the validator emits `.tl`. The human/LLM loop is explicit and auditable.

### Stages

| # | Stage | Tool | Input | Output | Why |
|---|-------|------|-------|--------|-----|
| 1 | Generate template | `truth_extract_template.py` | `source.txt` | `template.txt` (fill-in) | Converts prose into a structured template with slots for entities, relations, times, sources, confidence — plus the optional ORDERING section (the source's own sequencing rules) and DECLARATIONS / CLASSES sections (the corpus's conventions, Phase C2). The template IS the interface contract |
| 2 | Fill template | Human or LLM | `template.txt` | `template_filled.txt` | Extracts structured facts from prose AND states the conventions the source supports (source authority, relation requirements, objectives, event windows, identities, entity classes). LLM-agnostic: any backend that can fill a template works |
| 3 | Validate + emit | `truth_extract_validate.py` (+ optional `--doc-texts <file.txt>`) | `template_filled.txt` | `.tl` corpus + rejection report | Validates (unknown entities, arity mismatches, missing times, malformed declarations, `end` without `time`). Rejects malformed templates with clear per-line errors; output written ONLY on zero errors. Uses the shared `emit_tl` emitter from `truth_ingest.py`; declaration rows resolve through the SAME `resolve_declarations` the C1 intake uses and ordering rows through the SAME `resolve_ordering` (C3 — self-rules rejected, duplicates collapsed) — so both intakes accept/reject identically AND emit the same ordering block |

**Why the template step exists:** Free-text extraction quality is the known
ceiling (feasibility doc §3). The template makes the extraction explicit and
auditable — you can see exactly what the LLM extracted and correct it before
it enters the KB. Without this step, extraction errors silently corrupt the
corpus.

**Relation + modifier (Target 13, 2027-01-01):** the CLAIMS section accepts an
optional 10th `modifier` field after `time_prov_only`; `RELATION` is the
single-word base (e.g. `Born`) and a legacy fused name (`BornIn`) is split at
the first preposition token by the shared validator/emitter.

**Word-level atom contract (Target 4, 2027-01-01):** the template adds an
optional `ATOMS` section: `PRED | ARITY | SLOTS | TIME | MODS | SENSE |
SOURCE_REF | NEGATED | CONFIDENCE | CONTEXT`. Predicates are one word; slots
carry preposition/role labels plus one-word values; sense is optional; the
context sentence stays with the record (emitted as a comment). Senses are
declared for any word in optional `SENSES` rows `WORD | SENSE_ID | GLOSS`;
with SENSES present, an atom SENSE must resolve to that PRED's declared
sense, and a word with multiple senses must choose one. The validator reuses
the Target 3 atom checks and rejects fused names, multi-word slot values,
arity/slot-count mismatches, missing time on `TIME` frames, unknown/wrong-word
senses, and duplicate sense ids. The LLM role is lexicographer: it proposes
tokens, lemmas, classes, senses, and roles and never outputs a verdict or sees
gold labels. Worked homonym example (minute/read):
`evals/truth/atom_template/homonym_example_{source,filled}.txt`; regression
tests: `tools/test_atom_inputs.py` (also tests arbitrary bank/spring senses).
Legacy `CLAIMS` templates still validate.

**Atom verification (Target 5, 2027-01-01):** manifest columns `pred`,
`arity`, `slots`, `time`, `mods`, `sense` are read by `truth_verify.c` for
rows that carry an atom `pred`; `sense` is optional (a dash means none).
The verifier loads `resources/data/lexicon.tl` and calls
`truth_atom_match()`: predicate lemma, arity, frame fit, named slots with
entity comparison (`MentionText`, `SameAs`, direct constant), modifier
predicates, and time via `ProvTime` / `Before` / `ExpectedWindow`. A miss
returns a named decline (`unknown word`, `no sense`, `no frame fit`, `slot
absent`, `predicate absent`, `time absent`, `time conflict`, `modifier
absent`, `fused name rejected`); declined atom rows are UNKNOWN and skip E2
semantic fallback and cross-vocabulary bridging. Rows without an atom `pred`
keep the legacy verification path.

**Known limitations / future work:**
- Template filling is manual or LLM-dependent — no automated backend yet
  (the `--backend` flag is designed but not implemented). The Target 4 ATOMS
  contract is in place, and Target 5's C matcher supports up to 8 named
  slots; the `.tl` emitter accepts at most two non-time slot values per record
  and rejects more with the named gate `atom evidence arity > 2 not yet
  producible`.
- Extraction quality depends on the LLM/human doing the filling; there's no
  semantic validation that the extracted facts are actually supported by the
  source text (that's what Pipelines 4-5 verify AFTER ingestion).
- **Conventions must be stated, not inferred (Phase C2):** the DECLARATIONS
  and CLASSES sections are the filler's own assertions about standards
  (source authority, objectives, windows, identities, classes) — the tools
  never invent them. Leaving them empty is valid and produces honest
  declines; filling them wrongly is a stated standard the audit will check
  against (which is why every row is validated on the way in).
- **Ordering rules are the source's assertions, not our standards (C3):**
  ORDERING rows say what the source claims happened first — the one intake
  input that is a claim about the world rather than a convention we choose.
  The Altered Sequence check judges them against the evidence's own dating,
  so a wrong ordering row is itself auditable; a rule naming an entity no
  claim uses is rejected at intake (it could never be checked).
- No claim/evidence separation (same as Pipeline 2).
- **First real-world use (Oct 1, 2026) — the TIME article corpus:** the
  article went through this pipeline end-to-end (`evals/truth/time/time.tl` +
  `time_manifest.tsv`, 69 claims, internal-attestation gold) with receipts
  under `archive/scratch_20260930/` (`_time_r3_*`; grade check PASS, 2392
  checks). Two intake-side measurement defects surfaced and were fixed in the
  RUNNER — both banked: the `neg` column's y|n value domain (**OC-046**) and
  silent relation truncation in the claim struct (**OC-045**); the run's
  article findings (Dropped Time 69/69, Wrong Source 138/69) are the product.
  The corpus's next demand — grounding the DECLARATIONS values in an
  authority — was met Oct 3 (3a): `SourceRank(Donald Trump)` L3→L2 (Art II
  §3) resolves Wrong Source (r4: 0); Dropped Time 69/69 remains. The Oct 4 coverage/fidelity review (`evals/truth/time/time_extraction_review.md`) verified the extraction faithful and accounted for every silent outpoint family.
- **Constitution corpus (Oct 3, 2026, the follow-on):** the same pipeline,
  declarations-first — `evals/truth/constitution/constitution_template_filled.txt`
  → `constitution.tl` (15 claims, 5 SourceRank declarations, 153 doc-text
  chunks; regen byte-identical); audit 15/15 SUPPORTS, zero findings (no
  RelReq declared → Wrong Source declines honestly), grounding 225/225;
  `constitution_grounding.md` maps every declared row to a provision of
  `docs/SampleInputs/US_Constitution_text.txt`.



---

## Pipeline 4: FEVER Benchmark (`tools/truth_fever.py` + `src/truth_verify.c`)

**Purpose:** Evaluate the TruthEngine against the FEVER fact-verification
benchmark (NAACL 2018, arXiv:1803.05355). FEVER has 185k claims labeled
SUPPORTS / REFUTES / NOT ENOUGH INFO against Wikipedia evidence. This is the
**primary external eval** for claim verification.

**When to use:** To measure claim-verification accuracy against a labeled
benchmark. The 60-claim subset (`evals/truth/fever/`) is the current test; the
full 185k can be run by adjusting `--n-per-label`.

### Stages

| # | Stage | Tool | Input | Output | Why |
|---|-------|------|-------|--------|-----|
| 1 | Download | `truth_fever.py download [--wiki]` | — | `paper_dev.jsonl` (2 MB) + `wiki-pages.zip` (1.7 GB) | Fetches the FEVER shared-task dev set and the Wikipedia dump containing evidence sentence text |
| 2 | Sample | `truth_fever.py sample --n-per-label N --seed S` | `paper_dev.jsonl` | `subset.jsonl` | Seeded balanced subset (equal SUPPORTS/REFUTES/NEI). Reproducible |
| 3 | Resolve | `truth_fever.py resolve` | `subset.jsonl` + `wiki-pages.zip` | `subset_evidence.json` | Streams the wiki dump (latin-1 encoded), attaches evidence sentence text to each claim's (page, sent) pointers. Unresolved pointers tracked |
| 4 | Extract (LLM/human) | LLM or human | `subset_evidence.json` | `extracted_claims.json` | **The critical step.** Reads each claim's evidence sentences and writes: (a) the CLAIM as a query pattern (relation + optional modifier, args, functional flag, neg flag), (b) the EVIDENCE as structured fact records. The claim is NEVER asserted into the KB — it is the query |
| 5 | Emit | `truth_fever.py emit --extracted <path>` | `extracted_claims.json` | per-claim `.tl` KBs + `manifest.tsv` | Uses shared `emit_tl` and the shared atom mapper. Each KB has evidence facts + Mention records (force-mint query entities). Manifest: named TSV columns claim_id, kb_path, rel, modifier, arg1, arg2, functional, neg, gold, claim_text (legacy 8/9-column manifests without modifier still read); the relation predicate key is base + "__" + modifier atom (Born + in → Born__in; legacy fused names split at the first preposition token at emit). `--kb-dir` / `--manifest-out` choose the target; `--atom-evidence` maps a record's `"atom"` block through the shared mapper (default output stays byte-identical to the legacy emission) |
| 6 | Verify | `src/truth_verify.c` | `manifest.tsv` | `verify_results.csv` + `verify_summary.txt` | Loads each KB, forward-chains, issues 3-way verdict (SUPPORTS/REFUTES/UNKNOWN), runs outpoint audit. Computes accuracy vs. gold. Since **P4 (Sep 15, 2026)** the summary adds the **E5 per-source track records** + **Skill-12 calibrated-confidence** sections and the CSV a trailing `confidence` column (label-free; gold appears only in the tier × gold calibration table). Since **P5 (Sep 17, 2026)** the summary also carries the **pluspoint pass** (dual-of-decline): judged/satisfied/violated per pluspoint, pluspoints present n/14, the not-judged list, and pluspoint density by confidence tier. P5 changes NO verdict, tier or pre-existing column (0 differing CSV rows vs the p4b receipts). Since **Findings-first v2 (Sep 20–21, 2026; design §4.9a)** the verdict is DERIVED from the audit findings (`truth_engine_derive_verdict_ex`): the summary reports the findings-decided vs geometry-carried split + the basis distribution, the CSV gains a trailing `basis` column, and the E2 fallback runs downstream of the derivation, gated (`basis != attestation_gap_support`) so it can never undo a findings-decided verdict. HalluMix r37 = 12/12 with 0 differing rows vs r35; FEVER r37 = 59/60 with verdicts identical (2 negated claims gain the correctly-polarized claim-side Falsehood finding). Since **OC-049 (Oct 4, 2026)** the runner REFUSES vacuous runs — 0 rows valid for the manifest's mode, an empty/header-only manifest, every KB load failing, or an output path equal to the manifest → ERROR + exit 1 with no receipt (pre-scan before outputs open + post-loop belt + collision guard). Since **3b (design §13, Oct 4, 2026)** a row's `kb_path` may be a `;`-separated list of KBs merged into ONE evidence pool (one forward-chain, one verdict; shared identity tokens across a row's files refuse the run unless `--merge-shared-ids` asserts the overlap). Since **OC-054 (Oct 6, 2026)** the E2 fallback's domain pool excludes every declaration relation (`is_meta_rel` re-derived — MentionText/DocText/SchemaArg1/SameAs/ProvEnd added) and `truth_grade_check.py` enforces it (fails any meta `matched_rel`); verdicts unchanged (0 non-reporting diffs across all 6 corpora) |

**The extraction step (stage 4) deserves special attention:** This is where
the pipeline bridges from raw text to structured facts. The LLM/human must:
- Identify the claim's core relation and arguments (the query pattern): write `relation` as a single-word base (e.g. "Born") and the preposition/role as the optional `modifier` (e.g. "in"); legacy fused names ("BornIn") are still accepted and split at emit (Target 13, 2027-01-01)
- Convert each evidence sentence into one or more structured fact records
- Assign provenance (source = Wikipedia article ID)
- Mark explicit negations with `neg: true`
- NEVER assert the claim itself into the KB

The claim-as-query design is intentional: the KB contains ONLY evidence, and
the verifier checks whether the claim follows from that evidence. This
separation is what makes the verdict meaningful.

**Manifest format (8 TSV columns):**
```
claim_id  kb_path  rel  arg1  arg2  functional  neg  gold
22195     evals/truth/fever/kb/claim_22195.tl  WorkedWith  E01  E00  0  0  SUPPORTS
```
- `arg2` = "-" for unary queries
- `functional` = "1" if the relation is functional (one arg2 per arg1)
- `neg` = "1" if the claim asserts a negation (!P)
- `gold` = SUPPORTS / REFUTES / NOT ENOUGH INFO

**Results (60-claim subset, current — 23/60 per blind-extraction binary receipt run 2026-12-31):** 38.33%
accuracy (23/60).
SUPPORTS 1/20, NOT ENOUGH INFO 20/20, REFUTES **2/20**. This supersedes the
58/60 (96.67%) label-aware baseline, which had SUPPORTS 20/20, NOT ENOUGH INFO 20/20,
REFUTES 18/20. The historical baseline gains came from
(1) a dead-code fix — the functional-conflict path never matched because it
passed a 1-arg pattern to `tl_kb_match_neg` (pattern-arity == fact-arity
required); now `{arg1, NULL}` n_args=2, which alone lifted REFUTES 3/20 →
15/20; (2) the E2 semantic fallback's value-mismatch refutation for
functional claims (43042 `EstablishedIn` vs `EstablishedOn`, sim 0.9969); and
(3) E3 contradiction-aware extraction (Sep 1, 2026) — a deterministic tier-2
value-contrast rule mining `!P(...)`/`ProvNeg` from the raw sentence pool,
which flipped 149492/43608/183593 (the former non-functional value-mismatch
errors). In that historical baseline the single remaining error was **212317** — the
known gold-error case (OC-013). The current 23/60 receipt comes from blind
extraction (Targets 1 and 4 of `archive/programs/program_sonnet_critique_20261214.md`):
extraction never sees gold labels, and NEI claims get entity-based evidence
retrieval.

**Word-level re-baseline (Target 6, 2027-01-01).** `python tools/truth_fever.py
words-manifest` combines the Target 1 atom sample (12 claims) with the legacy
60-row manifest and writes `evals/truth/fever/manifest_words.tsv`: 12 rows
carry atom columns (`conversion=converted`), 48 keep legacy columns
(`conversion=not_yet_converted`). Running `bin_truth_verify.exe` on it gives
**22/60 (36.67%, Wilson [25.62%, 49.32%])** versus the legacy baseline
**23/60 (38.33%, [27.09%, 50.98%])**; HalluMix stays 11/12. All 12 atom rows
decline (11 `predicate absent`, 1 `slot absent`) because the evidence KBs
were not re-emitted to atom predicate keys. The converted rows have 0 fused
relation keys and 0 multi-word modifiers; the full word manifest has 18 fused
keys and 3 multi-word modifiers left on the 48 unconverted rows. Report:
`docs/memory/eval_target14_words_20270101.md`.

**Full word-level claim conversion (2027-01-01).** The remaining 48 FEVER
claims were annotated with the Target 4 lexicographer ATOMS contract
(`evals/truth/words_sample/template_48_filled.txt`, validated by
`truth_fever.py words-template` to `claims_remaining48.json`) and merged with
`words-manifest --extra-sample`. `manifest_words.tsv` now has 60/60 atom rows,
0 fused relation keys, and 0 multi-word modifiers. Measured on
`bin_truth_verify.exe`: **20/60 (33.33%, Wilson [22.73%, 45.94%])**; all 60
atom rows decline against legacy evidence KBs (`kb/` holds legacy keys, no
atom facts for the 48 new predicates). The legacy baseline stays 23/60. Report:
`docs/memory/eval_target15_words_full_20270101.md`.

**Atom evidence corpus (2027-01-01).** `truth_fever.py emit --atom-evidence`
writes `evals/truth/fever/kb_words/` from the nested `atom` blocks and
atom-only evidence records in `extracted_claims.json`. The full 48 conversion
adds 13 atom records for 9 claims; 39 claims have no atom fact in attached
evidence. Regenerate the base manifest, the 60-row word manifest, and the
atom target: `emit --atom-evidence --kb-dir evals/truth/fever/kb_words
--manifest-out evals/truth/fever/manifest_words_kb.tsv` then `words-manifest
--extra-sample evals/truth/words_sample/claims_remaining48.json --manifest
evals/truth/fever/manifest_words_kb.tsv --out evals/truth/fever/manifest_words.tsv`
then `words-manifest --split-coordination --extra-sample
evals/truth/words_sample/claims_remaining48.json --manifest
evals/truth/fever/manifest_words_kb.tsv --out
evals/truth/fever/manifest_words_kb.tsv` (63 rows; 3 coordination splits).
Measured on the word manifest against `kb_words/`: 20/60 (unchanged): 55
declines, 5 matches demoted to UNKNOWN. Atom target: 20/63 (58 declines, 3
`time conflict`, 5 matches demoted). The legacy `kb/` and `manifest.tsv`
regenerate byte-identical; the legacy receipt stays 23/60. Open blockers:
OC-ORG-57/58/59; report `docs/memory/eval_target16_evidence_atoms_20270101.md`.
HalluMix has a separate atom target (`kb_atoms/`,
`manifest_atoms.tsv`, `claims_atoms.json`), produced by `truth_hallumix.py
emit --atom-evidence` plus `atoms-manifest`; its lexicon frames live in
`resources/data/lexicon.tl`. Without `hallumix.parquet` emit writes no DocText.
The legacy HalluMix baseline stays 11/12; the atom target scores 6 of 12
correct (5 atom matches demoted, 7 declines). Plan and limits:
`docs/memory/plan_fever_evidence_atom_20270101.md`.

**Baseline comparison (Target 10, 2027-01-01).** Full report:
`docs/memory/eval_target10_baseline_20270101.md`. On the same 60 dev claims an
off-the-shelf NLI baseline scores 39/60 (65.00%, Wilson [52.4, 75.8]) vs the
symbolic engine's 23/60 (38.33%, [27.1, 51.0]) — gap +26.7 pp, 95% CI
[8.8, 42.3]. On a held-out 512-claim split (seed 20270101, dev 60 excluded)
the baseline scores 291/512 (56.84%, [52.5, 61.1]) with ECE 0.37 and 75.3%
abstention on gold NEI. The symbolic engine has no held-out score yet:
extracted facts exist only for the 60 dev claims.

**Known limitations / future work:**
- **Extraction is manual/LLM-dependent** — no automated extraction backend.
  The 60-claim subset was hand-extracted; scaling to 185k requires automation.
- **Word-level conversion is partial (Target 6)** — only 12 of 60 claims have
  the Target 1 atom annotation; 48 are marked `not_yet_converted`, and the
  evidence KBs are still legacy-schema, so the 12 atom rows decline until the
  evidence side is converted.
- **De-facto-functional relations under-marked** — the functional flag is 0
  for relations that are unique in practice (`Occupation`, `WrittenBy`,
  `CommissionedWork`), so a different arg2 does not REFUTE. Distinguishing
  them needs a per-relation functional-propagation rule or a
  lexical-similarity-plus-arg2 test (E3/E5).
- **Temporal predicates** — `FormerX`/`Exhausted`-style gold labels encode
  time ("formerly") the extraction fights; negated-evidence mining (E3) and
  timeline conventions (D3) apply.
- **Semantic fallback mixes lexical and learned similarity** — E2 v2 scores
  relations with `max(bigram-Dice, SemSynonymy)`: bigram-Dice is the lexical
  part, and `SemSynonymy` is a learned contrastive embedding service trained
  in-process on `evals/truth/sem_synonymy_data.tsv` (202 terms since Target 3).
  The threshold (tsyn=0.30) is calibrated on n=12 HalluMix; E4 must re-validate
  at ≥200 claims.
- **Single-source evidence** — each claim's evidence comes from listed
  Wikipedia pages only. Multi-document grounding not exercised.

---

## Pipeline 5: HalluMix Benchmark (`tools/truth_hallumix.py` + `src/truth_verify.c --binary`)

**Purpose:** Evaluate the TruthEngine against the HalluMix hallucination
detection benchmark (Quotient AI, 2025, arXiv:2505.00506). HalluMix has 6,500
examples pairing shuffled document chunks (with random distractors from
unrelated sources) with a response, labeled faithful / hallucinated. This is
the **secondary external eval** — it tests whether the structural verifier
can detect hallucinations (unsupported or contradicted claims).

**When to use:** To measure hallucination-detection accuracy. The 12-claim
hand-extracted sample (`evals/truth/hallumix/`) is the current test; the full
6,500 can be sampled via `truth_hallumix.py sample`.

### Stages

| # | Stage | Tool | Input | Output | Why |
|---|-------|------|-------|--------|-----|
| 1 | Download | `truth_hallumix.py download` | — | `hallumix.parquet` (24 MB, 6500 rows) | Fetches HalluMix parquet from HuggingFace (`quotientai/HalluMix`) |
| 2 | Sample | `truth_hallumix.py sample --n N --seed S` | `hallumix.parquet` | `hallumix_subset.jsonl` | Seeded balanced subset (equal faithful/hallucinated). Requires pyarrow |
| 3 | Extract (LLM/human) | LLM or human | `hallumix_subset.jsonl` | `extracted_claims.json` | Same extraction contract as FEVER stage 4 (relation + optional modifier; legacy fused names split at emit): response (answer) → query pattern, document chunks → evidence facts |
| 4 | Emit | `truth_hallumix.py emit` | `extracted_claims.json` | per-claim `.tl` KBs + `manifest.tsv` | Same emitter as FEVER. Manifest named columns: claim_id, kb_path, rel, modifier, arg1, arg2, functional, neg, gold (binary gold 0=faithful, 1=hallucinated; legacy 8-column manifests without modifier still read) |
| 5 | Verify | `src/truth_verify.c --binary` | `manifest.tsv` | `results.csv` + `summary.txt` | Binary mode: gold 0 correct iff verdict=SUPPORTS; gold 1 correct iff verdict!=SUPPORTS. Since **P4 (Sep 15, 2026)** the summary also carries the E5 per-source track records + Skill-12 calibrated-confidence sections and the CSV the trailing `confidence` column. Since **P5 (Sep 17, 2026)** it also carries the pluspoint pass (dual-of-decline) block — judged/satisfied/violated, present n/14, not-judged list, density by tier; verdicts unchanged. Since **Findings-first v2 (Sep 20–21, 2026)** the verdict comes from `truth_engine_derive_verdict_ex` (bases recorded per claim; the CSV gains a trailing `basis` column; the E2 fallback is downstream and gated so it cannot undo a findings-decided verdict) — 12/12 preserved with 0 differing rows vs r35. Since **OC-049 (Oct 4, 2026)** the runner refuses vacuous runs (same guard set — this pipeline WAS the defect: a `--binary`-less run wrote a claims:0 receipt and exited 0). Since **3b (design §13, Oct 4, 2026)** `kb_path` may be a `;`-separated list merged into one evidence pool (identity guard + `--merge-shared-ids`). Since **OC-054 (Oct 6, 2026)** the E2 domain-pool exclusion + the grade-check belt apply here too (verdicts unchanged) |

**Stored extraction artifacts (2027-01-01):** the 12-claim sample now has a reproducible extraction input at `evals/truth/hallumix/extracted_claims.json`, source rows at `hallumix_template_sources.json`, and per-claim template source/filled files under `template/`. Fresh extraction through the template path validates all 12 templates and loads all 12 emitted .tl corpora in C; the adapter path re-emits the 12 KBs and verifies **11/12 (91.67%)** with `bin_truth_verify.exe --binary` (fresh run 2027-01-01).

**Binary mode (`--binary`):** In this mode, the verdict is collapsed to a
binary decision: "supported" (verdict=SUPPORTS) vs "not supported" (verdict=
REFUTES or UNKNOWN). This matches HalluMix's binary label. The 3-way verdict
is still computed and reported per-claim; only the correctness calculation
changes.

**Manifest format:** Same 8 TSV columns as FEVER, but `gold` is "0" (faithful)
or "1" (hallucinated). The `--binary` flag is auto-detected by the gold value.

**Results (12-claim sample, current — 12/12 since Sep 7, 2026):** 100%
accuracy (12/12). Both former errors are resolved, each by a different
mechanism:
- **h006** (faithful, UNKNOWN) — query `Holding(Person,Tool)` vs evidence
  `Using(Person,Sledgehammer)` — RESOLVED by the E2 **v2** semantic-synonymy
  relation kernel (`sim=0.9985`, score ≥ tsyn=0.30 → SUPPORTS, logged with its
  score; the Dice-only v1 kernel saw 0.4000).
- **h009** (hallucinated, SUPPORTS) — distractor contamination: a distractor
  document contained `BestTraveled(Road,Groups)` matching the query — RESOLVED
  by the **rule-1 attested-support demotion** (Sep 7, 2026): the support
  tuple's only Prov row is flagged Added Inapplicable Data, so the verdict
  demotes SUPPORT → UNKNOWN, which is the correct outcome for a hallucinated
  claim; the CSV records `demoted=1`.

**Known limitations / future work:**
- **Same extraction bottleneck as FEVER** — manual/LLM-dependent, no automated backend. The 12-claim sample now has stored extraction and template artifacts (`extracted_claims.json`, `hallumix_template_sources.json`, `template/`), but extraction stays LLM/manual.
- **Distractor sensitivity** — HalluMix deliberately mixes irrelevant document
  chunks. If a distractor happens to contain a fact matching the query, the
  verifier falsely reports SUPPORTS (the h009 case). On this sample the rule-1
  attested-support demotion catches it (the support tuple is ungrounded in the
  DocText), but the general risk stands: if a distractor's text actually
  grounds the tuple, only provenance-aware scoring (weight facts by source
  relevance) would separate it — still a Phase B2+ enhancement.
- **Arity discipline is the v1 anti-contamination gate** — the E2 fallback
  matches binary queries to binary facts only and unary to unary, which blocks
  `TripledCosts` vs `MentionCosts` (h010) and `Sleeping` vs Sitting/Reading
  (h011) false matches.
- **Shuffled order not exploited** — HalluMix shuffles document order, which
  should trigger "Altered Sequence" outpoints for temporal claims, but this
  extractor doesn't mine ordering rules. The intake side now exists (the C1
  `--ordering` flag / the template's ORDERING section, C3) — the missing
  piece is an extractor that derives rules from document order or claim
  dating.
- **Small sample** — 12 claims is not statistically significant (E4 scales to
  ≥200 with CI re-validation of tsyn). Scaling to the full 6,500 requires
  automated extraction.

---

## Pipeline 6: Cross-Document Claims

**Entry point:** `tools/truth_crossdoc.py` → `bin_truth_verify.exe`

**What it does:** verifies claims whose evidence is spread across **two or more**
documents (`.tl` KBs) merged into **one evidence pool** through intake namespace
declarations (`Namespace(ns).`). Distinctly-namespaced files merge without
`--merge-shared-ids`; the multi-KB guard (`load_kb_list` in `src/truth_verify.c`)
skips the shared-identity refusal when every file declares a pairwise-distinct
namespace. Bridge rules (TL Datalog sidecar, `Namespace(bridge).`) join facts
across documents — a derivation that is impossible from either document alone.

**Stages:**

1. **Namespace regeneration** — each source KB is regenerated with
   `truth_ingest.py --namespace <ns>` (or `truth_extract_validate.py
   --namespace <ns>`), which prefixes every minted id (`ns_E00`, `ns_T01`, …)
   and emits `Namespace(ns).`. The un-flagged regeneration must be byte-identical
   to the live `.tl` (the flag is inert when absent).

2. **Bridge rules** — a sidecar `.tl` file declares `Namespace(bridge).` and
   carries UPPERCASE-initial TL rule constants whose lowercase-initial args are
   variables bound by facts from one document and guarded by facts from another.
   Example: `CertificationUnderStateRules(x, y) <- CertifiedByState(x, y),
   PrescribesElectionRules(y).` where the first atom binds from the TIME KB and
   the second from the Constitution KB.

3. **Manifest** — `truth_crossdoc.py manifest` writes `manifest.tsv` whose
   `kb_path` is a `;`-list of all KBs (including the bridge sidecar). It
   validates pairwise-distinct namespaces and zero bare minted ids per KB
   (refusing, never guessing, on conflation risk — design doc §13).

4. **Verify** — `truth_crossdoc.py verify` runs `bin_truth_verify.exe` on the
   manifest. The merged pool forward-chains once; one verdict per claim.
   Per-KB verdict provenance (`kb_file_verdict`, grades `kb_provenance` field)
   reports which file ALONE would yield each verdict — on cross-document claims
   every single file returns UNKNOWN, proving cross-file necessity at the
   attribution level.

5. **Delivery** — results CSV + summary (same schemas as Pipelines 4-5) plus
   optional `--grades` JSONL export (`truth-grades/1`, design doc §4.16).

6. **Byte gate** — `python tools/_check_crossdoc.py` compares the committed
   receipts against freshly regenerated ones and exits 0 only if all three
   are byte-identical. The receipts are the corpus's evidence of what the
   engine did, so an upstream corpus change (a new declaration, a
   re-minted id) must be read and re-accepted, not absorbed. When the gate
   fails, diff the artifacts before touching either — an upstream corpus
   change and a tool regression look identical from the gate's output.

**Known boundaries:**
- **cx11 miss** (documented known-gap probe): the E2 fallback's bigram-Dice
  kernel can flip a structural UNKNOWN to SUPPORTS at sim just above tsyn;
  fully logged in the summary's Flips section.
- **Default-threshold necessity leak:** under default `--tsyn 0.30`, a
  single-document pool can flip cross-document SUPPORTS claims back via the
  same kernel (analogical resemblance, never derivation); necessity probes pin
  `--tsyn 1.1`.
- **Dropped Time × N:** on a merged pool of N KBs, Dropped Time fires on every
  row (shared-KB multiplication); this is the same evidence-side property
  recorded in the TIME/extclaim reviews.

**Existing corpus:** `evals/truth/crossdoc/` — 11 claims over TIME ×
Constitution with 4 bridge rules, 10/11 correct (cx11 = known-gap probe),
32/32 generator belt, grade check 368/0, engine 332/332. The receipts were
refreshed on Oct 20, 2026 after the upstream corpora changed (TIME gained 61
`SlotClass` declarations, Constitution gained 13 `RelReq`); the drift was
confined to the pluspoints block, with no verdict, basis, or finding
changed. See the corpus readme for the full refresh record.

---

## Cross-Cutting Concerns

### The Extraction Bottleneck (Pipelines 3, 4, 5)

All pipelines that handle raw text share the same bottleneck: converting
prose into structured (relation, args, time, source) records. Currently:
- **Human extraction** (demo datasets) — accurate but doesn't scale
- **LLM extraction** (decision D4) — scalable but quality-dependent
- **Template workflow** (Pipeline 3) — auditable but still needs human/LLM

**Future work:** An automated extraction backend (`--backend ollama|openai`)
that reads source text and emits structured records. The template format is
already the contract — the backend just fills it. This is the single
highest-leverage improvement for scaling Pipelines 4-5 to full size.

### Semantic Matching Gap

The verifier's primary path is **exact structural matching**. Since Phase E2 a
semantic fallback closes the synonymy gap; since E2 v2 its relation similarity
is `max(bigram-Dice, SemSynonymy)` — a lexical kernel combined with the learned
`SemSynonymy` service (202 terms). When the structural verdict is
UNKNOWN, subject-anchored, arity-matched positive KB domain facts are scored by
that relation similarity × a **TlDB3 bilinear object test**
(`tl_db_query` > 0.5), score = sim × (match ? 1 : 0.80), flipping to SUPPORTS
at tsyn=0.30 (or REFUTES for a functional value-mismatch). This resolved the
HalluMix h006 `Holding`/`Using` FN and the FEVER 43042 `EstablishedIn`/
`EstablishedOn` value-mismatch.

**Remaining gaps / future work:**
- **Mixed lexical + learned similarity** — relation similarity is
  `max(bigram-Dice, SemSynonymy)`: bigram-Dice is lexical, while the learned
  `SemSynonymy` service (202 terms) supplies trained synonym equivalents.
  Scaling the synonym vocabulary beyond 202 terms remains optional future work.
- **De-facto-functional relations** — FEVER marks `Occupation`, `WrittenBy`,
  `CommissionedWork` as non-functional, so an identical-relation different-arg2
  case stays UNKNOWN (the v1 decision correctly refuses to treat it as a
  contradiction). A per-relation functional-propagation or
  lexical-similarity-plus-arg2 distinction rule is the next step (E3/E5).
- **Confidence** — the analogical object mass (`tl_db_decode`, T=1) is
  reported per flip but not yet used in the decision; threshold + CIs need
  re-validation at E4 scale (≥200 claims).

### Outpoint Coverage

**All 14 Data Series outpoints are implemented** (P2/P3, Sep 14–15, 2026);
**5 fire on real data** (#1 Omitted Data, #4 Falsehood, #8 Assumed Differences,
#11 Contrary Facts, #13 Added Inapplicable Data), and **#12 Added Time** fires
3/3 precision 1.000 on its own bench scene. The bench emitter now declares every convention the synthetic corpus can honestly
carry (B1–B5, Sep 18–19, 2026): `EntityClass`/`SchemaArg1` (#7), `MentionText`
(#8), `DocText` (#13, B3), `Target` (#9, B4) and `ExpectedWindow` + dynamic
1-step `ProvEnd` (#12, B5) — **11 of 14 pluspoints judged-and-satisfied on the
clean corpus, 0 violated**. The remaining 3 DECLINE HONESTLY: Adequate Data +
Correct Relative Importance are claim-side only (the bench runs no claim;
OC-033), and `SameAs` (#6) needs a genuine entity equivalence the corpus model
does not contain — a declared identity between two of its 32 distinct entities
would be false and would fire the detector on the clean corpus (OC-034). The
real-corpus emission backlog (design doc §4.4/§4.15): `SameAs`, `Target`,
`ExpectedWindow` + `ProvEnd`, `Importance(rel,L)` (#5), and real-corpus standing
conventions (`SourceRank` / `RelReq`, #10 Wrong Source); `DocText` shipped for
the bench (B3) and real corpora still need extraction to emit it (and per
OC-033, Adequate Data + Correct Relative Importance are claim-side /
repetition-side, not DocText-unlockable). Declines are honest, not defects:
the conventions are ours to emit upstream, the outpoints are properties of
the world.

### The Claim-as-Query Pattern (Pipelines 4-6)

The claim is NEVER asserted into the KB. The KB contains only evidence facts,
and the verifier checks whether the claim follows. This makes the verdict
meaningful — if you asserted the claim, SUPPORTS would be trivially true.

The cost: REFUTES can only be detected when the evidence explicitly contains
a negated fact or a functional conflict. Most real-world REFUTES cases need
contradicting evidence in the KB, requiring either (a) the contradicting
evidence to be extracted, or (b) semantic matching to detect the contradiction.
This is why FEVER REFUTES is the weak point.

---

## Quick Reference: Which Pipeline When

| You have… | Use pipeline | Command |
|-----------|-------------|---------|
| Structured records (CSV/JSON) to audit | Direct Ingestion | `python tools/truth_ingest.py input.csv output.tl` |
| Free text to audit | Template Ingestion | `python tools/truth_extract_template.py text.txt template.txt` → fill → `python tools/truth_extract_validate.py template_filled.txt output.tl` |
| Want to test engine detection rates | Synthetic Benchmark | `bin_truth_bench.exe` |
| FEVER claims to verify | FEVER | `python tools/truth_fever.py download && ... && bin_truth_verify.exe manifest.tsv ...` |
| HalluMix claims to verify | HalluMix | `python tools/truth_hallumix.py download && ... && bin_truth_verify.exe --binary manifest.tsv ...` |
| Claims across 2+ documents | Cross-Document | `python tools/truth_crossdoc.py manifest --kbs A.tl B.tl --namespaces nsA nsB --bridge bridge.tl --claims claims.tsv --out manifest.tsv` → `python tools/truth_crossdoc.py verify --manifest manifest.tsv --results results.csv --summary summary.txt --grades grades.jsonl` |
| A new text corpus to verify | Template → FEVER-style | Extract → `truth_fever.py emit` or `truth_hallumix.py emit` → `truth_verify.c` |
