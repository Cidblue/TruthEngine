#!/usr/bin/env python3
# Date: 2027-01-01
# Created: 2027-01-01
# Revised: 2027-01-01
"""Target 11 - marginal contribution per detector on real data.

Usage, from the project root:

    python tools/detector_marginal.py [--out-dir evals/truth/detector_marginal]

Runs bin_truth_verify.exe on FEVER (3-way) and HalluMix (--binary) twice:
first with all detectors enabled (baseline), then once per detector with
`--disable "<outpoint name>"` (leave-one-out). For each detector it records:

  - findings on real data (count across claims, and claims with >=1 finding)
  - accuracy with the detector enabled vs disabled
  - accuracy delta (percentage points), net correct, fixed/broken claims,
    and verdict-changed claims

Classification (user rule, 2027-01-01):
  - PARKED: 0 findings on both real corpora (no measured real-data
    contribution yet). Never cut. Reason + path recorded in the report.
  - ACTIVE: >=1 finding on real data. Its verdict marginal (accuracy delta
    when disabled) is recorded as measured.

Stdlib only. Writes CSV + summary TXT to --out-dir.
"""

import argparse
import csv
import os
import subprocess
import sys
import tempfile

FEVER_MANIFEST = "evals/truth/fever/manifest.tsv"
HALLU_MANIFEST = "evals/truth/hallumix/manifest.tsv"
EXE = "./bin_truth_verify.exe"

# The 14 Data Series outpoint detectors (exact finding names, design doc §4.4).
OUTPOINTS = [
    ("1", "Omitted Data"),
    ("2", "Altered Sequence"),
    ("3", "Dropped Time"),
    ("4", "Falsehood"),
    ("5", "Altered Importance"),
    ("6", 'Assumed "Identities" Not Identical'),
    ("7", 'Assumed "Similarities" Not Similar'),
    ("8", "Assumed Differences Not Different"),
    ("9", "Wrong Target"),
    ("10", "Wrong Source"),
    ("11", "Contrary Facts"),
    ("12", "Added Time"),
    ("13", "Added Inapplicable Data"),
    ("14", "Incorrectly Included Datum"),
]
# Auxiliary provenance/grounding detectors (not one of the 14 outpoints).
AUX = ["Provenance Chain", "Fact Time", "Nested Provenance"]

BENCHMARKS = [
    {"name": "FEVER", "manifest": FEVER_MANIFEST, "extra": []},
    {"name": "HalluMix", "manifest": HALLU_MANIFEST, "extra": ["--binary"]},
]


def run_verify(manifest, extra, disabled, tmpdir, tag):
    rpath = os.path.join(tmpdir, tag + "_results.csv")
    spath = os.path.join(tmpdir, tag + "_summary.txt")
    cmd = [EXE] + list(extra)
    if disabled:
        cmd += ["--disable", disabled]
    cmd += [manifest, rpath, spath]
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode != 0:
        raise SystemExit("verify failed for %s: %s\n%s" % (tag, cmd, p.stderr[-500:]))
    rows = []
    with open(rpath, encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f):
            rows.append(row)
    return rows


def summarize_rows(rows):
    n = len(rows)
    correct = sum(1 for r in rows if str(r.get("correct", "0")) == "1")
    return n, correct, correct / n if n else 0.0


def detector_hits(rows, name):
    """Return (total findings, claims with >=1 finding) for a detector name.

    Counts occurrences in the findings column as text (CSV quoting can be
    irregular for names that contain quotes, so parse defensively)."""
    total = 0
    claims = 0
    for r in rows:
        text = r.get("findings", "") or ""
        c = text.count(name)
        if c:
            total += c
            claims += 1
    return total, claims


