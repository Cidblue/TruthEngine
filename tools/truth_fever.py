#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2027-01-01
"""
truth_fever.py — TruthEngine Target D: FEVER external benchmark adapter.

FEVER (fever.ai, NAACL 2018, arXiv:1803.05355) is a large-scale fact-verification
dataset. Each example is a claim labeled SUPPORTS / REFUTES / NOT ENOUGH INFO
against evidence = sets of (Wikipedia page, sentence index) pointers. The
evidence sentence TEXT lives in a separate Wikipedia dump (wiki-pages.zip).

How this adapter fits the TruthEngine pipeline (docs/TruthEngine_Design.md §8):

  1. download  — fetch paper_dev.jsonl (2 MB) and wiki-pages.zip (1.7 GB).
  2. sample    — seeded balanced subset -> subset.jsonl.
  3. resolve   — stream the wiki dump, attach evidence sentence text
                 -> subset_evidence.json.
  4. (LLM step) — an LLM (the extraction front end, decision D4) reads
                 subset_evidence.json and writes extracted_claims.json: per
                 claim, the CLAIM as a query pattern (relation + args) and the
                 EVIDENCE sentences as structured fact records. The claim is
                 NEVER asserted into the KB — it is the query.
  5. emit      — extracted_claims.json -> per-claim .tl KBs (via the shared
                  emitter in truth_ingest.py) + manifest.tsv for the C runner.
                  E3.5 scope c part 2: date tokens mined from the evidence
                  sentence pools are attached as PROVENANCE-level ProvTime
                  rows (sole-date attribution rule: a record sourced to page
                  P is dated only when P's evidence sentences for the claim
                  contain exactly ONE distinct date; ambiguous pools are
                  declined, not guessed).
  6. (C step)  — src/truth_verify.c loads each KB, forward-chains, and issues
                 a three-way structural verdict:
                   SUPPORTS : claim fact derivable from evidence facts
                   REFUTES  : negated claim fact present, OR a functional
                              relation holds (rel, arg1) -> different arg2
                   UNKNOWN  : neither (FEVER's NOT ENOUGH INFO — explicit-
                              negation semantics preserve "unknown")
                 plus the full truth_engine_audit outpoint scan per claim.

Subcommands (run from the project root):
    python tools/truth_fever.py download [--wiki]
    python tools/truth_fever.py sample --n-per-label 20 --seed 42
    python tools/truth_fever.py resolve
    python tools/truth_fever.py emit --extracted evals/truth/fever/extracted_claims.json

Stdlib only. Run from the project root (paths relative to CWD).
"""

import argparse
import csv
import io
import json
import os
import random
import re
import sys
import urllib.request
import zipfile

from truth_ingest import (
    emit_tl, mint_ids, normalize_relation, validate_records,
    load_declarations, resolve_declarations, auto_generate_declarations,
    validate_atom_record, is_fused_camel, IngestError,
    normalize_atom_constant,
)
from truth_ingest import relation_key, resolve_pair

FEVER_DIR = os.path.join("evals", "truth", "fever")
PAPER_DEV_URL = "https://fever.ai/download/fever/paper_dev.jsonl"
WIKI_URL = "https://fever.ai/download/fever/wiki-pages.zip"
PAPER_DEV = os.path.join(FEVER_DIR, "paper_dev.jsonl")
WIKI_ZIP = os.path.join(FEVER_DIR, "wiki-pages.zip")
SUBSET = os.path.join(FEVER_DIR, "subset.jsonl")
SUBSET_EVIDENCE = os.path.join(FEVER_DIR, "subset_evidence.json")
SUBSET_EVIDENCE_BLIND = os.path.join(FEVER_DIR, "subset_evidence_blind.json")
SUBSET_GOLD = os.path.join(FEVER_DIR, "subset_gold.json")
KB_DIR = os.path.join(FEVER_DIR, "kb")
MANIFEST = os.path.join(FEVER_DIR, "manifest.tsv")

LABELS = ("SUPPORTS", "REFUTES", "NOT ENOUGH INFO")


# ------------------------------------------------------------------ #
# download
# ------------------------------------------------------------------ #

def fetch(url, dest):
    """Stream url -> dest with progress prints every 25 MB."""
    if os.path.exists(dest):
        print(f"already downloaded: {dest} ({os.path.getsize(dest)} bytes)")
        return
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    req = urllib.request.Request(url, headers={"User-Agent": "HoloVecSumMem/1.0"})
    printed = 0
    with urllib.request.urlopen(req) as resp, open(dest, "wb") as f:
        total = int(resp.headers.get("Content-Length", 0))
        while True:
            chunk = resp.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)
            printed += len(chunk)
            if printed // (25 << 20) != (printed - len(chunk)) // (25 << 20):
                pct = f" ({100 * printed / total:.0f}%)" if total else ""
                print(f"  {printed} bytes{pct}", flush=True)
    print(f"downloaded {dest} ({os.path.getsize(dest)} bytes)")


def cmd_download(args):
    fetch(PAPER_DEV_URL, PAPER_DEV)
    if args.wiki:
        fetch(WIKI_URL, WIKI_ZIP)
    return 0


# ------------------------------------------------------------------ #
# sample
# ------------------------------------------------------------------ #

