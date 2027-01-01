# TruthEngine — Plan: Atom Evidence Through All KB Pipelines (FEVER, HalluMix, General Ingestion) (2027-01-01)

**Date:** 2027-01-01
**Created:** 2027-01-01
**Revised:** 2027-01-01 (fresh-eyes review; scope expanded from FEVER only to all KB intakes)
**Program:** `archive/programs/program_predicate_calculus_claims_20270101.md` — Target 6 follow-up
**Branch:** `feature/predicate-calculus-claims`
**Status:** IMPLEMENTED Phases 0–5 and HalluMix atom corpus (2027-01-01). Record below.

---

## Objective

Make **evidence KBs** across all pipelines carry atom predicate keys so the atom
matcher can read them, and make every intake accept atom evidence records through
one shared validator and mapper.

This covers:

1. **FEVER** — the 12 converted atom claim rows in `evals/truth/fever/manifest_words.tsv`
   (today all 12 decline: 11 `predicate absent`, 1 `slot absent`, because `kb/` holds
   legacy relation keys).
2. **HalluMix** — the shared emitter path must accept atom evidence records and
   emit atom keys; the legacy baseline must stay reproducible.
3. **General-purpose ingestion** — direct CSV/JSON (`truth_ingest.py`) and the
   free-text template (`truth_extract_validate.py` ATOMS) must use the same atom
   record contract and the same emitter behavior.

This plan changes only the **evidence side** and the **Layer 3 intake tools**. It
does not change claim gold labels, detector logic, or lexicon scores. It never
adds a claim fact to a KB. A tuple the evidence does not assert stays UNKNOWN.

---

## Implementation record (2027-01-01)

- **Phase 0 done.** `truth_ingest.map_atom_record()` is the one atom-to-record
  mapper now used by direct CSV/JSON, template `ATOMS`, FEVER emit, and
  HalluMix emit. `validate_atom_record` checks frame slot labels and order
  (from `LexSlot` in `resources/data/lexicon.tl`), accepts ISO evidence times,
  and the emitter adds `MentionText(T-id, time token)` for atom records.
  `load_csv`/`load_json` accept atom-only rows and reject mixed atom/legacy
  rows. `validate_records` maps atom records and rejects more than 2 non-time
  slot values with the named gate `atom evidence arity > 2 not yet producible`.
  FEVER/HalluMix `emit` gained `--atom-evidence`; FEVER also gained `--kb-dir`
  and `--manifest-out`. Legacy FEVER `kb/` and manifest regenerate
  byte-identical with the default emit; template ATOMS uses the shared mapper.
- **Phase 1 done (3 of 4 candidates).** Atom blocks were added to the evidence
  records in `evals/truth/fever/extracted_claims.json` for 54164 (`Actress`),
  32958 (`Compete`), and 179029 (`Study`). The atom block is nested under
  `"atom": {...}` because a record already has a legacy `time` field (see
  OC-ORG-53). 90589 stays pending Phase 2.
- **Phase 4 measured.** `evals/truth/fever/kb_words/` and
  `evals/truth/fever/manifest_words_kb.tsv` regenerate twice identically.
  Receipts: `verify_results_words_kb.csv`, `verify_summary_words_kb.txt`.
  Of the 12 atom rows: 10 decline; 54164 and 32958 match the atom tuple
  (SUPPORT), then the Added Inapplicable Data finding demotes both to UNKNOWN.
  179029 emits `Study__at(E02, E03, T00)` but does not match the claim value
  `at=school` (evidence value is `cartoonist_and_illustrators_school`). The
  word manifest stays at 22/60; legacy receipts are unchanged.
- **Phase 5 fixtures done.** A direct JSON atom record emits through the
  shared mapper, loads in C, and matches in `truth_atom_match` with 0 declines
  (then the same Added Inapplicable Data demotion applies). HalluMix baseline
  `kb/` and `manifest.tsv` are untouched; HalluMix emit cannot be rerun here
  because `hallumix.parquet` is not present locally (its legacy record path is
  unchanged: atom blocks are copied only with `--atom-evidence`).
