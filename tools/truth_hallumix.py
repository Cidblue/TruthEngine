#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""
truth_hallumix.py — TruthEngine Target D: HalluMix external benchmark adapter.

HalluMix (Quotient AI, 2025, arXiv:2505.00506) is a task-agnostic, multi-domain
hallucination detection benchmark: 6,500 examples where each item pairs a list
of SHUFFLED document chunks (with random distractors from unrelated sources) with
a response/answer, and a binary hallucination_label. Faithful = the answer is
supported by the documents; hallucinated = it is not (contradicted or absent).

This adapter mirrors tools/truth_fever.py but for HalluMix's binary task:

  1. download — fetch hallumix.parquet from HuggingFace.
  2. sample   — (optional) pick a seeded balanced subset -> hallumix_subset.jsonl.
  3. emit     — extracted_claims.json -> per-claim .tl KBs + binary manifest
                 for src/truth_verify.c (--binary auto-detected from gold 0/1).

The extraction front end (decision D4) is the LLM step: it reads each example's
documents + answer and writes extracted_claims.json with structured facts.
This adapter's emit converts that structured JSON into the same .tl corpus
format as truth_ingest.py (reusing the shared emitter).

Usage (from the project root):
    python tools/truth_hallumix.py download
    python tools/truth_hallumix.py sample --n 10 --seed 42
    python tools/truth_hallumix.py emit [--extracted <path>] [--kb-dir <dir>]