def cmd_sample(args):
    by_label = {lab: [] for lab in LABELS}
    with open(PAPER_DEV, encoding="utf-8") as f:
        for line in f:
            d = json.loads(line)
            by_label[d["label"]].append(d)
    rng = random.Random(args.seed)
    picked = []
    for lab in LABELS:
        pool = by_label[lab]
        rng.shuffle(pool)
        picked.extend(pool[: args.n_per_label])
        print(f"{lab}: {len(pool)} available -> took {min(args.n_per_label, len(pool))}")
    with open(SUBSET, "w", encoding="utf-8") as f:
        for d in picked:
            f.write(json.dumps(d, ensure_ascii=False) + "\n")
    print(f"wrote {len(picked)} claims -> {SUBSET} (seed={args.seed})")
    return 0


# ------------------------------------------------------------------ #
# resolve — attach evidence sentence text from the wiki dump
# ------------------------------------------------------------------ #

def extract_entity_candidates(claim_text):
    """Extract capitalized multi-word entity candidates from claim text.

    Returns a list of candidate entity surface forms (strings) that could
    match Wikipedia page titles. Used for NEI claim evidence retrieval.
    """
    candidates = []
    for m in re.finditer(r'\b[A-Z][a-zA-Z\'\-]+(?:\s+[A-Z][a-zA-Z\'\-]+)*\b', claim_text):
        phrase = m.group(0)
        if len(phrase) >= 3:
            candidates.append(phrase)
    for m in re.finditer(r'\b([A-Z][a-zA-Z\'\-]{4,})\b', claim_text):
        word = m.group(1)
        if word not in candidates:
            candidates.append(word)
    return candidates


def retrieve_nei_evidence(claim_text, found_pages, max_pages=3):
    """For NEI claims (no gold evidence), attempt entity-based retrieval.

    Extracts entity candidates from the claim text and searches the already-
    loaded wiki pages for title matches. Returns a list of evidence groups
    (each group is a list of sentence dicts with page/sent/text) or [] if
    nothing matches. NEI claims should mean "retrieval didn't decide," not
    "KB empty."
    """
    candidates = extract_entity_candidates(claim_text)
    if not candidates:
        return []

    groups = []
    pages_used = 0
    for page_name, sents in found_pages.items():
        page_key = page_name.replace('_', ' ').lower()
        for cand in candidates:
            cand_key = cand.lower()
            if cand_key == page_key or cand_key in page_key or page_key in cand_key:
                group = []
                for sent_idx in sorted(sents.keys())[:2]:
                    group.append({
                        "page": page_name,
                        "sent": sent_idx,
                        "text": sents[sent_idx],
                    })
                if group:
                    groups.append(group)
                    pages_used += 1
                break
        if pages_used >= max_pages:
            break
    return groups


def parse_wiki_lines(lines_field):
    """Parse a wiki dump 'lines' field: '0\\tsentence\\n1\\tsentence...'."""
    out = {}
    for part in str(lines_field).split("\n"):
        if not part.strip():
            continue
        if "\t" in part:
            idx, text = part.split("\t", 1)
        else:
            idx, text = part, ""
        try:
            out[int(idx)] = text
        except ValueError:
            continue
    return out


def cmd_resolve(args):
    with open(SUBSET, encoding="utf-8") as f:
        subset = [json.loads(line) for line in f]

    # Collect needed (page -> sentence ids) and per-claim pointer lists.
    needed = {}
    for d in subset:
        pages = set()
        for group in d.get("evidence", []):
            for ann, ev, page, sent in group:
                if page is not None:
                    pages.add(page)
                    needed.setdefault(page, set()).add(sent)
        d["_pages"] = pages

    found = {}   # page -> {sent_id: text}
    pages_hit = set()
    with zipfile.ZipFile(WIKI_ZIP) as zf:
        members = [n for n in zf.namelist() if n.endswith(".jsonl")]
        for mi, name in enumerate(members):
            if len(pages_hit) == len(needed):
                break
            with zf.open(name) as raw:
                # The FEVER wiki dump is latin-1 encoded (not UTF-8).
                text_stream = io.TextIOWrapper(raw, encoding="latin-1")
                for line in text_stream:
                    line = line.strip().lstrip("ï»¿")  # latin-1-decoded UTF-8 BOM
                    if not line.startswith("{"):
                        continue
                    obj = json.loads(line)
                    pid = obj.get("id")
                    if pid in needed and pid not in found:
                        found[pid] = parse_wiki_lines(obj.get("lines", ""))
                        pages_hit.add(pid)
            print(f"  [{mi + 1}/{len(members)}] {name}: {len(pages_hit)}/{len(needed)} pages",
                  flush=True)

    # Attach text per claim.
    out_blind, out_gold, n_unresolved_groups = [], [], 0
    n_nei_claims = 0
    n_nei_retrieved = 0
    for d in subset:
        groups = []
        unresolved = []
        for group in d.get("evidence", []):
            g = []
            for ann, ev, page, sent in group:
                if page is None:
                    continue  # NEI sentinel row
                text = found.get(page, {}).get(sent)
                if text is None:
                    unresolved.append({"page": page, "sent": sent})
                else:
                    g.append({"page": page, "sent": sent, "text": text})
            if g:
                groups.append(g)
        # Target 4: NEI claims — attempt entity-based retrieval on available pages.
        # NEI claims have no gold evidence (all rows have page=None), so groups
        # is empty. We try to retrieve candidate evidence so UNKNOWN means
        # "retrieval didn't decide" rather than "KB empty."
        if not groups:
            n_nei_claims += 1
            nei_groups = retrieve_nei_evidence(d["claim"], found)
            if nei_groups:
                n_nei_retrieved += 1
                groups.extend(nei_groups)
        if unresolved:
            n_unresolved_groups += 1
        # Blind record: no label field — the extractor must not see the gold label.
        out_blind.append({
            "id": d["id"],
            "claim": d["claim"],
            "evidence_groups": groups,
            "unresolved": unresolved,
        })
        # Gold record: claim_id → label, used only for scoring after verification.
        out_gold.append({
            "id": d["id"],
            "label": d["label"],
        })

    with open(SUBSET_EVIDENCE_BLIND, "w", encoding="utf-8") as f:
        json.dump(out_blind, f, ensure_ascii=False, indent=1)
    with open(SUBSET_GOLD, "w", encoding="utf-8") as f:
        json.dump(out_gold, f, ensure_ascii=False, indent=1)
    n_missing_pages = len(needed) - len(pages_hit)
    print(f"wrote {len(out_blind)} blind claims -> {SUBSET_EVIDENCE_BLIND}")
    print(f"wrote {len(out_gold)} gold labels -> {SUBSET_GOLD}")
    print(f"  pages: {len(pages_hit)}/{len(needed)} resolved "
          f"({n_missing_pages} missing), claims with unresolved pointers: "
          f"{n_unresolved_groups}")
    print(f"  NEI claims: {n_nei_claims}, NEI claims with retrieved evidence: {n_nei_retrieved}")
    return 0 if n_missing_pages == 0 else 1