- **Phase 2 done.** Decision (a) for 90589: in C `truth_atom_match` a claim
  slot label with value `-` is an unconstrained wildcard (a frame slot the
  claim does not name at all still declines `slot absent`); functional
  conflict and slot comparison skip wildcard slots. Engine test added
  (wildcard matches a fact with one fewer non-time arg). 90589 evidence got a
  nested `Born` atom block (`subject=francis_i;in=-;time=1494-09-12`); it now
  declines `time conflict` (claim `december` vs stated date) instead of
  `slot absent`. 212317 coordination: `truth_fever.py words-manifest
  --split-coordination` expands a repeated claim slot into one atom row per
  value (shared claim_id; `Child@subject` modifier scoped to its subject);
  the atom manifest has 61 rows, the 60-row word manifest is unchanged.
- **Phase 3 done (one atom match).** 53320 gained two atom-only evidence
  records (`Actor(subject=sean_penn, present)` from `Best Actor` /
  `leading man roles in film`, and `Film(sean_penn)` from `roles in film`).
  Atom-only records are skipped by the legacy emit; legacy `kb/` is
  byte-identical. Atom result: 53320 matches SUPPORTS then the Added
  Inapplicable Data finding demotes it to UNKNOWN. The other 6 processed claims
  have no sentence-stated fact for the claim predicate and stay UNKNOWN:
  22195 and 100038 have no evidence sentences; 212317 states fashion designers
  and former actresses, not Artist/Child; 43608 evidence mentions only the
  name; 72578 evidence is the `== History ==` heading (and arity 4 stays
  behind the gate); 55444 states `specialises in men's clothing`, not Sell;
  119875 states StarredIn, not Nominate. 90589 atom block was added as above
  (counted in Phase 2).
- **HalluMix atom corpus done.** `resources/data/lexicon.tl` gained 31 general
  frames (47 total) and their word forms/slots. `extracted_claims.json`
  evidence records carry nested `atom` blocks (MentionCosts stays legacy: its
  predicate is fused and the source does not assert costs);
  `evals/truth/hallumix/claims_atoms.json` holds the 12 claim atoms;
  `truth_hallumix.py emit --atom-evidence` falls back to no DocText with a
  warning when `hallumix.parquet` is absent; new `atoms-manifest` joins claim
  atoms onto the binary manifest. Separate target: `kb_atoms/`,
  `manifest_atoms.tsv`, `verify_results_atoms.csv`,
  `verify_summary_atoms.txt`. Measured: 6 of 12 correct (5 atom rows match
  then are demoted to UNKNOWN by Added Inapplicable Data; 7 decline); the
  legacy baseline `kb/`, `manifest.tsv`, `verify_summary.txt` stay 11/12.
- **Phase 2/3 atom target measured.** `manifest_words_kb.tsv` has 61 rows
  (13 converted); `verify_summary_words_kb.txt`: 22/61 correct, 13 atom rows,
  10 declines (1 `time conflict` for 90589; 9 no matching tuple). The 3
  matches (54164, 53320, 32958) are demoted to UNKNOWN. Word manifest receipt
  stays 22/60; legacy 23/60 and the HalluMix baseline 11/12 are unchanged.
- **Full 48 conversion (2027-01-01).** The remaining 48 FEVER claims were
  processed from their attached evidence sentences: 13 atom evidence records
  were added for 9 claims (203610, 20694, 37768, 25458, 72654, 220296,
  126963, 181880, 12691); 39 claims have no atom fact in attached evidence
  (22 empty pools; 17 no stated claim fact; 104152 also behind the C9 gate).
  `emit --atom-evidence` runs twice identical; `manifest_words.tsv` now points
  at `kb_words/` (60 atom rows) and stays 20/60; the atom target
  `manifest_words_kb.tsv` has 63 rows (3 coordination splits) and scores 20/63.
  Report `docs/memory/eval_target16_evidence_atoms_20270101.md`; blockers
  OC-ORG-57/58/59 are open.

---

## Pipeline rule (how KBs are made)

The `.tl` files under any `kb/` directory are generated outputs, not source files.

| Pipeline | Source artifact | Emitter | Validator / shared check | Output |
|---|---|---|---|---|
| FEVER | `evals/truth/fever/extracted_claims.json` | `truth_fever.py emit` | shared `truth_ingest` | `kb/*.tl` + `manifest.tsv` |
| HalluMix | `evals/truth/hallumix/extracted_claims.json` | `truth_hallumix.py emit` | shared `truth_ingest` | `kb/*.tl` + `manifest.tsv` |
| Direct ingestion | CSV / JSON | `truth_ingest.py` | shared `truth_ingest` | `.tl` + optional entity map |
| Template ingestion | filled template (`ATOMS` / `CLAIMS`) | `truth_extract_validate.py` | shared `truth_ingest` | `.tl` |
| Cross-document | namespaced regeneration of the above | same tools with `--namespace` | shared `truth_ingest` | namespaced `.tl` + `;`-list manifest |