def measure(bench, tmpdir):
    manifest, extra = bench["manifest"], bench["extra"]
    base = run_verify(manifest, extra, None, tmpdir, bench["name"] + "_base")
    # Determinism check: a second full run must match the baseline.
    base2 = run_verify(manifest, extra, None, tmpdir, bench["name"] + "_base2")
    n, k, acc = summarize_rows(base)
    n2, k2, _ = summarize_rows(base2)
    det_ok = ([(r["claim_id"], r["verdict"], r["correct"]) for r in base]
              == [(r["claim_id"], r["verdict"], r["correct"]) for r in base2])
    print("%s baseline: %d/%d = %.4f (deterministic: %s)"
          % (bench["name"], k, n, acc, det_ok))

    base_by_id = {r["claim_id"]: r for r in base}
    out = []
    for kind, items in (("outpoint", OUTPOINTS), ("aux", [(None, a) for a in AUX])):
        for num, name in items:
            dis = run_verify(manifest, extra, name, tmpdir,
                             "%s_dis_%s" % (bench["name"], num or name.replace(" ", "_")))
            nd, kd, accd = summarize_rows(dis)
            findings, claims = detector_hits(base, name)
            changed = 0
            fixed = 0
            broken = 0
            for r in dis:
                b = base_by_id.get(r["claim_id"])
                if b is None:
                    continue
                if b["verdict"] != r["verdict"]:
                    changed += 1
                if b["correct"] == "0" and r["correct"] == "1":
                    fixed += 1
                if b["correct"] == "1" and r["correct"] == "0":
                    broken += 1
            out.append({
                "benchmark": bench["name"],
                "kind": kind,
                "num": num or "",
                "detector": name,
                "findings": findings,
                "claims_with": claims,
                "accuracy_base": round(acc, 6),
                "accuracy_disabled": round(accd, 6),
                "delta_pp": round((accd - acc) * 100.0, 2),
                "net_correct": kd - k,
                "fixed": fixed,
                "broken": broken,
                "verdict_changed": changed,
                "status": "ACTIVE" if findings > 0 else "PARKED",
            })
    return k, n, acc, det_ok, out


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out-dir", default="evals/truth/detector_marginal")
    args = ap.parse_args(argv)
    os.makedirs(args.out_dir, exist_ok=True)

    all_rows = {}
    meta = {}
    with tempfile.TemporaryDirectory() as tmpdir:
        for bench in BENCHMARKS:
            k, n, acc, det_ok, rows = measure(bench, tmpdir)
            all_rows[bench["name"]] = rows
            meta[bench["name"]] = (k, n, acc, det_ok)

    fields = ["benchmark", "kind", "num", "detector", "findings", "claims_with",
              "accuracy_base", "accuracy_disabled", "delta_pp", "net_correct",
              "fixed", "broken", "verdict_changed", "status"]
    for name, rows in all_rows.items():
        path = os.path.join(args.out_dir, name.lower() + "_marginal.csv")
        with open(path, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, fieldnames=fields)
            w.writeheader()
            w.writerows(rows)

    # Summary text.
    lines = ["Target 11 - marginal contribution per detector (real data)",
             "seed/exe: ./bin_truth_verify.exe (frozen build)",
             ""]
    for name in all_rows:
        k, n, acc, det_ok = meta[name]
        lines.append("%s baseline: %d/%d = %.4f  deterministic=%s"
                     % (name, k, n, acc, det_ok))
    lines.append("")
    for name in all_rows:
        lines.append("=== %s ===" % name)
        lines.append("%-4s %-38s %6s %7s %8s %8s %7s"
                     % ("#", "detector", "find", "claims", "acc_full", "acc_off", "delta"))
        for r in all_rows[name]:
            if r["kind"] != "outpoint":
                continue
            lines.append("%-4s %-38s %6d %7d %8.4f %8.4f %+6.2fpp %s"
                         % (r["num"], r["detector"], r["findings"], r["claims_with"],
                            r["accuracy_base"], r["accuracy_disabled"], r["delta_pp"],
                            r["status"]))
        lines.append("Auxiliary:")
        for r in all_rows[name]:
            if r["kind"] == "outpoint":
                continue
            lines.append("     %-38s %6d %7d %8.4f %8.4f %+6.2fpp %s"
                         % (r["detector"], r["findings"], r["claims_with"],
                            r["accuracy_base"], r["accuracy_disabled"], r["delta_pp"],
                            r["status"]))
        lines.append("")
    text = "\n".join(lines) + "\n"
    with open(os.path.join(args.out_dir, "summary.txt"), "w", encoding="utf-8") as f:
        f.write(text)
    print(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