# ------------------------------------------------------------------ #
# E3 — Contradiction-aware evidence extraction
# ------------------------------------------------------------------ #
#
# Mine negated/contradicting evidence (!P(...) + ProvNeg) from the raw
# sentence pool. Deterministic patterns first (the tier-2 value-contrast
# rule below); LLM template fill would be a later extension.
#
# Tier-2 value-contrast rule
# --------------------------
# For a 2-arg query rel(A, B) where rel is de-facto functional (the FEVER
# relations CommissionedWork / Occupation / WrittenBy / BuiltBy / ... all
# have a single canonical value per subject in practice):
#
#   IF an evidence record rel(A, C) exists with C != B
#   AND no evidence record rel(A, B) exists (no exact support)
#   AND the raw sentence pool for that evidence source does NOT mention B
#   THEN mine a contradiction: !rel(A, B) sourced to that evidence.
#
# Guards:
#   A — exact support present: never mine (protects SUPPORTS claims like
#       20694 MountRushmore/Borglum where the evidence also lists a
#       second contributor LincolnBorglum).
#   B — sentence mentions the query object: pool unavailable -> skip
#       (conservative); sentence mentions B -> the sentence is talking
#       about B so the contrast is not a contradiction.

NEG_LEXEMES = (
    " not ", " never ", " no longer ", " did not ", " was not ", " is not ",
    " cannot ", " denied ", " ruled out ", " contradicts ", " refutes ",
    " failed to ", " refused to ",
)


def _alnum(s):
    return re.sub(r"[^a-z0-9]", "", s.lower())


def _page_key(s):
    """Normalize a FEVER page name for matching, stripping the
    '-LRB-...-RRB-' wikipedia disambiguation markers so that
    ``Poldark_-LRB-2015_TV_series-RRB-`` matches ``Poldark_2015_TV``.
    """
    k = re.sub(r"[\-_]?LRB[\-_]?", "", str(s), flags=re.IGNORECASE)
    k = re.sub(r"[\-_]?RRB[\-_]?", "", k, flags=re.IGNORECASE)
    return _alnum(k)


def _norm_name(s):
    return _alnum(str(s))


def _strip_ner_tail(text):
    """Drop the tab-separated NER annotation tail from an evidence sentence.

    Raw texts from subset_evidence.json carry \"sentence\\tentity\\ttype...\"
    annotations; the decodable prose is the head before the first tab.
    Returns the stripped sentence (empty string when the input is empty)."""
    if not text:
        return ""
    return text.split("\t", 1)[0].strip()


def _evidence_doc_texts(subset_ev, claim_id):
    """Collect the claim's evidence sentences as DocText prose (deduped).

    Walks EVERY evidence group (not just the extraction's first complete
    one) so the attested scene covers the full provenance the benchmark
    attached — including evidence the extraction left unmodeled (the
    100038 shape: \"student number totaled\", never extracted as a fact,
    still attested). Strips NER tails, drops empties, dedupes in order."""
    seen = set()
    out = []
    for ev in subset_ev:
        if ev.get("id") != claim_id:
            continue
        for grp in ev.get("evidence_groups", []):
            for s in grp:
                t = _strip_ner_tail(s.get("text", ""))
                if t and t not in seen:
                    seen.add(t)
                    out.append(t)
    return out