All five call the shared `truth_ingest` validator and emitter (`validate_records`,
`emit_tl`). No agent edits emitted `.tl` text. Standing rule (root `AGENTS.md`,
`tools/AGENTS.md`, FEVER/HalluMix AGENTS.md): change the source artifact or the
emitter, then regenerate.

---

## Fresh-eyes audit — what does not mesh today

Read from `tools/truth_ingest.py`, `tools/truth_extract_validate.py`,
`tools/truth_fever.py`, `tools/truth_hallumix.py`, `src/truth_engine.c`
(`truth_atom_match`), and `src/truth_verify.c`.

- **G1 — No shared atom-to-record mapper.** The mapping (pred + first non-core slot
  → relation key; slot values → args) exists only inline in
  `truth_extract_validate.py` ATOMS. FEVER and HalluMix emitters ignore atom
  fields entirely. Direct ingestion loads atom fields but does not map them.
- **G2 — Direct ingestion rejects atom records.** `load_json` needs `relation`;
  `load_csv` needs `relation` and `arg1`; `validate_records` calls
  `validate_atom_record` and then checks the empty legacy `args` field
  (`needs at least 1 argument`).
- **G3 — Slot order is not frame order.** The template mapper builds args from
  `slots_parsed` in written order. `validate_atom_record` checks arity and time
  only; it does not check that slot labels exist in the lexicon frame or that
  order matches the frame. The C matcher compares fact args in lexicon frame
  order, so a reversed slot list silently fails to match.
- **G4 — High-arity atom facts cannot be emitted.** `validate_records` rejects
  more than 2 args. `emit_tl` writes only `ProvArg1`/`ProvArg2` and
  `SchemaArg2`. The C atom matcher supports up to 8 named slots, but a frame with
  3 non-time slots (`Have`: subject, object, in, time) cannot pass the emitter.
  `truth_engine.c` also maps argument index 2 to `ProvTime`, not `ProvArg3`.
- **G5 — Time matching has no token for mined time IDs.** `emit_tl` mints `T00`
  for `december` and writes `ProvTime(P, T00)`. `truth_atom_match` compares the
  claim time token (`december`) with `T01`; it finds equality only through
  `MentionText(T-id, token)` or `SameAs`. The emitter emits `MentionText` for
  entity args only, never for time values. A month/date claim therefore declines
  `time conflict` even when the evidence is dated.
- **G6 — Claim time tokens and evidence times have different syntax needs.**
  `parse_atom_time` uses `normalize_atom_constant`, which rejects ISO dates
  (hyphens) and accepts single tokens such as `past` or `december`. The C parser
  also accepts only one token. Evidence sentences may state ISO dates; claims
  today use tense words or `december`.
- **G7 — Modifiers on evidence records are metadata only.** Template ATOMS
  accepts a `MODS` field and keeps it in a comment; `emit_tl` emits no fact for
  it. The claim matcher needs a separate modifier fact (`Pred` or
  `Pred__slot` with arg1 = value). An evidence atom record cannot yet satisfy a
  claim modifier.
- **G8 — HalluMix is not atom-ready, and converting it now would break it.**
  Its 12 claims use fused relation names (`PopularWith`, `FatherOf`,
  `BestTraveled`, ...). The lexicon has only 16 predicate frames (WORK, STUDY,
  BORN, ACTRESS, ACTOR, ARTIST, DANCER, TOTAL, HAVE, SELL, NOMINATE, COMPETE,
  FILM, CHILD, MINUTE, READ); none of the 12 HalluMix predicate words has a
  frame. Converting the baseline manifest to atom claims now would decline
  `unknown word` for all 12 and destroy the 91.67% baseline.
- **G9 — Validators do not share one atom contract.** `validate_atom_record`
  checks predicate form, arity, slot count, and frame time; it does not check
  frame slot labels, slot order, modifier predicates, or evidence-vs-claim time
  form. `truth_extract_validate` duplicates mapping; FEVER/HalluMix do not call
  it at all.
