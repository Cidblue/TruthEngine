#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""TruthEngine Phase 3 — grading-export validator (schema truth-grades/1).

Usage, from the project root:

    python tools/truth_grade_check.py <grades.jsonl> [--csv <results.csv>]
                                     [--manifest <manifest.tsv>]

The grading export (`truth_verify.exe --grades <path>`) is the
machine-readable per-claim delivery: a `header` record, one `claim` record
per manifest line, a `summary` trailer. This tool is its gate — it fails
loudly rather than letting a drifted export ship.

Checks:
  1. every line parses as JSON; nothing but whitespace outside records;
  2. exact record shape: one header, N claims, one summary, in that order;
  3. the schema id on every record; required fields present; verdict /
     basis / confidence enums valid; judged == satisfied + violated; the
     not_judged + violated names are pluspoint names;
  4. the summary trailer's aggregates are RECOMPUTED from the claim records
     and must match (claims, correct, per-outpoint findings/claims-with,
     findings-decided vs geometry-carried, basis distribution, demotions,
     tiers + tier x gold, pluspoint totals + present + density, fallback
     scored/flips). The per-pluspoint judged/sat/vio counts in the trailer's
     table are checked for internal consistency (row vs `present` flag,
     not-judged naming, column sums against the recomputed totals) — the
     claim records do not carry per-pluspoint counts, so that distribution
     is the trailer's own statement (KU);
  5. with --csv and/or --manifest: claim counts match, and per claim_id the
     CSV's verdict / basis / confidence / correct / n_findings / findings /
     demoted agree with the JSONL — the CSV is the INDEPENDENT artifact, so
     this is the cross-artifact check that keeps the two deliveries from
     drifting (the OC-040 discipline: never let two artifacts disagree
     silently).

   6. (OC-054 belt) a claim's fallback.matched_rel — when non-empty — is
      never one of `is_meta_rel()`'s meta/declaration names: the list is
      PARSED from src/truth_verify.c at check time (single source of
      truth), and the gate fails loudly if it cannot be read. A declaration
      relation entering the domain-evidence pool (the OC-054 drift) now
      fails every subsequent grades check instead of shipping silently.
      Receipts generated BEFORE the OC-054 fix (e.g. the 20260923_s23
      files) fail this check by design — their era predates the contract.