def _sentence_pool(subset_ev, claim_id, page):
    """Raw sentence texts for a claim + page, via alnum/containment match.

    The extracted symptoms' `source` strings are LLM-normalized
    ('Poldark_2015_TV') and do not always equal the wiki dump page
    ('Poldark_-LRB-2015_TV_series-RRB-'), so match on the alnum form with
    one-way containment (shorter key wins). Returns (pool, found) where
    found=False means the page could not be located.
    """
    target = _page_key(page)
    if not target:
        return [], False
    for d in subset_ev:
        if d.get("id") != claim_id:
            continue
        out = []
        found = False
        for group in d.get("evidence_groups", []):
            for ev in group:
                pkey = _page_key(str(ev.get("page", "")))
                if not pkey:
                    continue
                if target == pkey or pkey.find(target) >= 0:
                    found = True
                    out.append(ev.get("text", ""))
        return out, found
    return [], False


def _mentions(pool, needle):
    n = _norm_name(needle)
    if not n:
        return False  # no needle -> treat as not-a-contradiction
    if not pool:
        return None  # unavailable -> guard unknown
    return any(n in _norm_name(t) for t in pool)


# ------------------------------------------------------------------ #
# E3.5 scope c part 2: ProvTime mining from evidence sentence pools   #
# ------------------------------------------------------------------ #

_MONTHS = {
    "january": 1, "february": 2, "march": 3, "april": 4, "may": 5, "june": 6,
    "july": 7, "august": 8, "september": 9, "october": 10, "november": 11,
    "december": 12,
}
_MONTH_RE = "|".join(_MONTHS)

# Deterministic date-token patterns, most specific first; broader patterns
# only see text not consumed by earlier ones (spans are masked on match).
# Canonical forms: ISO dates as-is; "Month D, YYYY" / "D Month YYYY"
# normalized to ISO; "Month YYYY" to YYYY-MM (month precision); bare years
# stay year-precision. No fabrication: every component comes from the text.
_DATE_PATTERNS = [
    (re.compile(r"\b(\d{4}-\d{2}-\d{2})\b"), lambda m: m.group(1)),
    (re.compile(rf"\b({_MONTH_RE})\s+(\d{{1,2}}),\s*(\d{{4}})\b", re.IGNORECASE),
     lambda m: f"{m.group(3)}-{_MONTHS[m.group(1).lower()]:02d}-{int(m.group(2)):02d}"),
    (re.compile(rf"\b(\d{{1,2}})\s+({_MONTH_RE})\s+(\d{{4}})\b", re.IGNORECASE),
     lambda m: f"{m.group(3)}-{_MONTHS[m.group(2).lower()]:02d}-{int(m.group(1)):02d}"),
    (re.compile(rf"\b({_MONTH_RE})\s+(\d{{4}})\b", re.IGNORECASE),
     lambda m: f"{m.group(2)}-{_MONTHS[m.group(1).lower()]:02d}"),
    (re.compile(r"\b(1\d{3}|20\d{2})\b"), lambda m: m.group(1)),
]


def _mine_dates(texts):
    """Deterministic date-token extraction (E3.5 scope c part 2).

    Returns canonical date strings in order of appearance across `texts`.
    Later, broader patterns only see text not consumed by earlier, more
    specific ones, so a full date is never double-counted as a bare year.
    """
    masked = " ".join(str(t) for t in texts if t)
    out = []
    for pat, norm in _DATE_PATTERNS:
        def _sub(m, _norm=norm):
            out.append(_norm(m))
            return " " * (m.end() - m.start())
        masked = pat.sub(_sub, masked)
    return out


def _pair_key(obj):
    """Canonical relation key (base__modifier) for an extraction object."""
    base_raw, mod_raw = resolve_pair(obj.get("relation"), obj.get("modifier"))
    base, _ = normalize_relation(base_raw)
    return relation_key(base, mod_raw)


def _mine_contradictions(c, subset_ev):
    """Mine negated evidence records for a single claim.

    Returns a list of record dicts (negated) to append to the claim's
    evidence. Each mined record carries neg=True and the source of the
    contradicting evidence.
    """
    q = c.get("query", {})
    qkey = _pair_key(q)
    qargs = [str(a) for a in q.get("args", [])]
    if len(qargs) != 2:
        return []

    # Guard A: exact support present -> never mine.
    exact = any(
        _pair_key(ev) == qkey
        and [str(a) for a in ev.get("args", [])] == qargs
        for ev in c.get("evidence", [])
    )
    if exact:
        return []

    mined = []
    for ev in c.get("evidence", []):
        if _pair_key(ev) != qkey:
            continue
        fa = [str(a) for a in ev.get("args", [])]
        if len(fa) < 2 or fa[0] != qargs[0] or fa[1] == qargs[1]:
            continue
        pool, found = _sentence_pool(subset_ev, c["id"], ev.get("source"))
        verdict = _mentions(pool, qargs[1])
        if verdict is None:
            continue  # pool unavailable -> conservative skip
        if verdict:
            continue  # guard B: sentence mentions query object
        # Tier-2 value-contrast contradiction.
        mined.append({
            "line": None,
            "rel_raw": q.get("relation"),
            "mod_raw": q.get("modifier"),
            "args": qargs,
            "time": None,
            "source": ev.get("source"),
            "neg": True,
        })
    return mined


# ------------------------------------------------------------------ #
# emit — extracted claims -> per-claim .tl KBs + manifest for the runner
# ------------------------------------------------------------------ #