- **G10 — No temporal identity/mention link in the emitter.** The matcher checks
  entity values through direct equality, `SameAs`, or `MentionText` Dice ≥ 0.85.
  Evidence records whose raw arg is the source surface (`Steve Ditko`) get
  `MentionText(E.., steve_ditko)` through `mangle_text`, so a claim constant
  `steve_ditko` matches. Records using a short form (`ditko`) do not.

These gaps mean a key rename alone cannot work. The shared validator/mapper and
emitter must change first, for **all** pipelines.

---

## Target contract — evidence atom record

An evidence record in any source artifact may carry:

```json
{
  "pred": "Study",
  "arity": 3,
  "slots": "subject=steve_ditko;at=school",
  "time": "past",
  "mods": "-",
  "sense": "SENSE_STUDY_01",
  "source": "WikipediaPage",
  "neg": false,
  "context": "The source sentence."
}
```

On a record that already has legacy fields (`relation`, `args`, `time`,
`source`, `neg`), the atom fields sit in a nested `"atom": {...}` block so the
legacy record `time` stays the legacy record time. The emitters read the
nested block with `--atom-evidence`; flat atom fields are for atom-only records
(direct CSV/JSON and template `ATOMS`).

- `pred` is one word, not fused CamelCase.
- `arity` matches the lexicon frame (time slot included).
- `slots` are the frame's non-time slots; each value is one word or `-` (absent).
  A repeated slot is coordination (separate records needed to assert two tuples).
- `time` is the source's stated time: a tense word (`past`, `present`,
  `present_perfect`, `future`) or a date/month token from the source sentence.
  Evidence may use an ISO date value internally; it is minted to a `T-id`.
- `mods` is metadata only unless converted to explicit evidence facts (see D7).
- `sense` chooses a lexicon sense when the word has more than one.
- `source`, `neg`, `context` stay as in the existing record format.

The **evidence key** is `atom_key(pred, labels)` = `Pred__slot`, where `slot` is the
first non-core slot label. Fact argument order is the lexicon frame order
(subject first, named slots in frame order, time last when emitted as an arg).
The natural fact carries either N args (time provenance-only) or N+1 args (time as
last arg); the matcher accepts both. `ProvRel`, `ProvArg1`, `ProvArg2`, and
`ProvTime` are emitted by `emit_tl` from the record's relation key and time.

Matching rules stay exactly as in Target 5: predicate, arity, frame fit, named
slot values through equality / `SameAs` / `MentionText` Dice ≥ 0.85, record time
through `ProvTime`, tense claim times accept any record time, date/month claim
times need equality or a `MentionText`/`SameAs` link, modifiers need their own
facts, sense against lexicon only.

---

## Required Layer 3 changes (shared, not per benchmark)

### 1. One shared atom mapper in `truth_ingest.py`

Add a function, for example `map_atom_record(rec)` (name decided in code), used by
every intake:

1. Call `validate_atom_record(rec)`.
2. Check slot labels against the lexicon frame; reject unknown labels, missing
   required non-time slots, and wrong order (or reorder to frame order — choose
   one and document it; frame-order validation is stricter and preferred).
3. Build `rel_raw = pred_norm`, `mod_raw = first non-core slot label`,
   `args = frame-ordered slot values`, `time = time_norm`, plus `source`, `neg`,
   `context`.
4. Set `time_prov_only` by one stated rule (recommended: time as an argument
   when it is a real frame slot; provenance-only when it only dates the record).
5. Return the emitter-shaped record; `validate_records` must accept this record
   without re-checking an empty legacy `args`.

### 2. Validator updates

- `truth_ingest.validate_atom_record`
  - check each non-time slot label exists in the lexicon frame;
  - check slot order matches the frame (or the mapper reorders; the validator
    reports which);
  - reject evidence atom records with `-` in a required frame slot, and define
    the optional-slot rule separately (claim-side, Phase 2);
  - check modifier predicates are one word and their slot labels are valid;
  - accept one-token tense/month/date claims; accept ISO date values where the
    field means an evidence record time (G6);
  - keep fused-name, arity, TIME-frame, and sense checks.
- `truth_ingest.load_csv` / `load_json`
  - accept atom-only rows (no `relation`/`arg1` required when `pred`/`slots`
    present); keep legacy rows unchanged;
  - reject a row that mixes atom and legacy fields ambiguously.
