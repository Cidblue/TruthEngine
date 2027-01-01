# Target 13 — Relation + modifier schema restructure (2027-01-01)

**Program:** `archive/programs/program_sonnet_critique_20261214.md`, Target 13.
**Outpoint case:** OC-ORG-30 (multi-word relation names brittle) — RESOLVED.
**Status:** COMPLETE.

## What changed

Extraction records now carry a single-word `relation` and an optional
separate `modifier` (preposition or role phrase):

```json
{
  "query": { "relation": "Born", "modifier": "in", "args": ["Ditko", "NYC"],
             "functional": false, "neg": false },
  "evidence": [{ "relation": "Born", "modifier": "in",
                 "args": ["Ditko", "NYC"], "time": null,
                 "source": "Steve_Ditko", "neg": false }]
}
```

| Area | File | Change |
|------|------|--------|
| Shared schema | `tools/truth_ingest.py` | `resolve_pair`, `split_relation`, `modifier_atom`, `relation_key`; `validate_records` resolves the pair and sets `rec["rel"]` to the canonical key; `load_json` / `load_csv` read `modifier` |
| FEVER emit | `tools/truth_fever.py` | query/evidence accept `modifier`; manifest header is named and carries `rel` + `modifier`; contradiction miner compares canonical pair keys |
| HalluMix emit | `tools/truth_hallumix.py` | same query/evidence handling and named manifest columns (`rel` + `modifier`) |
| Template contract | `tools/truth_extract_template.py`, `tools/truth_extract_validate.py` | CLAIMS accepts an optional 10th `modifier` field after `time_prov_only`; instructions show the new schema |
| Verify | `src/truth_verify.c` | manifest column map read from the header (`modifier` optional); canonical pair key `rel_pair_key(rel, modifier)`; structural matching, claim participant, bridging and per-KB attribution match on the pair key; E2 fallback splits keys, rejects non-equal modifiers, then runs similarity/synonymy on the base relation only |
| Data | `evals/truth/fever/kb/*.tl`, `evals/truth/fever/manifest.tsv`, `verify_results.csv`, `verify_summary.txt` | FEVER re-emitted and re-verified under the new schema |

## Rules

- **Canonical predicate key:** `base + "__" + modifier_atom`, where
  `modifier_atom` is lowercase with non-alphanumeric runs turned into `_`
  (`Born` + `in` → `Born__in`; `Born` + `in month` → `Born__in_month`).
  The same rule exists in Python (`relation_key`) and C (`rel_pair_key`).
- **Legacy decomposition (aliases):** a record with no `modifier` field has
  its relation split at the first CamelCase token that is a known
  preposition (not the first token): `BornIn` → `Born` / `in`, `BornAt` →
  `Born` / `at`, `CompetesInConference` → `Competes` / `in conference`,
  `StudiedAtSchool` → `Studied` / `at school`, `BornInMonth` → `Born` /
  `in month`. A name with no such token (`IsFilm`, `AreFormerActresses`)
  stays unchanged as its own base relation. `About` (preposition first
  token) stays unchanged.
- **Matching:** verify matches a claim to KB facts only when the base
  relation AND the modifier agree. A pair with a different modifier never
  matches, structurally or through the E2 fallback.
- **Synonymy:** E2 similarity and learned synonymy operate on the base
  relation only, after a structural modifier equality gate. Modifier
  synonym groups are NOT implemented; the gate is exact-match on the
  normalized modifier atom.
- **Manifest compatibility:** new manifests use a named header
  (`claim_id, kb_path, rel, modifier, arg1, arg2, functional, neg, gold,
  claim_text` for FEVER; no `claim_text` for HalluMix). Legacy manifests
  without a `modifier` column (for example the static HalluMix
  `manifest.tsv` and its KBs) use the historical column positions and read
  `modifier` as empty, so their fused relation names act as aliases and
  their results are unchanged.
- **Data left unchanged:** `evals/truth/fever/extracted_claims.json` keeps
  its legacy fused names (decomposed at emit, so the Target 10 baseline
  freeze hash does not drift). Static HalluMix KBs keep fused names as
  aliases.

## Acceptance checks (run 2027-01-01)

1. **Mapping:** `BornIn` → `relation="Born"`, `modifier="in"`;
   `BornAt` → `relation="Born"`, `modifier="at"` (checked in Python and in
   the template validator).
2. **Fixture KB + verify (`Born__in` and `Born__at` facts):** claim
   `Born`+`in` on the NYC object → SUPPORTS (structural support); claim
   `Born`+`at` on the NYC object → UNKNOWN (no cross-modifier match, no
   fallback flip; best candidate reported as `Born__at` with sim 1.0 and
   object mismatch, neutral). Both rows behave as designed.
3. **Template path:** a filled template with `Born | ... | - | - | in`
   and legacy `BornAt | ...` yields records keyed `Born__in` and
   `Born__at`.
4. **FEVER re-emitted and re-verified:** 23/60 (38.33%) — the same accuracy
   as the pre-change receipt, and every one of the 60 claim verdicts is
   identical. Three UNKNOWN claims' best-candidate scores dropped to 0
   because of the new gate (no verdict change):
   - `55444`: query base `Sells` vs candidate `Specialises__in` — modifier
     differs (empty vs `in`), previously lexical sim 0.1250;
   - `183593`: query `Written__by` vs candidate `Produced__by` — modifiers
     equal (`by`), base-only similarity `Written` vs `Produced` is 0,
     previously fused bigram sim 0.1176;
   - `185733`: query `Credited__with_altering` vs candidate `IsDirector` —
     modifier differs, previously lexical sim 0.1600.
5. **HalluMix (legacy 8-column manifest, static KBs):** 11/12 (91.67%) —
   unchanged accuracy (receipt not regenerated; the committed receipt
   predates other unrelated calibration edits).
6. **Engine tests:** `bin_truth_engine_test.exe` → 340 passed, 0 failed.
7. **Docs check:** `python tools/doc_check.py --no-engine` → 0 mismatches.

## Limits and follow-ups

- Modifier synonym groups (e.g. `in` ~ `inside`) are not implemented. The
  modifier gate is exact structural equality after normalization.
- The learned synonymy data is still keyed on old fused relation names;
  base-only synonymy (`Worked` vs `Collaborated`) may miss pairs the fused
  names caught, as seen on claim `183593`'s candidate score. No verdict
  changed on the dev60 set. Revisit the synonymy data when detectors are
  improved and Target 12's complementary test is re-run.
- No external prompt file exists in the repository. The template
  instructions (`tools/truth_extract_template.py`) are the extraction
  contract and now describe `relation` + optional `modifier`.
- Static HalluMix KBs and `extracted_claims.json` were not rewritten; legacy
  fused names remain valid aliases via emit-time decomposition.