def cmd_emit(args):
    with open(args.extracted, encoding="utf-8") as f:
        data = json.load(f)
    claims = data["claims"]

    # Load gold labels from separate file (extraction is blind — labels are
    # kept out of the extraction input to prevent label leakage).
    gold_map: dict[str, str] = {}
    if os.path.exists(SUBSET_GOLD):
        with open(SUBSET_GOLD, encoding="utf-8") as f:
            gold_records = json.load(f)
        gold_map = {str(g["id"]): g["label"] for g in gold_records}

    # E3: load the raw sentence pool for contradiction mining.
    # Use the BLIND evidence file (no label field) so extraction cannot leak
    # the gold label into the structured facts.
    if os.path.exists(SUBSET_EVIDENCE_BLIND):
        with open(SUBSET_EVIDENCE_BLIND, encoding="utf-8") as f:
            subset_ev = json.load(f)
    else:
        subset_ev = []

    # Build a claim_id -> claim text map from the blind evidence for the
    # manifest (self-documenting KBs).
    claim_text_map: dict[str, str] = {}
    for ev in subset_ev:
        claim_text_map[str(ev.get("id", ""))] = ev.get("claim", "")

    kb_dir = getattr(args, "kb_dir", None) or KB_DIR
    manifest_out = getattr(args, "manifest_out", None) or MANIFEST
    atom_evidence = bool(getattr(args, "atom_evidence", False))
    os.makedirs(kb_dir, exist_ok=True)

    rows = []
    n_mined_total = 0
    n_mined_times_total = 0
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
            raise SystemExit(f"claim {c['id']}: query must have 1-2 args, "
                             f"got {q_args}")
        functional = bool(q.get("functional", False))
        q_neg = bool(q.get("neg", False))

        # Look up gold label from the separate gold file (not from the
        # extracted claim, which is blind to labels).
        claim_id = str(c["id"])
        gold = gold_map.get(claim_id, "UNKNOWN")

        # Evidence records (the ONLY assertions) + Mention records that
        # force-mint the query's entities even when no evidence sentence
        # mentions them (the NEI / partial-evidence cases).
        records = []
        for ev in c.get("evidence", []):
            atom_src = ev.get("atom") if isinstance(ev.get("atom"), dict) \
                else ev
            has_atom = any(atom_src.get(k) not in (None, "")
                           for k in ("pred", "arity", "slots", "mods"))
            if "relation" not in ev:
                # Atom-only evidence record: part of the atom KB only; the
                # legacy KB keeps the exact legacy evidence list.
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

        # E3: mine negated/contradicting evidence from the raw sentence pool.
        mined = _mine_contradictions(c, subset_ev)
        for m in mined:
            n_mined_total += 1
            records.append({
                "line": len(records) + 1,
                "rel_raw": m["rel_raw"],
                "mod_raw": m.get("mod_raw"),
                "args": m["args"],
                "time": m.get("time"),
                "source": m.get("source"),
                "neg": True,
            })

        for a in q_args:
            records.append({
                "line": len(records) + 1,
                "rel_raw": "Mention",
                "args": [a],
                "time": None,
                "source": None,
                "neg": False,
            })

        # E3.5 scope c part 2: ProvTime mining from the evidence sentence
        # pools. Attribution rule (deterministic, stated): a record sourced
        # to page P is dated by P's pool ONLY when that claim's evidence
        # sentences from P contain EXACTLY ONE distinct date token — the
        # sole date dates every event the claim's evidence from P asserts.
        # Ambiguous pools (0 or >= 2 distinct dates) are DECLINED, not
        # guessed. Mined times are PROVENANCE-LEVEL (time_prov_only), so
        # natural facts keep their extraction arity and 2-arg manifest
        # queries keep matching them.
        pool_cache = {}
        n_mined_times = 0
        for rec in records:
            if rec.get("time") or not rec.get("source"):
                continue  # already timed / unsourced (Mention) — skip
            src = rec["source"]
            if src not in pool_cache:
                pool_cache[src] = _sentence_pool(subset_ev, c["id"], src)[0]
            dates = _mine_dates(pool_cache[src])
            if len(set(dates)) == 1:
                rec["time"] = dates[0]
                rec["time_prov_only"] = True
                n_mined_times += 1
        n_mined_times_total += n_mined_times

        rejects = validate_records(records)
        if rejects:
            for rec, err in rejects:
                print(f"REJECT claim {c['id']} line {rec['line']}: "
                      f"{rec['rel_raw']!r} — {err}", file=sys.stderr)
            raise SystemExit(f"claim {c['id']}: {len(rejects)} rejected records")

        times, sources, ent_ids = mint_ids(records)
        claim_text = claim_text_map.get(claim_id, "")
        header = [f"FEVER claim {c['id']} (gold: {gold})",
                  f"claim text: {claim_text}",
                  f"query: {'!' if q_neg else ''}{q_disp}({', '.join(q_args)}) "
                  f"functional={functional}"]
        if n_mined_times:
            header.append(f"ProvTime mining: {n_mined_times} record(s) timed "
                          "from evidence sentence pools (sole-date rule)")
        # Phase 2 — declared conventions. Auto-generate defaults from the data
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
        # E3.5 scope f slice 6: the corpus text layer � the claim's evidence
        # sentences as DocText declarations (NO Prov rows; declarations, not
        # evidence). Claims with no attached evidence (the NEI empties) emit
        # no DocText and the grounding detector declines honestly.
        doc_texts = _evidence_doc_texts(subset_ev, c["id"])
        if doc_texts:
            header.append(f"DocText: {len(doc_texts)} evidence sentence(s) "
                          "as corpus text (scope f slice 6)")
        text = emit_tl(records, times, sources, header,
                       doc_texts=doc_texts or None, declarations=decl_rows)
        rules = c.get("rules", [])
        if rules:
            text += "# Domain rules (LLM-extracted general world knowledge)\n"
            for r in rules:
                text += r.strip() + "\n"
            text += "\n"

        # Acquisition floor (design §4.1a ruling, memo §2, Oct 6 2026) —
        # declarations, not assertions: the dataset this KB was acquired
        # from, dated by its published release (FEVER: Thorne et al.,
        # NAACL-HLT 2018, June 2018 — aclanthology.org/N18-1074; cited in
        # design §4.1a). Presence-only T-id: NOT in the Before chain (order
        # vs the content dates is not asserted). Same-corpus merges (§13)
        # share this floor id across files → --merge-shared-ids.
        if not text.endswith("\n\n"):
            text += "\n"
        text += ("# Acquisition floor (design 4.1a, memo section 2, Oct 6 2026)\n"
                 "EntityClass(AcqFEVER, source).\n"
                 "EntityClass(T2018_06, time).\n"
                 "SourceTime(AcqFEVER, T2018_06).\n\n")

        kb_rel = os.path.join(kb_dir, f"claim_{c['id']}.tl")
        with open(kb_rel, "w", encoding="utf-8") as f:
            f.write(text)

        # Query entity IDs (Mention records guarantee they exist).
        ent = {}
        for rec in records:
            for raw, eid in zip(rec["args"], rec["arg_ids"]):
                ent.setdefault(raw, eid)
        q_ids = [ent[a] for a in q_args]
        rows.append([claim_id, kb_rel, q_rel, q_mod or "", q_ids[0],
                     q_ids[1] if len(q_ids) > 1 else "-",
                     "1" if functional else "0",
                     "1" if q_neg else "0", gold,
                     claim_text])

    with open(manifest_out, "w", encoding="utf-8", newline="") as f:
        f.write("claim_id\tkb_path\trel\tmodifier\targ1\targ2\tfunctional\tneg\tgold\tclaim_text\n")
        for r in rows:
            f.write("\t".join(r) + "\n")
    print(f"emitted {len(rows)} claim KBs -> {kb_dir}/ and manifest -> {manifest_out}")
    print(f"E3: mined {n_mined_total} negated contradiction(s) from the raw sentence pool")
    print(f"E3.5 scope c part 2: attached {n_mined_times_total} provenance ProvTime "
          f"row(s) (sole-date sentence-pool attribution)")
    return 0