- `truth_ingest.validate_records`
  - run `map_atom_record` for atom records before legacy checks;
  - gate more than 2 non-time args with a named error
    (`atom evidence arity > 2 not yet producible`) until D6 resolves G4;
  - do not double-validate atom records.
- `truth_extract_validate.py`
  - replace inline ATOMS mapping with the shared mapper;
  - reuse the shared slot/frame/order/time checks;
  - keep SENSES validation and legacy CLAIMS path unchanged.
- `truth_fever.py emit`
  - accept optional atom fields on each evidence record;
  - map through the shared mapper;
  - add `--kb-dir` and `--manifest-out` (HalluMix already has these) so the
    converted corpus goes to a separate target;
  - keep default output and all existing legacy behavior byte-identical.
- `truth_hallumix.py emit`
  - accept the same atom fields and use the same mapper; keep legacy output
    byte-identical when no atom fields are present.
- `emit_tl`
  - emit `MentionText(T-id, <mangled time value>)` for each minted time so
    month/date claim tokens can match through the existing atom rule (G5/G10);
  - decide whether to emit `ProvArg3+` and update the C detectors (D6), or keep
    the 2-non-time-arg gate;
  - existing declaration/time/namespace behavior stays unchanged.
- C side (`truth_engine.c` / `truth_verify.c`)
  - no matcher change is required for 1–2 non-time slots; the time
    `MentionText` fix lives in Layer 3 emission;
  - if D6 chooses full high-arity support, extend `atom_find_record_time` to
    check every fact arg against its provenance arg, and add `ProvArg3+`
    conventions without colliding with `ProvTime`;
  - if claim date tokens with hyphens are needed, extend the C atom time token
    check; today's 12 claims need only tense words and `december`.
- Tests: extend `tools/test_atom_inputs.py` for atom JSON/CSV, frame-order
  rejection, slot-label validation, evidence time forms, time `MentionText`,
  and the high-arity gate. Run existing engine tests only if C changes.

### 3. Conversion rules (evidence side)

- **C1 — Evidence only.** Never copy a claim tuple into the KB. No fact the
  evidence sentence does not assert.
- **C2 — Change the source artifact, not KB text.** Put atom fields on the
  evidence record in `extracted_claims.json` (or CSV/JSON/template); regenerate.
- **C3 — Provenance is emitted, not renamed.** `emit_tl` derives `ProvRel` from
  the record's relation key and `ProvTime` from its time.
- **C4 — Generate to a separate target.** FEVER writes `kb_words/` and
  `manifest_words_kb.tsv`; legacy `kb/` and receipts stay untouched. HalluMix
  baseline `kb/` and `manifest.tsv` stay untouched; an atom corpus, if any, uses
  a separate target.
- **C5 — Identity links only when the evidence names the same entity.** Prefer
  the source sentence's own name so `MentionText` matches. Add `SameAs` or an
  extra `MentionText` only when the evidence equates two names. Do not lower the
  0.85 threshold.
- **C6 — Time from the source only.** A tense word may be used only when the
  source sentence's grammar states that tense (this is already the Target 4
  ATOMS rule). A date/month value only when the source states it. If neither is
  stated, omit `time`; the claim declines `time absent` honestly. Do not mint a
  date that the sentence does not state.
- **C7 — One atom per fact.** Coordination is not collapsed into one row.
- **C8 — Modifiers are explicit facts.** A claim modifier needs its own evidence
  record (`Pred` or `Pred__slot`); an evidence atom's `mods` field is not silently
  treated as an asserted fact unless D7 chooses expansion.
- **C9 — High arity stays gated.** Records with more than 2 non-time slot values
  are rejected with a named error until D6 is decided and implemented.

---

## HalluMix plan (no baseline regression)

The HalluMix adapter already accepts `--kb-dir` and `--manifest`. Its 12-claim
baseline is legacy and must stay at 11/12. The changes are:

1. Accept atom fields on HalluMix evidence records through the shared mapper
   (Phase 0/1), with no behavior change when atom fields are absent.
2. Do **not** convert `evals/truth/hallumix/manifest.tsv` to atom rows now. The
   lexicon has no frames for its predicate words, and most queries are fused
   names that the atom contract rejects by design.
3. A future HalluMix atom corpus is not yet producible. Its prerequisites are:
   general lexicon frames for the predicate lemmas (word analysis, not tuned to
   labels), claim atom annotations with non-fused predicates and slots, and a
   stated time policy (its evidence has no dates). Record this as a named limit,
   not a benchmark change.
