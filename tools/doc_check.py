#!/usr/bin/env python3
# Date: 2027-01-01
# Created: 2027-01-01
# Revised: 2027-01-01
"""TruthEngine doc-stat drift checker.

Usage, from the project root:

    python tools/doc_check.py [--no-engine]

Reads the real sources and scans the current-state docs. It prints only the
lines whose numbers disagree with the sources:
  - engine test count: bin_truth_engine_test.exe output
  - sem_synonymy: bin_sem_synonymy_test.exe output + TSV pair/term counts
  - FEVER: evals/truth/fever/verify_summary.txt
  - HalluMix: evals/truth/hallumix/verify_summary.txt

Known superseded receipts and dated historical lines are not flagged.
Exit code 0 = no mismatches, 1 = mismatches.
"""

import csv
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

DOCS = [
    "AGENTS.md",
    "CLAUDE.md",
    "include/AGENTS.md",
    "src/AGENTS.md",
    "tools/AGENTS.md",
    "docs/memory/CURRENT_STATUS.md",
    "docs/TruthEngine_Manifest.md",
    "docs/TruthEngine_Design.md",
    "docs/TruthEngine_Pipelines.md",
    "docs/OPERATIONS.md",
    "docs/Harness-Loop-Graph.md",
    "docs/Architecture_Report.md",
    "evals/AGENTS.md",
    "evals/current/TruthEngine_Program.md",
    "evals/truth/fever/AGENTS.md",
]

# Known superseded receipts. Never flagged.
OLD_ENGINE = {16, 50, 60, 68, 100, 115, 126, 129, 148, 182, 208, 221, 235,
              275, 282, 293, 313, 326, 332}
OLD_TERMS = {265, 1865, 1869, 1871}
OLD_FEVER_FRAC = {"0/60", "16/60", "32/60", "43/60", "56/60", "58/60", "59/60", "60/60"}
OLD_FEVER_PCT = {71.67, 91.67, 93.33, 96.67}
OLD_HALLU_FRAC = {"0/12", "3/12", "9/12", "10/12", "12/12"}
OLD_HALLU_PCT = {71.67, 83.33, 100.0}
OLD_PAIRS = {(199, 184)}

# Dated historical lines (month + day) and superseded wording.
HIST = re.compile(
    r"\b(?:Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Sept|Oct|Nov|Dec)[a-z]*\.?\s+\d"
    r"|supersed|label-aware|historical|earlier|prior|previous|former|previously"
    r"|\br3\d\b|before Target",
    re.I,
)


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8", errors="replace")


def run_exe(name):
    p = subprocess.run([str(ROOT / name)], cwd=ROOT, capture_output=True, text=True)
    return p.stdout


def parse_summary(rel):
    text = read(rel)
    m = re.search(r"claims:\s*(\d+)\s+correct:\s*(\d+)\s+accuracy:\s*([\d.]+)", text)
    if not m:
        raise SystemExit("cannot parse " + rel)
    claims, correct = int(m.group(1)), int(m.group(2))
    return claims, correct, round(correct / claims * 100, 2)