# ------------------------------------------------------------------ #
# word-level claim manifest (program Target 6)
# ------------------------------------------------------------------ #

WORDS_SAMPLE = os.path.join("evals", "truth", "words_sample", "claims.json")
WORDS_TEMPLATE = os.path.join("evals", "truth", "words_sample", "template_48_filled.txt")
WORDS_EXTRACTED = os.path.join("evals", "truth", "words_sample", "claims_remaining48.json")
WORDS_MANIFEST = os.path.join(FEVER_DIR, "manifest_words.tsv")
WORDS_HEADER = ("claim_id\tkb_path\trel\tmodifier\targ1\targ2\tfunctional"
                "\tneg\tgold\tclaim_text\tpred\tarity\tslots\ttime\tmods"
                "\tsense\tconversion\n")


def claim_word_stats(rows):
    """Count fused relation keys and multi-word modifiers in manifest rows."""
    rels = {str(r.get("rel", "")).strip() for r in rows}
    rels.discard("")
    fused = sorted(k for k in rels if is_fused_camel(k))
    mods = {str(r.get("modifier", "")).strip() for r in rows}
    mods.discard("")
    multi = sorted(k for k in mods if " " in k)
    return {"rows": len(rows), "distinct_rel": len(rels),
            "fused_rel": len(fused), "fused_names": fused,
            "multi_mod": len(multi), "multi_names": multi}


def _atom_manifest_row(base, item):
    """Build a converted manifest row from the Target 1 atom sample."""
    atom = dict(item)
    atom["claim_id"] = str(base["claim_id"])
    atom["kb_path"] = base["kb_path"]
    atom["functional"] = base["functional"]
    atom["neg"] = base["neg"]
    atom["gold"] = base["gold"]
    atom["claim_text"] = base["claim_text"]
    errs = validate_atom_record(atom)
    if errs:
        raise SystemExit(f"claim {base['claim_id']}: atom sample invalid: {errs[0]}")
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
    return [str(base["claim_id"]), base["kb_path"], rel, modifier,
            arg1, arg2, str(base["functional"]), str(base["neg"]),
            str(base["gold"]), base["claim_text"],
            atom["pred_norm"], str(atom["arity_int"]), slots_s,
            atom["time_norm"] if atom["time_norm"] is not None else "-",
            mods_s, str(item.get("sense") or "-"), "converted"]