4. Re-run the existing HalluMix baseline after Phase 0/1 to prove the emitter
   changes are byte-identical for legacy records.

---

## General-purpose ingestion plan

- **Direct ingestion (Pipeline 2):** allow CSV/JSON atom evidence records and
  emit atom keys through the shared mapper. Keep legacy `relation,arg1,...` rows
  and all existing flags. Document the atom JSON/CSV shape in
  `docs/TruthEngine_Pipelines.md` Pipeline 2 and the tool docstring.
- **Template ingestion (Pipeline 3):** the `ATOMS` section already is the
  free-text evidence validator path. Replace its inline mapping with the shared
  mapper so free-text KBs get frame order, slot checks, time `MentionText`, and
  the same high-arity gate as FEVER/HalluMix. Legacy `CLAIMS` templates stay
  accepted.
- **Cross-document (Pipeline 6):** inherits the shared mapper through namespaced
  regeneration; no separate atom logic.
- **Docs:** update the Pipeline 2/3/4/5 sections and the known limitation that
  says the legacy emitter accepts at most two non-time slot values, so the gap
  is named as a gate with a path (or closed by D6).

---

## FEVER per-claim conversion table

Atom column values are from `evals/truth/fever/manifest_words.tsv`.

| Claim | Atom (pred; slots; time; mods) | Target key(s) | Legacy evidence facts in `kb/` | Convertible by key rename? | Remaining blockers |
|---|---|---|---|---|---|
| 22195 | `Work`; subject=snoop_dogg;with=jewell; past | `Work__with` | none (Mention only) | no fact | Evidence has no `Work` fact; needs re-extraction. |
| 179029 | `Study`; subject=steve_ditko;at=school; past | `Study__at` | `Studied__under(E00,E01)`, `Studied__at_school(E00,E02)` | `Studied__at_school` → `Study__at(E00,E02)` | Need record time from source tense (C6); evidence args must use the source name (`steve_ditko`, `school`), else an identity link (C5). |
| 90589 | `Born`; subject=francis_i;in=-; time=december | `Born__in` | `Born__on(E00,E01,T00)` | key maps, but matcher declines `slot absent` first because `in=-` | Claim-side gap (optional slot). Also `E01` has no `MentionText`; no time token link for `december` until G5 fix; `in=-` needs Phase 2. |
| 54164 | `Actress`; subject=janet_leigh; past | `Actress` | `IsActress(E00)` | `IsActress` → `Actress(E00)` | Need record time from source tense (C6); `janet_leigh` matches `E00`. |
| 53320 | `Actor`; subject=sean_penn; present; mods `Film@subject=sean_penn` | `Actor`, `Film` | `Known__for`, `WonAcademyAward`, `Acted__in` | no fact for `Actor` or `Film` | Needs re-extraction of `Actor(E00)` and `Film(E00)`. |
| 212317 | `Artist`; subject=mary_kate_olsen;subject=ashley_olsen; present; mods `Child` x2, `Former@time` | `Artist`, `Child` | `AreFormerActresses(E00,E01)`, `AreFashionDesigners(E00,E01)` | partial rename possible, but one row is one tuple | Coordination (Phase 2); no `Child` fact; record time mapping. |
| 43608 | `Dancer`; subject=magic_johnson; past; mods `TAP_DANCER@subject=magic_johnson` | `Dancer`, `TAP_DANCER` | none (Mention only) | no fact | Needs re-extraction of `Dancer` and `TAP_DANCER`; no record time. |
| 100038 | `Total`; subject=ripon_student_number;at=840; past; mods `Around@at=840`, `Student@subject`, `Possessive@subject` | `Total__at`, `Around`, `Student`, `Possessive` | none (Mention only) | no fact | Needs re-extraction of `Total` plus 3 modifier facts; KB holds `ripon_college` and `around_840`, not the claim constants `ripon_student_number` and `840`. |
| 72578 | `Have`; subject=greek_language;object=speaker;in=albania; present | `Have__in` | `Section(E00,E01)` | `Section` is not the claim predicate | No `Have` fact; **3 non-time slots hit the C9 high-arity gate (not yet producible until D6)**; `speaker` entity absent. |
| 55444 | `Sell`; subject=topman;object=clothing; present | `Sell` | `Specialises__in`, `IsRetailer`, `Owned__by`, `Purchased__by` | no fact | No `Sell` fact; the source says "specialises in men's clothing", not sells; object `clothing` is `E05`, not `E01`. Needs re-extraction or stays UNKNOWN. |
| 119875 | `Nominate`; subject=liam_neeson;for=golden_globe_award; present_perfect | `Nominate__for` | `Starred__in(E00,E01,T00)` | `Starred__in` is not the claim predicate | No `Nominate` fact; `E01` is `unknown`, not `golden_globe_award` (`E02`). Needs re-extraction. |
| 32958 | `Compete`; subject=new_york_knicks;in=eastern_conference; present | `Compete__in` | `Competes__in(E00,E01)`, `Member__of(E00,E02)` | `Competes__in` → `Compete__in(E00,E01)` | Need record time from source tense (C6); subject `new_york_knicks` vs fact arg `E00` (`knicks`): use the source name or add an identity link (C5). `eastern_conference` matches `E01`. |