def main():
    problems = []
    sources = []
    no_engine = "--no-engine" in sys.argv[1:]

    # Source: sem_synonymy TSV (pairs + terms).
    rows = list(csv.reader(read("evals/truth/sem_synonymy_data.tsv").splitlines(), delimiter="\t"))[1:]
    pos = sum(1 for r in rows if len(r) >= 3 and r[2] == "1")
    neg = sum(1 for r in rows if len(r) >= 3 and r[2] == "0")
    n_terms = len({t for r in rows for t in r[:2] if t})

    # Source: sem_synonymy test (terms + failures).
    sem_out = run_exe("bin_sem_synonymy_test.exe")
    m = re.search(r"vocabulary:\s*(\d+)\s+terms", sem_out)
    sem_terms = int(m.group(1)) if m else None
    m = re.search(r"===\s*(\d+)\s+failures\s*===", sem_out)
    sem_fail = int(m.group(1)) if m else None
    if sem_terms != n_terms:
        sources.append("SOURCE mismatch: TSV terms %d != sem test terms %s" % (n_terms, sem_terms))

    # Source: engine test binary.
    engine = None
    if no_engine:
        m = re.search(r"(\d+)\s+passed,\s*(\d+)\s+failed", read("archive/build-artifacts/test_bg.txt"))
        if m:
            engine = int(m.group(1))
            sources.append("NOTE: engine check uses archived output (--no-engine)")
    else:
        out = run_exe("bin_truth_engine_test.exe")
        m = re.search(r"(\d+)\s+passed,\s*(\d+)\s+failed", out)
        if not m:
            raise SystemExit("cannot parse bin_truth_engine_test.exe output")
        engine = int(m.group(1))

    # Sources: benchmark receipts.
    f_claims, f_correct, f_pct = parse_summary("evals/truth/fever/verify_summary.txt")
    h_claims, h_correct, h_pct = parse_summary("evals/truth/hallumix/verify_summary.txt")

    def skip_line(line):
        return bool(HIST.search(line)) or line.lstrip().startswith("| 20")

    def add(path, lineno, label, got, want):
        problems.append("%s:%d: %s: found %s, expected %s" % (path, lineno, label, got, want))

    for rel in DOCS:
        path = ROOT / rel
        if not path.exists():
            sources.append("missing doc: " + rel)
            continue
        for lineno, line in enumerate(read(rel).splitlines(), 1):
            low = line.lower()

            # Engine test count (only on lines that mention the engine test).
            if engine is not None and ("engine test" in low or "engine acceptance" in low
                                       or "truth_engine" in low):
                for m in re.finditer(r"engine[^.;\n]{0,40}?(\d+)\s*/\s*(\d+)", line, re.I):
                    a, b = int(m.group(1)), int(m.group(2))
                    if (a, b) != (engine, engine) and not (a == b and a in OLD_ENGINE):
                        if not skip_line(line):
                            add(rel, lineno, "engine tests", "%d/%d" % (a, b), "%d/%d" % (engine, engine))
                for m in re.finditer(r"(?:passes?|target:?)\s*\**(\d+)\s*/\s*(\d+)", line, re.I):
                    a, b = int(m.group(1)), int(m.group(2))
                    if (a, b) != (engine, engine) and not (a == b and a in OLD_ENGINE):
                        if not skip_line(line):
                            add(rel, lineno, "engine tests", "%d/%d" % (a, b), "%d/%d" % (engine, engine))
                for m in re.finditer(r"(\d+)\s*/\s*(\d+)\s+(?:engine\s+)?(?:acceptance\s+)?(?:tests?|checks?)\b", line, re.I):
                    a, b = int(m.group(1)), int(m.group(2))
                    if (a, b) != (engine, engine) and not (a == b and a in OLD_ENGINE):
                        if not skip_line(line):
                            add(rel, lineno, "engine tests", "%d/%d" % (a, b), "%d/%d" % (engine, engine))
                for m in re.finditer(r"\((\d+)\s+checks?\)", line):
                    a = int(m.group(1))
                    if a != engine and a not in OLD_ENGINE and not skip_line(line):
                        add(rel, lineno, "engine checks", a, engine)
                for m in re.finditer(r"(\d+)\s+passed,\s*(\d+)\s+failed", line):
                    a, b = int(m.group(1)), int(m.group(2))
                    if (a, b) != (engine, 0) and not (b == 0 and a in OLD_ENGINE):
                        if not skip_line(line):
                            add(rel, lineno, "engine passed/failed", "%d passed, %d failed" % (a, b),
                                "%d passed, 0 failed" % engine)

            # sem_synonymy term count and pair counts.
            for m in re.finditer(r"(\d+)\s+terms?\b|(\d+)-term\b", line):
                a = int(m.group(1) or m.group(2))
                if a != n_terms and a not in OLD_TERMS and not skip_line(line):
                    add(rel, lineno, "sem_synonymy terms", a, n_terms)
            for m in re.finditer(r"(\d+)\s+positive\s*\+\s*(\d+)\s+negative\s+pairs", line):
                p = (int(m.group(1)), int(m.group(2)))
                if p != (pos, neg) and p not in OLD_PAIRS and not skip_line(line):
                    add(rel, lineno, "sem_synonymy pairs", "%d positive + %d negative" % p,
                        "%d positive + %d negative" % (pos, neg))

            # sem_synonymy failure count.
            if sem_fail is not None and sem_out and ("sem" in low or "synonymy" in low):
                for m in re.finditer(r"(\d+)\s+failures?\b", line):
                    a = int(m.group(1))
                    if a != sem_fail and not skip_line(line):
                        add(rel, lineno, "sem_synonymy failures", a, sem_fail)

            # FEVER (uppercase word; excludes model names like ...-fever-anli).
            if "FEVER" in line or "blind" in low:
                for m in re.finditer(r"(\d+)\s*/\s*(\d+)", line):
                    a, b = int(m.group(1)), int(m.group(2))
                    if b != f_claims:
                        continue
                    val = "%d/%d" % (a, b)
                    if (a, b) != (f_correct, f_claims) and val not in OLD_FEVER_FRAC:
                        if not skip_line(line):
                            add(rel, lineno, "FEVER", val, "%d/%d" % (f_correct, f_claims))
                for m in re.finditer(r"(?:FEVER|blind)[^.;\n]{0,60}?(\d+\.\d+)%", line):
                    v = float(m.group(1))
                    if v != f_pct and v not in OLD_FEVER_PCT and not skip_line(line):
                        add(rel, lineno, "FEVER accuracy %", v, f_pct)

            # HalluMix.
            if "hallumix" in low:
                for m in re.finditer(r"(\d+)\s*/\s*(\d+)", line):
                    a, b = int(m.group(1)), int(m.group(2))
                    if b != h_claims:
                        continue
                    val = "%d/%d" % (a, b)
                    if (a, b) != (h_correct, h_claims) and val not in OLD_HALLU_FRAC:
                        if not skip_line(line):
                            add(rel, lineno, "HalluMix", val, "%d/%d" % (h_correct, h_claims))
                for m in re.finditer(r"HalluMix[^.;\n]{0,60}?(\d+\.\d+)%", line, re.I):
                    v = float(m.group(1))
                    if v != h_pct and v not in OLD_HALLU_PCT and not skip_line(line):
                        add(rel, lineno, "HalluMix accuracy %", v, h_pct)

    for s in sources:
        print(s)
    for p in problems:
        print(p)
    if problems:
        print("%d mismatch(es)" % len(problems))
        return 1
    print("doc_check: OK - %d docs, 0 mismatches (engine %s, terms %d, FEVER %d/%d, HalluMix %d/%d)"
          % (len(DOCS), engine if engine is not None else "skipped", n_terms,
             f_correct, f_claims, h_correct, h_claims))
    return 0


if __name__ == "__main__":
    sys.exit(main())