def _coord_split_items(item, split):
    """Expand a coordinated claim slot into one item per slot value.

    With split=True, the first slot label that carries more than one
    distinct value (Mary-Kate Olsen and Ashley Olsen -> subject twice) is
    split into one row per value. Modifier conditions on the split label
    are kept only for their own value. Output rows share the claim_id.
    """
    if not split or not isinstance(item.get("slots"), str):
        return [item]
    pairs = []
    for part in item["slots"].split(";"):
        if "=" in part:
            lab, val = part.split("=", 1)
            pairs.append((lab.strip(), val.strip()))
    if not pairs:
        return [item]
    counts = {}
    for lab, val in pairs:
        counts.setdefault(lab, []).append(val)
    repeated = next((lab for lab, vals in counts.items()
                     if len(set(vals)) > 1), None)
    if repeated is None:
        return [item]
    out = []
    for val in dict.fromkeys(counts[repeated]):
        new_slots = []
        placed = False
        for lab, v in pairs:
            if lab == repeated:
                if not placed:
                    new_slots.append((lab, val))
                    placed = True
            else:
                new_slots.append((lab, v))
        new_item = dict(item)
        new_item["slots"] = ";".join(f"{l}={v}" for l, v in new_slots)
        mods = item.get("mods")
        if isinstance(mods, str) and mods.strip() not in ("-", ""):
            kept = []
            for part in mods.split(";"):
                if not part.strip():
                    continue
                key, _, mval = part.partition("=")
                if "@" in key:
                    mlab = key.split("@", 1)[1].strip()
                    if mlab == repeated and mval.strip() != val:
                        continue
                kept.append(part)
            new_item["mods"] = ";".join(kept) if kept else "-"
        out.append(new_item)
    return out


def cmd_words_template(args):
    """Validate a filled ATOMS template as claim atoms and write claims JSON.

    Uses the Target 4 lexicographer extraction contract fields and the
    shared atom validation (fused-name, slot count, lexicon frame checks).
    Claim atoms are manifest rows, not evidence facts, so no .tl is emitted
    (the evidence emitter's arity>2 gate stays unchanged). Each ATOMS line
    starts its CONTEXT with `[claim <id>]` so the row maps to a FEVER claim.
    """
    import truth_extract_validate as tev
    with open(args.template, encoding="utf-8") as f:
        text = f.read()
    sections = tev.parse_template(text)
    errors = []
    for sec in ("META", "ENTITIES", "TIMES", "SOURCES", "ATOMS"):
        if sec not in sections:
            errors.append(f"missing section {sec}:")
    if errors:
        raise SystemExit("words-template: " + "; ".join(errors))
    entities = {}
    for _, s in tev.section_items(sections["ENTITIES"]):
        try:
            entities[normalize_atom_constant(s)] = s.strip()
        except IngestError:
            pass
    if not tev.section_items(sections["SOURCES"]):
        errors.append("SOURCES: list is empty")
    items = []
    seen = set()
    for ln, s in tev.section_items(sections["ATOMS"]):
        parts = [p.strip() for p in s.split("|", 9)]
        if len(parts) != 10:
            errors.append(f"line {ln}: expected 10 fields, got {len(parts)}")
            continue
        (pred_raw, arity_raw, slots_raw, time_raw, mods_raw, sense_raw,
         sref, neg, conf, context) = parts
        m = re.match(r"^\[claim (\d+)\]\s*(.+)$", context)
        if not m:
            errors.append(f"line {ln}: CONTEXT must start with [claim <id>]")
            continue
        cid = m.group(1)
        if cid in seen:
            errors.append(f"line {ln}: duplicate claim id {cid}")
            continue
        if not context:
            errors.append(f"line {ln}: context sentence is required")
        if neg.lower() not in ("y", "n"):
            errors.append(f"line {ln}: neg field {neg!r} must be y or n")
        if conf.lower() not in ("high", "medium", "low"):
            errors.append(f"line {ln}: confidence {conf!r} must be high|medium|low")
        rec = {"line": ln, "pred": pred_raw, "arity": arity_raw,
               "slots": slots_raw, "time": time_raw, "mods": mods_raw}
        for msg in validate_atom_record(rec):
            errors.append(f"line {ln}: {msg}")
        if rec.get("slots_parsed") is None:
            continue
        for lab, val in rec["slots_parsed"]:
            if val != "-" and val not in entities:
                errors.append(f"line {ln}: slot {lab} value {val!r} not in ENTITIES")
        seen.add(cid)
        slots_s = ";".join(f"{l}={v}" for l, v in rec["slots_parsed"]) or "-"
        mods_s = (";".join(f"{p}@{l}={v}" for p, l, v in rec["mods_parsed"])
                  if rec["mods_parsed"] else "-")
        items.append({"claim_id": cid, "pred": rec["pred_norm"],
                      "arity": rec["arity_int"], "slots": slots_s,
                      "time": rec["time_norm"] if rec["time_norm"] is not None else "-",
                      "mods": mods_s,
                      "sense": sense_raw if sense_raw not in ("", "-") else "-",
                      "context": m.group(2)})
    if errors:
        raise SystemExit("words-template: " + "\n".join(errors))
    with open(args.out, "w", encoding="utf-8") as f:
        json.dump(items, f, ensure_ascii=False, indent=2)
        f.write("\n")
    print(f"claim atoms -> {args.out} ({len(items)} rows from {args.template})")
    return 0