### Summary of the table

- **4 of 12** claims have a legacy evidence fact that maps by key:
  179029, 54164, 32958, 90589.
- **8 of 12** claims have **no** evidence fact for the claim predicate:
  22195, 53320, 212317, 43608, 100038, 72578, 55444, 119875. They need evidence
  re-extraction. 72578 also needs the high-arity decision.
- **0 of 12** will match with key rename alone. The 4 candidates also need a
  record time, and 179029/32958 need the source entity name (or an identity link).
- **1 of the 4** (90589) is blocked on the claim side first (`in=-`), and its
  `december` time needs the time `MentionText` fix.

---

## Work phases

### Phase 0 — Shared atom contract and validators (all pipelines)

Implement the shared mapper and validator changes above in `truth_ingest.py`,
`truth_extract_validate.py`, `truth_fever.py`, and `truth_hallumix.py`; add the
time `MentionText` emission; add the high-arity named gate; extend
`tools/test_atom_inputs.py`. No benchmark KB changes in this phase. Prove legacy
regeneration is byte-identical (FEVER `kb/`, HalluMix `kb/`, template example).

### Phase 1 — FEVER atom evidence through the emitter (4 candidates)

1. Put atom fields on the evidence records in
   `evals/truth/fever/extracted_claims.json` for 54164, 179029, 32958 (and 90589
   after Phase 2) using the values the evidence sentences state (C1, C5, C6).
2. Add `--kb-dir` and `--manifest-out` to `truth_fever.py emit` if Phase 0 did
   not already add them.
3. Regenerate to `evals/truth/fever/kb_words/` and
   `evals/truth/fever/manifest_words_kb.tsv`; two runs must give identical bytes.
   Keep `kb/` and `manifest_words.tsv` untouched.
4. Record times come only from stated tense/date (C6). If the source sentence
   states only a tense, the tense token is the record time under the Target 4
   rule; if no time is stated, decline `time absent`.

### Phase 2 — Claim-side prerequisites (separate from evidence)

1. **90589 absent optional slot (`in=-`).** Decide: (a) treat `-` as unconstrained
   and match a fact with one fewer arg; (b) define a `Born` frame without `in`;
   or (c) mark not yet producible. Nothing on the evidence side can fix this.
2. **212317 coordination.** One manifest row holds one tuple. Split the claim
   into two rows with a shared claim id, or add repeated-slot handling.

### Phase 3 — FEVER evidence re-extraction (8 claims)

Use the Target 4 atom contract on the same evidence sentences in
`subset_evidence.json` / DocText, add atom records to `extracted_claims.json`,
and re-emit. Emit only facts the sentence states. Until this phase exists, these
8 claims stay `predicate absent` UNKNOWN; 72578 additionally stays behind the
high-arity gate.

### Phase 4 — Measure and record

1. Run `bin_truth_verify.exe evals/truth/fever/manifest_words_kb.tsv
   evals/truth/fever/verify_results_words_kb.csv
   evals/truth/fever/verify_summary_words_kb.txt`.
2. Report, for the 12 converted rows only: verdict and basis before vs after,
   decline-reason counts before vs after, and overall accuracy with Wilson CI.
   Keep legacy (23/60) and word (22/60) receipts unchanged.
3. Re-run the legacy HalluMix and FEVER receipts to prove no regression from
   Phase 0/1 emitter changes.
4. Record the measured result, including every row that still declines and why.
   No improvement claim without the number.

