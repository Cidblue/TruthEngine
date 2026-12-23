# TruthEngine Program — Upgrade from Sophontic Comparison (2026-12-14)

**Date:** 2026-12-14  
**Status:** OPEN — Target 1 complete; Targets 2–4 pending  
**Parent evaluation:** DATA SERIES EVALUATION: Sophontic vs TruthEngine (session chat store `1797193733409_gjtqp`, Dec 13 2026)  
**Outpoint cases captured:** docs/memory/outpoint_exemplars.md (OC-ORG-19, OC-ORG-20 — corpus now 32 cases)  
**Primary base:** TruthEngine remains the primary base; Sophontic ideas borrowed selectively as upgrades, not merged (implementation-incompatible at code layer)

**Policy:** Nothing in this program may violate the Layer 1/2/3 dependency rule (design doc §2) or any DOX contract. All outpoint cases are captured per Skill 20 into docs/memory/outpoint_exemplars.md. First target must be production (DS 43). Sophontic code is referenced for algorithmic ideas only — no Sophontic source is copied into TruthEngine to avoid patent-encumbered code (BSD 3-Clause + Explicit Patent Reservation).

---

## Basis (from the evaluation SITUATION)

TruthEngine is a deployable truth-auditing system: build green, engine tests 340/340, FEVER 58/60, HalluMix 11/12, clean corpus 0 FP. However two outpoints were identified:

1. **OC-ORG-19 — No end-to-end hash chain for TruthEngine (KB → findings → verdict).** Sophontic's `demo/evaluation/verify.py` provides zero-dependency full hash-chain verification; TruthEngine has no equivalent. Addressed by Target 1.

2. **OC-ORG-20 — HalluMix convention declarations absent.** Zero SourceRank/RelReq/Target/ExpectedWindow/SlotClass in any of the 12 HalluMix KB files; 7 detectors decline honestly. Addressed by Target 2.

Two further upgrades were recommended by the evaluation (not yet outpoints, but valuable):
- Negative control backends (random/heuristic) for a chance-level floor (Target 3).
- Constructive impostor separation for all 14 outpoint detectors (Target 4, deferrable).

---

## Targets

### Target 1 — End-to-end SHA-256 verification script — PRODUCTION — COMPLETE

- [x] Create `tools/truth_verify_chain.py` — hash-chains manifest → .tl KBs → verify_results.csv → verify_summary.txt
- [x] Zero external dependencies (stdlib only: hashlib, csv, json, argparse, pathlib, collections)
- [x] Layer binding: every .tl KB listed in manifest exists and is hashed; every claim_id in results has a KB; summary counts match results rows
- [x] chain_root = SHA-256 over sorted layer digests; byte-identical output on re-run
- [x] Verified against FEVER: 60 KBs, 60 results, 58 correct — CHAIN OK, root=sha256-chain:fa58d892…
- [x] Verified against HalluMix: 12 KBs, 12 results, 11 correct — CHAIN OK, root=sha256-chain:dd0fd010…
- **Acceptance:** Running `python tools/truth_verify_chain.py <manifest.tsv> --results-dir <dir>` exits 0 with a stable chain_root; re-running produces byte-identical output. (Ideal Scene: end-to-end hash chain KB → findings → verdict)

---

### Target 2 — Convention declarations auto-generation in pipeline — PRODUCTION — COMPLETE

- [x] Added `auto_generate_declarations()` to `tools/truth_ingest.py` (shared emitter) — generates SourceRank/RelReq/Target/SlotClass defaults from ingested data when `--declarations` is not provided
- [x] Updated `tools/truth_fever.py emit` to auto-generate declarations when `--declarations` is not provided (explicit `--declarations` overrides for same (relation, args))
- [x] Updated `tools/truth_hallumix.py emit` to auto-generate declarations when `--declarations` is not provided (explicit `--declarations` overrides for same (relation, args))
- [x] Verified end-to-end: `python tools/truth_ingest.py test_sample.csv test_output.tl` produced 19 declarations from 5 claims / 3 sources (SourceRank×3, RelReq×4, Target×4, SlotClass×8)
- [x] Re-verified HalluMix: accuracy preserved at 11/12, pluspoint coverage 2/14 → 4/14
- [x] Explicit `--declarations` flag still works and overrides auto-generated defaults
- **Root cause fixed:** Any new corpus ingested through Pipeline 2 (CSV/JSON), Pipeline 4 (FEVER), or Pipeline 5 (HalluMix) now carries convention declarations out of the box — detectors fire instead of declining honestly.
- **Acceptance:** Pipeline auto-generates SourceRank/RelReq/Target/SlotClass from data; explicit `--declarations` override works; existing corpora unaffected.

---

### Target 3 — Negative control backends — PRODUCTION

- [ ] Add `--negative-control` flag to `bin_truth_verify.exe` (or a separate tool) that runs the same audit with randomized/shuffled data
- [ ] Report a baseline accuracy floor demonstrably below TruthEngine's actual accuracy
- [ ] Zero external dependencies; results logged to verify_results.csv with a control marker
- **Acceptance:** Negative control accuracy < TruthEngine accuracy on the same corpus; provides a chance-level floor for interpreting results

---

### Target 4 — Constructive impostor separation — DEFERRABLE

- [ ] For each outpoint detector #1–#14, exhibit an explicit impostor configuration that passes all other detectors but is refuted when the target detector is restored
- [ ] Document each impostor in `docs/` (modeled on Sophontic's `cells.py` 55-obligation approach, but independently derived)
- **Acceptance:** All 14 detectors have a documented impostor proving non-redundancy (deferrable — adds formal rigor, not required for deployability)

---

## DS 31 Four Final Targets

1. **Verify from personal inspection** that every Program target has been fully done without omission, alteration, falsehood, or exaggerated reports.
2. **Look at current statistics** and the SITUATION — see if Situation B (no hash chain, HalluMix emission backlog) is no longer a threat.
3. **Look again at the IDEAL SCENE** — see if it has been more closely approached or attained.
4. **(A)** If not: gather new data, investigate further, re-evaluate. **(B)** If yes: assign commendations.

---

## Verification (Skill 8)

- Build verified green: all 4 binaries compile; engine tests 340/340; sem_synonymy 0 failures.
- `tools/truth_verify_chain.py` verified against FEVER (60 claims) and HalluMix (12 claims) with stable chain_root on re-run.
- Each target has an explicit acceptance criterion checkable against actual artifacts on disk.
- Outpoint case count: 32 (was 30 before this program; OC-ORG-19 and OC-ORG-20 added).

---

## Revision History

| Date | Change |
|------|--------|
| 2026-12-14 | Created — 4 targets derived from Sophontic vs TruthEngine evaluation; Target 1 complete (truth_verify_chain.py), Targets 2–4 pending |

---

**End of program.**