def cmd_words_manifest(args):
    """Emit all FEVER claims: atom rows where the sample supports it.

    Converted rows come from the Target 1 word-level sample and any
    --extra-sample files (Target 4 template extraction); the rest keep
    the legacy schema columns and carry conversion=not_yet_converted.
    With --split-coordination a repeated claim slot is expanded into one
    atom row per value (atom target only; shared claim_id).
    """
    split_coord = bool(getattr(args, "split_coordination", False))
    sample = {}
    for spath in [args.sample] + list(getattr(args, "extra_sample", None) or []):
        with open(spath, encoding="utf-8") as f:
            for c in json.load(f):
                cid = str(c["claim_id"])
                if cid in sample:
                    raise SystemExit(f"duplicate atom sample for claim {cid}: {spath}")
                sample[cid] = c
    with open(args.manifest, encoding="utf-8", newline="") as f:
        base_rows = list(csv.DictReader(f, delimiter="\t"))
    out = []
    converted = 0
    converted_rows = []
    for base in base_rows:
        item = sample.get(str(base["claim_id"]))
        if item is not None:
            for one in _coord_split_items(item, split_coord):
                row = _atom_manifest_row(base, one)
                converted += 1
                converted_rows.append(dict(zip(WORDS_HEADER.rstrip("\n").split("\t"), row)))
                out.append(row)
        else:
            row = [base.get("claim_id", ""), base.get("kb_path", "-"),
                   base.get("rel", ""), base.get("modifier", ""),
                   base.get("arg1", "-"), base.get("arg2", "-"),
                   base.get("functional", "0"), base.get("neg", "0"),
                   base.get("gold", ""), base.get("claim_text", ""),
                   "-", "-", "-", "-", "-", "-", "not_yet_converted"]
            out.append(row)
    with open(args.out, "w", encoding="utf-8", newline="") as f:
        f.write(WORDS_HEADER)
        for row in out:
            f.write("\t".join(row) + "\n")
    before = claim_word_stats(base_rows)
    after_rows = [dict(zip(WORDS_HEADER.rstrip("\n").split("\t"), r)) for r in out]
    after = claim_word_stats(after_rows)
    conv_stats = claim_word_stats(converted_rows)
    print(f"word manifest -> {args.out} ({len(out)} rows; {converted} converted, "
          f"{len(out) - converted} not_yet_converted)")
    print("before: rows=%d distinct_rel=%d fused_rel=%d multi_mod=%d"
          % (before["rows"], before["distinct_rel"], before["fused_rel"],
             before["multi_mod"]))
    print("after:  rows=%d distinct_rel=%d fused_rel=%d multi_mod=%d"
          % (after["rows"], after["distinct_rel"], after["fused_rel"],
             after["multi_mod"]))
    print("converted only: rows=%d fused_rel=%d multi_mod=%d"
          % (conv_stats["rows"], conv_stats["fused_rel"], conv_stats["multi_mod"]))
    return 0


# ------------------------------------------------------------------ #
# CLI
# ------------------------------------------------------------------ #

def main(argv=None):
    p = argparse.ArgumentParser(description="FEVER adapter for the TruthEngine")
    sub = p.add_subparsers(dest="cmd", required=True)

    d = sub.add_parser("download", help="fetch FEVER data files")
    d.add_argument("--wiki", action="store_true",
                   help="also fetch wiki-pages.zip (~1.7 GB)")

    s = sub.add_parser("sample", help="seeded balanced subset")
    s.add_argument("--n-per-label", type=int, default=20)
    s.add_argument("--seed", type=int, default=42)

    sub.add_parser("resolve", help="attach evidence sentence text from the wiki dump")

    e = sub.add_parser("emit", help="extracted claims -> .tl KBs + manifest")
    e.add_argument("--extracted", default=os.path.join(FEVER_DIR, "extracted_claims.json"))
    e.add_argument("--declarations", default=None,
                   help="CSV/JSON file of convention declarations")
    e.add_argument("--kb-dir", default=KB_DIR,
                   help="output directory for .tl KBs (default: %(default)s)")
    e.add_argument("--manifest-out", default=MANIFEST,
                   help="output manifest path (default: %(default)s)")
    e.add_argument("--atom-evidence", action="store_true",
                   help="map atom fields on evidence records through the "
                        "shared atom mapper (default: legacy records only)")

    w = sub.add_parser("words-manifest",
                       help="emit FEVER manifest with Target 1 atom rows")
    w.add_argument("--sample", default=WORDS_SAMPLE,
                   help="Target 1 word-level atom sample JSON")
    w.add_argument("--extra-sample", action="append", default=[],
                   help="additional claim-atom JSON (for example from words-template)")
    w.add_argument("--manifest", default=MANIFEST,
                   help="legacy FEVER manifest to extend")
    w.add_argument("--out", default=WORDS_MANIFEST,
                   help="output extended manifest")
    w.add_argument("--split-coordination", action="store_true",
                   help="expand a repeated claim slot (coordination) into one "
                        "atom row per value (atom target only; shared claim_id)")

    wt = sub.add_parser("words-template",
                        help="validate a filled ATOMS template as claim atoms -> JSON")
    wt.add_argument("--template", default=WORDS_TEMPLATE,
                    help="filled Target 4 ATOMS template for FEVER claims")
    wt.add_argument("--out", default=WORDS_EXTRACTED,
                    help="output claim-atom JSON")

    args = p.parse_args(argv)
    return {
        "download": cmd_download,
        "sample": cmd_sample,
        "resolve": cmd_resolve,
        "emit": cmd_emit,
        "words-manifest": cmd_words_manifest,
        "words-template": cmd_words_template,
    }[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())