### Phase 5 — General ingestion and HalluMix support

- Exercise direct CSV/JSON atom records and template ATOMS through the shared
  mapper on a small fixture; verify the emitted KB parses and the atom matcher
  reads it.
- Run the HalluMix baseline unchanged; confirm atom support exists in the emitter
  and that the baseline manifest stays legacy. Record the future HalluMix atom
  corpus as not yet producible (lexicon frames + claim atoms + time policy).
- Update `docs/TruthEngine_Pipelines.md` (Pipelines 2–5), the tool docstrings,
  and `tools/AGENTS.md` contract text to match the shared contract.

### Acceptance

- One shared mapper/validator path is used by FEVER, HalluMix, direct ingestion,
  and template ATOMS; legacy records emit byte-identical output when no atom
  fields are present.
- Converted evidence KBs come from `truth_fever.py emit` on
  `extracted_claims.json` (two runs identical); no claim tuple is added to a KB;
  no `.tl` is hand-edited.
- The time `MentionText` fix lets a month/date claim match a dated fact through
  the documented atom rule; the high-arity gate returns a named error.
- Measured results and named declines exist for every converted row; legacy and
  word receipts are unchanged; HalluMix baseline stays 11/12.
- `python -m py_compile` on the edited tools, `python tools/test_atom_inputs.py`
  (extended tests), `python tools/doc_check.py`. Engine tests only if C changes.

---

## Expected ceiling (not a claim of improvement)

With Phase 1 only and an honest C6 time rule (tense token only when the source
sentence states it), at most 3 of the 12 rows can decide: 179029, 54164, 32958.
Outcomes also depend on the time `MentionText` fix, the source entity name (C5),
and whether the source states a time. 90589 stays declined until Phase 2. The
other 8 stay `predicate absent` until Phase 3; 72578 also needs D6. Do not report
a number until Phase 4 measures it.

---

## Open decisions

1. **Tense time.** Adopt the Target 4 ATOMS rule for evidence: use the source
   sentence's grammatical tense as the record time token (`past`/`present`/...)
   only when the sentence states it; otherwise omit time and decline. No invented
   dates. Recommendation: adopt this rule; it is already the template contract.
2. **Identity links.** Prefer the source sentence's own name (`Steve Ditko`)
   over adding links; use `SameAs` only when the evidence equates two names.
   Do not add a second `MentionText` unless the source uses that name.
3. **Output location.** New `kb_words/` and `manifest_words_kb.tsv` for FEVER;
   HalluMix baseline untouched. Recommended.
4. **Scope of Phase 3.** Re-extract only the 8 converted-claim KBs now, or wait
   for a full 60-claim word re-extraction? Recommendation: the 8 now.
5. **HalluMix lexicon.** Extend the lexicon with general frames for HalluMix
   predicate words before any HalluMix atom corpus. Do not tune to labels.
6. **High arity.** Either add `ProvArg3+`/C-detector support for 3+ non-time
   slots (affects `Have`/72578) or keep the named gate. Recommendation: keep the
   gate now; extend later as its own target.
7. **Modifier emission.** Either require explicit evidence records for modifier
   facts (C8) or have the shared mapper expand a record's `mods` into separate
   asserted facts. Recommendation: explicit records now; expansion needs a clear
   provenance rule.
8. **Date claim tokens.** Allow only one-token time claims now (`past`,
   `december`), and add ISO/date claim tokens (and C parsing) only when a claim
   needs them.

---

## Limits

- Evidence conversion cannot raise the ceiling above what the evidence facts
  assert. 8 of the 12 FEVER claims have no fact for the claim predicate.
- The FEVER evidence KBs now cover all 60 claims: 9 of the remaining 48 have
  source-stated atom facts; 39 have none in attached evidence (22 empty pools,
  17 no stated claim fact, 104152 also C9-gated).
- The HalluMix atom corpus is a separate target (`kb_atoms/`); the legacy
  baseline stays 11/12 and its records stay legacy.
- The HalluMix atom corpus emits no DocText without `hallumix.parquet`, so the
  grounding detector declines for every claim.
- High-arity atom evidence (3+ non-time slots) is gated until D6.
- No gold-label tuning: the table uses the Target 1 atom sample and existing KB
  facts only.
- Record time and identity links are new assertions in the KB unless they come
  from the source text; each must stay traceable to its source sentence.