Stdlib only. Exit 0 iff every check passes.
"""

import io
import json
import sys

SCHEMA = "truth-grades/1"
VERDICTS = {"SUPPORTS", "REFUTES", "UNKNOWN"}
BASES = {
    "claim_falsehood", "claim_contrary_facts", "no_record_decides",
    "attestation_gap_support", "attested_support", "structural_support",
    "rule_derived_support", "structural_refutes", "structural_absent",
    "semantic_fallback", "cross_vocab_bridge",
}
TIERS = {"HIGH", "MEDIUM", "LOW"}
# The 14 pluspoint names, in DS order — must match
# include/truth_engine.h's truth_pluspoint_names (the schema's enum).
PLUSPOINTS = [
    "Related Facts Known", "Adequate Data", "Events in Correct Sequence",
    "Time Noted", "Data Proven Factual", "Correct Relative Importance",
    "Identities Are Identical", "Similarities Are Similar",
    "Differences Are Different", "Correct Target", "Correct Source",
    "Expected Time Period", "Applicable Data", "Data in Same Classification",
]

def load_meta_rels(path="src/truth_verify.c"):
    """Return (set_of_meta_relation_names, error_or_None).

    OC-054: parse is_meta_rel()'s `meta[]` array straight from the C source
    so the belt and the implementation can never drift apart. Any read or
    parse failure is an ERROR, never a silent pass.
    """
    import re
    try:
        with io.open(path, encoding="utf-8", errors="replace") as fh:
            src = fh.read()
    except (IOError, OSError) as exc:
        return None, "OC-054 belt cannot read %s: %s" % (path, exc)
    m = re.search(r"static const char \*meta\[\] = \{(.*?)\};", src, re.S)
    if not m:
        return None, "OC-054 belt: meta[] array not found in %s" % path
    names = set(re.findall(r'"([^"]+)"', m.group(1)))
    if not names:
        return None, "OC-054 belt: meta[] array is empty in %s" % path
    return names, None


fails = []
checks = 0


def ok(cond, msg):
    global checks
    checks += 1
    if not cond:
        fails.append(msg)
    return cond


def load_jsonl(path):
    recs = []
    with io.open(path, encoding="utf-8", errors="strict") as fh:
        for ln, line in enumerate(fh, 1):
            if not line.strip():
                continue
            try:
                recs.append(json.loads(line))
            except ValueError as exc:
                fails.append("%s:%d not valid JSON: %s" % (path, ln, exc))
                return recs
    return recs


def gold_index(g, labels, is_binary):
    """Map a claim record's `gold` to its slot in gold_labels. Three-way mode
    carries the label names; binary mode carries the manifest's raw "0"/"1"
    (gold_labels names those faithful/hallucinated). -1 = invalid gold."""
    if g in labels:
        return labels.index(g)
    if is_binary and g in ("0", "1") and len(labels) == 2:
        return int(g)
    return -1


def main(argv):
    if len(argv) < 2:
        print("usage: python tools/truth_grade_check.py <grades.jsonl>"
              " [--csv <results.csv>] [--manifest <manifest.tsv>]")
        return 2
    grades_path = argv[1]
    csv_path = None
    manifest_path = None
    i = 2
    while i < len(argv):
        if argv[i] == "--csv" and i + 1 < len(argv):
            csv_path = argv[i + 1]; i += 2
        elif argv[i] == "--manifest" and i + 1 < len(argv):
            manifest_path = argv[i + 1]; i += 2
        else:
            print("unknown argument: %s" % argv[i])
            return 2

    recs = load_jsonl(grades_path)
    if fails:
        report()
        return 1

    # ---- 1b. OC-054 belt: meta list parsed from the C source -------------
    meta_rels, meta_err = load_meta_rels()
    ok(meta_err is None, meta_err or "OC-054 belt: meta list missing")
    if meta_rels is None:
        meta_rels = set()

    # ---- 2. shape ---------------------------------------------------------
    types = [r.get("type") for r in recs]
    ok(len(recs) >= 3, "fewer than 3 records (%d)" % len(recs))
    ok(types[:1] == ["header"], "first record is not the header: %r" % types[:1])
    ok(types[-1:] == ["summary"], "last record is not the summary: %r" % types[-1:])
    claims = [r for r in recs if r.get("type") == "claim"]
    others = [t for t in types if t not in ("header", "claim", "summary")]
    ok(not others, "unexpected record types: %r" % sorted(set(others)))
    header = recs[0] if recs else {}
    summary = recs[-1] if recs else {}

    # ---- 3. per-record fields --------------------------------------------
    for r in [header] + claims + [summary]:
        ok(r.get("schema") == SCHEMA,
           "%s record schema %r != %r" % (r.get("type"), r.get("schema"), SCHEMA))
    for r in claims:
        cid = r.get("claim_id", "?")
        q = r.get("query") or {}
        ok(bool(cid), "claim record missing claim_id")
        ok(bool(r.get("kb")), "%s: missing kb" % cid)
        ok(bool(q.get("rel")), "%s: missing query.rel" % cid)
        ok(q.get("arity") in (1, 2), "%s: query.arity %r" % (cid, q.get("arity")))
        for b in ("functional", "negated"):
            ok(isinstance(q.get(b), bool), "%s: query.%s not a bool" % (cid, b))
        ok(bool(r.get("gold")), "%s: missing gold" % cid)
        prop = (r.get("proposal") or {})
        ok(prop.get("verdict") in VERDICTS,
           "%s: proposal.verdict %r" % (cid, prop.get("verdict")))
        ok(r.get("verdict") in VERDICTS, "%s: verdict %r" % (cid, r.get("verdict")))
        ok(r.get("basis") in BASES, "%s: basis %r" % (cid, r.get("basis")))
        der = (r.get("derivation") or {})
        ok(der.get("findings_judged") in (0, 1),
           "%s: derivation.findings_judged %r" % (cid, der.get("findings_judged")))
        ok(isinstance(der.get("changed"), bool),
           "%s: derivation.changed not a bool" % cid)
        ok(r.get("confidence") in TIERS,
           "%s: confidence %r" % (cid, r.get("confidence")))
        ok(isinstance(r.get("correct"), bool), "%s: correct not a bool" % cid)
        for f in r.get("findings") or []:
            ok(bool(f.get("outpoint")), "%s: finding without outpoint" % cid)
            ok(isinstance(f.get("confidence"), (int, float)) and
               0.0 <= f["confidence"] <= 1.0,
               "%s: finding confidence %r" % (cid, f.get("confidence")))
            ok(isinstance(f.get("args"), list), "%s: finding args not a list" % cid)
            ok(bool(f.get("location")), "%s: finding without location" % cid)
        fb = (r.get("fallback") or {})
        for b in ("scored", "fired"):
            ok(isinstance(fb.get(b), bool), "%s: fallback.%s not a bool" % (cid, b))
        ok(not (fb.get("fired") and not fb.get("scored")),
           "%s: fallback fired without being scored" % cid)
        mr = fb.get("matched_rel") or ""
        ok(mr == "" or mr not in meta_rels,
           "%s: fallback.matched_rel=%r is a meta/declaration relation "
           "(OC-054)" % (cid, mr))
        pp = (r.get("pluspoints") or {})
        judged = pp.get("judged", -1)
        sat = pp.get("satisfied", -1)
        vio = pp.get("violated", -1)
        ok(judged == sat + vio >= 0,
           "%s: pluspoints %d != %d + %d" % (cid, judged, sat, vio))
        nj = pp.get("not_judged") or []
        vn = pp.get("violated_names") or []
        ok(set(nj) <= set(PLUSPOINTS), "%s: unknown not_judged names %r" % (cid, nj))
        ok(set(vn) <= set(PLUSPOINTS), "%s: unknown violated_names %r" % (cid, vn))
        ok(len(set(nj)) == len(nj) and len(set(vn)) == len(vn),
           "%s: duplicate pluspoint names" % cid)

    # ---- 4. trailer aggregates vs the claim records ----------------------
    n = len(claims)
    correct = sum(1 for r in claims if r.get("correct"))
    ok(summary.get("claims") == n,
       "summary claims %r != %d" % (summary.get("claims"), n))
    ok(summary.get("correct") == correct,
       "summary correct %r != %d" % (summary.get("correct"), correct))
    acc = (float(correct) / n) if n else 0.0
    ok(abs(float(summary.get("accuracy", -1)) - round(acc, 4)) < 1e-9,
       "summary accuracy %r != %.4f" % (summary.get("accuracy"), round(acc, 4)))

    out = {}
    for r in claims:
        seen = set()
        for f in r.get("findings") or []:
            e = out.setdefault(f["outpoint"], [0, 0])
            e[0] += 1
            if f["outpoint"] not in seen:
                e[1] += 1
                seen.add(f["outpoint"])
    got = {o["outpoint"]: [o["findings"], o["claims_with"]]
           for o in summary.get("outpoints") or []}
    ok(got == out, "summary outpoints %r != recomputed %r" % (got, out))

    der = summary.get("derivation") or {}
    fd = sum(1 for r in claims
             if (r.get("derivation") or {}).get("findings_judged") == 1)
    ok(der.get("findings_decided") == fd,
       "summary findings_decided %r != %d" % (der.get("findings_decided"), fd))
    ok(der.get("geometry_carried") == n - fd,
       "summary geometry_carried %r != %d" % (der.get("geometry_carried"), n - fd))
    basis = {}
    for r in claims:
        basis[r["basis"]] = basis.get(r["basis"], 0) + 1
    ok(der.get("basis") == basis,
       "summary basis %r != recomputed %r" % (der.get("basis"), basis))
    dem = [r["claim_id"] for r in claims
           if (r.get("derivation") or {}).get("changed")]
    ok(der.get("demotion_count") == len(dem),
       "summary demotion_count %r != %d" % (der.get("demotion_count"), len(dem)))
    ok(list(der.get("demotions") or []) == dem,
       "summary demotions %r != %r" % (der.get("demotions"), dem))

    fbs = sum(1 for r in claims if (r.get("fallback") or {}).get("scored"))
    fbf = sum(1 for r in claims if (r.get("fallback") or {}).get("fired"))
    sfb = summary.get("fallback") or {}
    ok(sfb.get("scored") == fbs,
       "summary fallback.scored %r != %d" % (sfb.get("scored"), fbs))
    ok(sfb.get("flips") == fbf,
       "summary fallback.flips %r != %d" % (sfb.get("flips"), fbf))

    labels = summary.get("gold_labels") or []
    tiers = summary.get("tiers") or []
    is_binary = (header.get("mode") == "binary")
    ok(len(labels) == (2 if is_binary else 3),
       "gold_labels has %d entries for mode %r" % (len(labels),
                                                   header.get("mode")))
    bad_gold = [r["claim_id"] for r in claims
                if gold_index(r.get("gold"), labels, is_binary) < 0]
    ok(not bad_gold, "claims whose gold is not in gold_labels: %r" %
       bad_gold[:8])
    for t in tiers:
        rows = [r for r in claims if r.get("confidence") == t.get("tier")]
        ok(t.get("n") == len(rows),
           "tier %s n %r != %d" % (t.get("tier"), t.get("n"), len(rows)))
        tcorr = sum(1 for r in rows if r.get("correct"))
        ok(t.get("correct") == tcorr,
           "tier %s correct %r != %d" % (t.get("tier"), t.get("correct"), tcorr))
        gold = [0] * len(labels)
        for r in rows:
            gi = gold_index(r.get("gold"), labels, is_binary)
            if gi >= 0:
                gold[gi] += 1
        ok(list(t.get("gold") or []) == gold,
           "tier %s gold %r != %r" % (t.get("tier"), t.get("gold"), gold))
    ok([t.get("tier") for t in tiers] == ["HIGH", "MEDIUM", "LOW"],
       "tiers are not the three calibrated tiers in order")

    pp = summary.get("pluspoints") or {}
    tj = sum((r.get("pluspoints") or {}).get("judged", 0) for r in claims)
    ts = sum((r.get("pluspoints") or {}).get("satisfied", 0) for r in claims)
    tv = sum((r.get("pluspoints") or {}).get("violated", 0) for r in claims)
    ok(pp.get("judged") == tj,
       "summary pluspoints.judged %r != %d" % (pp.get("judged"), tj))
    ok(pp.get("satisfied") == ts,
       "summary pluspoints.satisfied %r != %d" % (pp.get("satisfied"), ts))
    ok(pp.get("violated") == tv,
       "summary pluspoints.violated %r != %d" % (pp.get("violated"), tv))
    dens = [float((r.get("pluspoints") or {}).get("satisfied", 0)) /
            float((r.get("pluspoints") or {}).get("judged", 1))
            for r in claims if (r.get("pluspoints") or {}).get("judged", 0) > 0]
    md = (sum(dens) / len(dens)) if dens else 0.0
    ok(abs(float(pp.get("density", -1)) - round(md, 4)) < 1e-9,
       "summary pluspoints.density %r != %.4f" % (pp.get("density"), round(md, 4)))
    table = pp.get("table") or []
    ok(len(table) == len(PLUSPOINTS), "pluspoint table has %d rows" % len(table))
    ok([row.get("name") for row in table] == PLUSPOINTS,
       "pluspoint table names/order differ from the schema enum")
    ok([row.get("n") for row in table] == list(range(1, len(PLUSPOINTS) + 1)),
       "pluspoint table numbering differs from the schema enum")
    ok(sum(row.get("judged", 0) for row in table) == pp.get("judged"),
       "table judged sum != trailer total")
    ok(sum(row.get("satisfied", 0) for row in table) == pp.get("satisfied"),
       "table satisfied sum != trailer total")
    ok(sum(row.get("violated", 0) for row in table) == pp.get("violated"),
       "table violated sum != trailer total")
    ok(all(row.get("present") == (row.get("judged", 0) >= 1 and
                                  row.get("violated", 0) == 0) for row in table),
       "a table row's `present` flag contradicts its counts")
    nj_union = set()
    for r in claims:
        nj_union |= set((r.get("pluspoints") or {}).get("not_judged") or [])
    nj_expected = {row["name"] for row in table if row.get("judged", 0) == 0}
    ok(nj_expected <= nj_union,
       "table says %r unjudged but no claim record names it" %
       sorted(nj_expected - nj_union))
    ok(pp.get("not_judged_count") ==
       sum(1 for row in table if row.get("judged", 0) == 0),
       "pluspoints.not_judged_count != unjudged table rows")
    ok(pp.get("dropped") == sum((r.get("pluspoints") or {}).get("dropped", 0)
                                for r in claims),
       "pluspoints.dropped != sum of claim drops")

    # ---- 5. cross-artifact: the CSV is the independent delivery ----------
    if csv_path:
        import csv
        with io.open(csv_path, encoding="utf-8", errors="replace",
                     newline="") as fh:
            rows = list(csv.DictReader(fh))
        ok(len(rows) == n, "CSV rows %d != claim records %d" % (len(rows), n))
        bad = 0
        for cr, jr in zip(rows, claims):
            if cr.get("claim_id") != jr.get("claim_id"):
                fails.append("CSV/JSONL claim order differs: %r vs %r" %
                             (cr.get("claim_id"), jr.get("claim_id")))
                bad += 1
                continue
            jf = [f["outpoint"] for f in jr.get("findings") or []]
            pairs = [
                ("verdict", cr.get("verdict"), jr["verdict"]),
                ("basis", cr.get("basis"), jr["basis"]),
                ("confidence", cr.get("confidence"), jr["confidence"]),
                ("correct", cr.get("correct"), "1" if jr["correct"] else "0"),
                ("n_findings", cr.get("n_findings"), str(len(jf))),
                ("findings", cr.get("findings"), "; ".join(jf)),
                ("demoted", cr.get("demoted"),
                 "1" if (jr.get("derivation") or {}).get("changed") else "0"),
            ]
            for name, a, b in pairs:
                if a != b:
                    fails.append("CSV/JSONL %s %s: csv=%r jsonl=%r" %
                                 (cr.get("claim_id"), name, a, b))
                    bad += 1
        ok(bad == 0, "%d CSV/JSONL disagreements" % bad)

    if manifest_path:
        with io.open(manifest_path, encoding="utf-8",
                     errors="replace") as fh:
            lines = [l for l in fh if l.strip()]
        expected = max(0, len(lines) - 1)   # first line is the header
        ok(expected == n, "manifest rows %d != claim records %d" % (expected, n))

    report()
    return 1 if fails else 0


def report():
    print("truth-grades/1 validation: %d checks, %d failures" %
          (checks, len(fails)))
    for f in fails[:40]:
        print("  FAIL  %s" % f)
    if len(fails) > 40:
        print("  ... %d more" % (len(fails) - 40))
    print("RESULT: %s" % ("PASS" if not fails else "FAIL"))


if __name__ == "__main__":
    sys.exit(main(sys.argv))