Stdlib only. Run from the project root (paths relative to CWD).
"""

import argparse
import csv
import json
import os
import random
import re
import sys

# Reuse the shared .tl emitter + ID mounter from truth_ingest.py (same package).
from truth_ingest import (
    emit_tl, mint_ids, normalize_relation, validate_records,
    validate_atom_record,
    load_declarations, resolve_declarations, auto_generate_declarations,
)
from truth_ingest import relation_key, resolve_pair

HALLUMIX_DIR = os.path.join("evals", "truth", "hallumix")
HALLUMIX_PARQUET = os.path.join(HALLUMIX_DIR, "hallumix.parquet")
PARQUET_URL = ("https://huggingface.co/datasets/quotientai/HalluMix/"
               "resolve/main/hallumix.parquet")
SUBSET_PATH = os.path.join(HALLUMIX_DIR, "hallumix_subset.jsonl")
EXTRACTED_DEFAULT = os.path.join(HALLUMIX_DIR, "extracted_claims.json")
KB_DIR_DEFAULT = os.path.join(HALLUMIX_DIR, "kb")
MANIFEST_DEFAULT = os.path.join(HALLUMIX_DIR, "manifest.tsv")
KB_DIR_ATOMS = os.path.join(HALLUMIX_DIR, "kb_atoms")
MANIFEST_ATOMS = os.path.join(HALLUMIX_DIR, "manifest_atoms.tsv")
CLAIMS_ATOMS = os.path.join(HALLUMIX_DIR, "claims_atoms.json")
ATOMS_HEADER = ("claim_id\tkb_path\trel\tmodifier\targ1\targ2\tfunctional"
                "\tneg\tgold\tpred\tarity\tslots\ttime\tmods\tsense"
                "\tconversion\n")

LABELS = ("0", "1")  # 0 = faithful/supported, 1 = hallucinated


# ------------------------------------------------------------------ #
# download
# ------------------------------------------------------------------ #

def cmd_download(args):
    os.makedirs(HALLUMIX_DIR, exist_ok=True)
    if os.path.exists(HALLUMIX_PARQUET):
        print(f"already downloaded: {HALLUMIX_PARQUET} ({os.path.getsize(HALLUMIX_PARQUET)} bytes)")
        return 0
    import urllib.request
    req = urllib.request.Request(PARQUET_URL, headers={"User-Agent": "HoloVecSumMem/1.0"})
    with urllib.request.urlopen(req) as resp, open(HALLUMIX_PARQUET, "wb") as f:
        total = int(resp.headers.get("Content-Length", 0))
        printed = 0
        while True:
            chunk = resp.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)
            printed += len(chunk)
            if total and printed // (10 << 20) != (printed - len(chunk)) // (10 << 20):
                print(f"  {printed} bytes ({100*printed/total:.0f}%)", flush=True)
    print(f"downloaded {HALLUMIX_PARQUET} ({os.path.getsize(HALLUMIX_PARQUET)} bytes)")
    return 0


# ------------------------------------------------------------------ #
# sample — pick a balanced subset (requires pyarrow)
# ------------------------------------------------------------------ #

def cmd_sample(args):
    try:
        import pyarrow.parquet as pq
    except ImportError:
        print("ERROR: pyarrow is required for sampling. Install with: pip install pyarrow", file=sys.stderr)
        return 1
    table = pq.read_table(HALLUMIX_PARQUET)
    n = table.num_rows
    by_label = {0: [], 1: []}
    for i in range(n):
        label = table["hallucination_label"][i].as_py()
        by_label[1 if label else 0].append(i)
    rng = random.Random(args.seed)
    picked = []
    for lab in (0, 1):
        pool = list(by_label[lab])
        rng.shuffle(pool)
        cnt = min(args.n, len(pool))
        picked.extend(pool[:cnt])
        print(f"label={lab} ({'hallucinated' if lab else 'faithful'}): {len(pool)} available -> took {cnt}")
    rng.shuffle(picked)
    with open(SUBSET_PATH, "w", encoding="utf-8") as f:
        for i in picked:
            row = {c: table[c][i].as_py() for c in table.column_names}
            f.write(json.dumps(row, ensure_ascii=False) + "\n")
    print(f"wrote {len(picked)} examples -> {SUBSET_PATH} (seed={args.seed})")
    return 0


# ------------------------------------------------------------------ #
# emit — extracted claims JSON -> .tl KBs + binary manifest
# ------------------------------------------------------------------ #

def _norm_for_match(s):
    """Normalize text for answer->claim matching: lowercase, collapse
    whitespace, drop punctuation entirely (a claim's trailing period must
    not break substring containment against the fuller answer text)."""
    s = str(s).lower()
    s = "".join(ch if ch.isalnum() or ch.isspace() else " " for ch in s)
    return " ".join(s.split())


def _load_doc_index(parquet_path):
    """Load the HalluMix parquet and index document chunks by answer text.

    Returns a list of (answer_normalized, [doc_text, ...]) pairs. The
    hallucination_label column is NEVER read here (flow contract: gold
    labels are evaluation data only — documents are the world's text).
    Lazy pandas import: only emit needs the parquet.
    """
    import pandas as pd  # lazy: sample uses pyarrow, emit uses pandas
    df = pd.read_parquet(parquet_path)
    index = []
    for _, r in df.iterrows():
        docs_raw = r.get("documents")
        if docs_raw is None:
            docs = []
        else:
            try:
                docs = [str(d) for d in list(docs_raw)]
            except TypeError:
                docs = [str(docs_raw)]
        index.append((_norm_for_match(r.get("answer", "")), docs))
    return index


def _documents_for_claim(claim_text, doc_index):
    """Find the parquet row this claim was extracted from, by answer text.

    Match rule (data content only): the normalized claim text must appear
    in the row's answer or vice versa (the extraction step sometimes
    truncated the answer). Returns the matched document chunks, or [] when
    no unique match exists (the KB then carries no DocText and the grounding
    detector honestly declines for that claim).
    """
    q = _norm_for_match(claim_text)
    if not q or not doc_index:
        return []
    hits = []
    for ans, docs in doc_index:
        if not ans:
            continue
        if q in ans or ans in q:
            hits.append(docs)
    if len(hits) == 1:
        return hits[0]
    if len(hits) > 1:
        print(f"  WARNING: ambiguous document match ({len(hits)} rows) for "
              f"claim text {claim_text[:60]!r} — using first", file=sys.stderr)
        return hits[0]
    print(f"  WARNING: no parquet document match for claim text "
          f"{claim_text[:60]!r} — KB will carry no DocText", file=sys.stderr)
    return []


def cmd_emit(args):
    extracted_path = args.extracted
    kb_dir = args.kb_dir
    manifest_path = args.manifest
    with open(extracted_path, encoding="utf-8") as f:
        data = json.load(f)
    claims = data["claims"]
    os.makedirs(kb_dir, exist_ok=True)

    # Corpus text layer (E3.5 scope f): fetch each claim's document chunks
    # from the parquet (data content only — labels are never read).
    # When the parquet is absent locally, emit still works: no DocText, and
    # the grounding detector declines honestly for every claim.
    if os.path.exists(HALLUMIX_PARQUET):
        doc_index = _load_doc_index(HALLUMIX_PARQUET)
    else:
        print(f"WARNING: {HALLUMIX_PARQUET} not found — emitting without "
              "DocText (grounding declines)", file=sys.stderr)
        doc_index = None

    rows = []
    for c in claims:
        q = c["query"]
        q_rel_raw, q_mod_raw = resolve_pair(q.get("relation"),
                                            q.get("modifier"))
        q_rel, _ = normalize_relation(q_rel_raw)
        q_mod = (re.sub(r"\s+", " ", q_mod_raw.strip().lower())
                 if q_mod_raw else None)
        q_disp = f"{q_rel}[{q_mod}]" if q_mod else q_rel
        q_args = [str(a) for a in q["args"]]
        if not 1 <= len(q_args) <= 2:
            raise SystemExit(f"claim {c['id']}: query must have 1-2 args, got {q_args}")
        functional = bool(q.get("functional", False))
        q_neg = bool(q.get("neg", False))

        doc_texts = _documents_for_claim(c.get("claim", ""), doc_index)

        # Evidence records (the ONLY assertions) + Mention records that
        # force-mint the query's entities even when no evidence mentions them.
        records = []
        atom_evidence = bool(getattr(args, "atom_evidence", False))
        for ev in c.get("evidence", []):
            atom_src = ev.get("atom") if isinstance(ev.get("atom"), dict) \
                else ev
            has_atom = any(atom_src.get(k) not in (None, "")
                           for k in ("pred", "arity", "slots", "mods"))
            if "relation" not in ev:
                if not (atom_evidence and has_atom):
                    continue
                ev_rec = {
                    "line": len(records) + 1,
                    "rel_raw": "",
                    "mod_raw": ev.get("modifier"),
                    "args": [],
                    "time": ev.get("time"),
                    "source": ev.get("source"),
                    "neg": bool(ev.get("neg", False)),
                }
            else:
                ev_rec = {
                    "line": len(records) + 1,
                    "rel_raw": ev["relation"],
                    "mod_raw": ev.get("modifier"),
                    "args": [str(a) for a in ev["args"]],
                    "time": ev.get("time"),
                    "source": ev.get("source"),
                    "neg": bool(ev.get("neg", False)),
                }
            if atom_evidence and has_atom:
                for k in ("pred", "arity", "slots", "time", "mods",
                          "sense", "context"):
                    if k in atom_src:
                        ev_rec[k] = atom_src.get(k)
            records.append(ev_rec)
        for a in q_args:
            records.append({
                "line": len(records) + 1,
                "rel_raw": "Mention",
                "args": [a],
                "time": None,
                "source": None,
                "neg": False,
            })

        rejects = validate_records(records)
        if rejects:
            for rec, err in rejects:
                print(f"REJECT claim {c['id']} line {rec['line']}: "
                      f"{rec['rel_raw']!r} — {err}", file=sys.stderr)
            raise SystemExit(f"claim {c['id']}: {len(rejects)} rejected records")

        times, sources, ent_ids = mint_ids(records)
        header = [f"HalluMix claim {c['id']} (gold: {c['gold']})",
                  f"claim text: {c.get('claim', '(see hallumix.parquet)')}",
                  f"query: {'!' if q_neg else ''}{q_disp}({', '.join(q_args)}) "
                  f"functional={functional}"]
        text = "claim text (HalluMix answer): " + c.get("claim", "")  # noqa
        header[-1] = header[-1]  # keep existing
        # Phase 2 declared conventions — auto-generate defaults from the data
        # so every corpus carries SourceRank/RelReq/Target/SlotClass out of the
        # box; explicit --declarations override for the same (relation, args).
        decl_rows = []
        auto_rows = auto_generate_declarations(records, sources, ent_ids,
                                               namespace=None)
        decl_by_key = {}
        for row in auto_rows:
            key = (row["relation"], tuple(row["args"]))
            decl_by_key[key] = row
        if args.declarations:
            decls = load_declarations(args.declarations)
            src_ids = {name: f"S{i + 1}" for i, name in enumerate(sources)}
            rel_seen = {r["rel"] for r in records if r.get("rel")}
            explicit_rows, _ = resolve_declarations(
                decls, ent_ids, src_ids, {}, rel_seen,
                time_ids={t: f"T{i:02d}" for i, t in enumerate(times)},
            )
            for row in explicit_rows:
                key = (row["relation"], tuple(row["args"]))
                decl_by_key[key] = row  # explicit wins
        decl_rows = list(decl_by_key.values())
        if decl_rows:
            src = args.declarations if args.declarations else "auto-generated"
            header.append(f"declarations: {len(decl_rows)} from {src}")
        text = emit_tl(records, times, sources, header, doc_texts=doc_texts,
                       declarations=decl_rows)

        rules = c.get("rules", [])
        if rules:
            text += "# Domain rules (LLM-extracted general world knowledge)\n"
            for r in rules:
                text += r.strip() + "\n"
            text += "\n"

        # Acquisition floor (design §4.1a ruling, memo §2, Oct 6 2026) —
        # declarations, not assertions: the dataset this KB was acquired
        # from, dated by its published release (HalluMix, arXiv:2505.00506,
        # May 2025; cited in design §4.1a). Presence-only T-id: NOT in any
        # Before chain (order vs the content dates is not asserted).
        # Same-corpus merges (§13) share this floor id → --merge-shared-ids.
        if not text.endswith("\n\n"):
            text += "\n"
        text += ("# Acquisition floor (design 4.1a, memo section 2, Oct 6 2026)\n"
                 "EntityClass(AcqHalluMix, source).\n"
                 "EntityClass(T2025_05, time).\n"
                 "SourceTime(AcqHalluMix, T2025_05).\n\n")

        kb_path = os.path.join(kb_dir, f"claim_{c['id']}.tl")
        with open(kb_path, "w", encoding="utf-8") as f:
            f.write(text)

        # Map query raw args -> minted entity IDs.
        ent = {}
        for rec in records:
            for raw, eid in zip(rec["args"], rec["arg_ids"]):
                ent.setdefault(raw, eid)
        q_ids = [ent[a] for a in q_args]

        rows.append([str(c["id"]), kb_path, q_rel, q_mod or "", q_ids[0],
                     q_ids[1] if len(q_ids) > 1 else "-",
                     "1" if functional else "0",
                     "1" if q_neg else "0", str(c["gold"])])

    with open(manifest_path, "w", encoding="utf-8", newline="") as f:
        # 8-column header (gold column is binary 0/1; truth_verify.c auto-detects
        # binary mode when gold is "0" or "1").
        f.write("claim_id\tkb_path\trel\tmodifier\targ1\targ2\tfunctional\tneg\tgold\n")
        for r in rows:
            f.write("\t".join(r) + "\n")
    print(f"emitted {len(rows)} claim KBs -> {kb_dir}/")
    print(f"manifest -> {manifest_path} (binary gold: 0=faithful, 1=hallucinated)")
    return 0


# ------------------------------------------------------------------ #
# atom manifest (HalluMix atom corpus target)
# ------------------------------------------------------------------ #

def cmd_atoms_manifest(args):
    """Join atom claim annotations onto an emitted binary manifest.

    The base manifest is the 9-column binary manifest from `emit
    --atom-evidence`; each claim row gets the Target 4 atom columns from
    claims_atoms.json. The legacy baseline manifest is not touched.
    """
    with open(args.claims, encoding="utf-8") as f:
        claims = {str(c["claim_id"]): c for c in json.load(f)}
    with open(args.manifest, encoding="utf-8", newline="") as f:
        base_rows = list(csv.DictReader(f, delimiter="\t"))
    out = []
    for base in base_rows:
        cid = str(base["claim_id"])
        item = claims.get(cid)
        if item is None:
            raise SystemExit(f"claim {cid}: no atom claim annotation in "
                             f"{args.claims}")
        atom = dict(item)
        atom["claim_id"] = cid
        errs = validate_atom_record(atom)
        if errs:
            raise SystemExit(f"claim {cid}: atom annotation invalid: {errs[0]}")
        slots = atom["slots_parsed"]
        labels = [lab for lab, _ in slots]
        noncore = [lab for lab in labels if lab not in ("subject", "object", "time")]
        rel = atom["pred_norm"]
        modifier = noncore[0] if noncore else ""
        arg1 = slots[0][1] if slots else "-"
        arg2 = slots[1][1] if len(slots) > 1 else "-"
        slots_s = ";".join(f"{lab}={val}" for lab, val in slots) if slots else "-"
        mods_s = (";".join(f"{p}@{s}={v}" for p, s, v in atom["mods_parsed"])
                  if atom["mods_parsed"] else "-")
        out.append([cid, base.get("kb_path", "-"), rel, modifier, arg1, arg2,
                    base.get("functional", "0"), base.get("neg", "0"),
                    base.get("gold", ""), atom["pred_norm"],
                    str(atom["arity_int"]), slots_s,
                    atom["time_norm"] if atom["time_norm"] is not None else "-",
                    mods_s, str(item.get("sense") or "-"), "converted"])
    with open(args.out, "w", encoding="utf-8", newline="") as f:
        f.write(ATOMS_HEADER)
        for row in out:
            f.write("\t".join(row) + "\n")
    print(f"atom manifest -> {args.out} ({len(out)} rows)")
    return 0


# ------------------------------------------------------------------ #
# CLI
# ------------------------------------------------------------------ #

def main(argv):
    p = argparse.ArgumentParser(description="HalluMix adapter for the TruthEngine")
    sub = p.add_subparsers(dest="cmd", required=True)

    d = sub.add_parser("download", help="fetch hallumix.parquet from HuggingFace")

    s = sub.add_parser("sample", help="seeded balanced subset -> hallumix_subset.jsonl")
    s.add_argument("--n", type=int, default=10, help="examples per label (default 10)")
    s.add_argument("--seed", type=int, default=42)

    e = sub.add_parser("emit", help="extracted_claims.json -> .tl KBs + manifest (binary)")
    e.add_argument("--extracted", default=EXTRACTED_DEFAULT,
                   help="path to extracted_claims.json (default: %(default)s)")
    e.add_argument("--kb-dir", default=KB_DIR_DEFAULT,
                   help="output directory for .tl KBs (default: %(default)s)")
    e.add_argument("--manifest", default=MANIFEST_DEFAULT,
                   help="output manifest path (default: %(default)s)")
    e.add_argument("--declarations", default=None,
                   help="CSV/JSON file of convention declarations")
    e.add_argument("--atom-evidence", action="store_true",
                   help="map atom fields on evidence records through the "
                        "shared atom mapper (default: legacy records only)")

    a = sub.add_parser("atoms-manifest",
                       help="join atom claim annotations onto a binary manifest")
    a.add_argument("--claims", default=CLAIMS_ATOMS,
                   help="atom claim annotations JSON (default: %(default)s)")
    a.add_argument("--manifest", default=MANIFEST_ATOMS,
                   help="base binary manifest to extend (default: %(default)s)")
    a.add_argument("--out", default=MANIFEST_ATOMS,
                   help="output atom manifest (default: %(default)s)")

    args = p.parse_args(argv)
    if args.cmd == "download":
        return cmd_download(args)
    if args.cmd == "sample":
        return cmd_sample(args)
    if args.cmd == "emit":
        return cmd_emit(args)
    if args.cmd == "atoms-manifest":
        return cmd_atoms_manifest(args)
    p.print_help()
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
