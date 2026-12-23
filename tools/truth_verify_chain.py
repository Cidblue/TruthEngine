#!/usr/bin/env python3
# Date: 2026-12-14
# Created: 2026-12-14
# Revised: 2026-12-14
"""
truth_verify_chain.py — TruthEngine end-to-end verification chain.

Hash-chains the KB -> findings -> verdict pipeline:

  Layer 0: manifest.tsv     (input index of claim KBs)
  Layer 1: each .tl KB file (source data per claim)
  Layer 2: verify_results.csv (outpoint findings + verdicts per claim)
  Layer 3: verify_summary.txt (aggregate statistics)

Produces a chain report (JSON) with SHA-256 digests and byte counts for every
file, plus a chain root hash that binds all layers together. Re-running produces
byte-identical output. Zero external dependencies (stdlib only).

Usage:
    python tools/truth_verify_chain.py <manifest.tsv> [--results-dir DIR] [--report PATH]

The manifest.tsv lists one .tl KB path per claim. The results dir must contain
verify_results.csv and verify_summary.txt produced by bin_truth_verify.exe.

Chain binding rules (each layer bound to the layer below):
  - Every .tl KB listed in the manifest must exist and its SHA-256 is recorded.
  - Every claim_id in verify_results.csv must have a corresponding .tl KB.
  - verify_summary.txt aggregate counts must match verify_results.csv rows.
  - chain_root = SHA-256 over the sorted concatenation of all layer digests.

Exit codes:
  0 — chain verified, all digests match
  1 — chain broken (missing file, hash mismatch, count mismatch)
  2 — usage error
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import sys
from collections import Counter
from pathlib import Path


def sha256_file(path: Path) -> str:
    """Return 'sha256:<hexdigest>' for the file at path."""
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return "sha256:" + h.hexdigest()


def file_size(path: Path) -> int:
    return path.stat().st_size


def load_manifest(manifest_path: Path) -> list[str]:
    """Read manifest.tsv, return list of KB paths as written (project-relative)."""
    kb_paths: list[str] = []
    with manifest_path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.reader(f, delimiter="\t")
        next(reader, None)  # skip header
        for row in reader:
            if not row:
                continue
            for cell in row:
                cell = cell.strip().replace("\\", "/")
                if cell.endswith(".tl"):
                    kb_paths.append(cell)
                    break
    return kb_paths


def project_root(manifest_path: Path) -> Path:
    """Return the project root (manifest is at project_root/evals/truth/fever/manifest.tsv)."""
    return manifest_path.parent.parent.parent.parent


def load_results(results_dir: Path) -> list[dict]:
    """Load verify_results.csv, return list of row dicts."""
    results_path = results_dir / "verify_results.csv"
    rows: list[dict] = []
    with results_path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            rows.append(row)
    return rows


def load_summary(results_dir: Path) -> str:
    """Return raw text of verify_summary.txt."""
    return (results_dir / "verify_summary.txt").read_text(encoding="utf-8")


def parse_summary_counts(text: str) -> dict[str, int]:
    """Extract top-level counts from verify_summary.txt header."""
    counts: dict[str, int] = {}
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("claims:"):
            parts = line.split()
            for i, p in enumerate(parts):
                if p == "claims:" and i + 1 < len(parts):
                    counts["claims"] = int(parts[i + 1])
                elif p == "correct:" and i + 1 < len(parts):
                    counts["correct"] = int(parts[i + 1])
    return counts


def chain_root(layer_digests: list[str]) -> str:
    """Compute chain root hash from sorted layer digests."""
    h = hashlib.sha256()
    for d in sorted(layer_digests):
        h.update(d.encode("ascii"))
        h.update(b"\n")
    return "sha256-chain:" + h.hexdigest()


def verify_chain(manifest_path: Path, results_dir: Path) -> dict:
    """Run the full verification chain. Returns report dict; raises ValueError on breakage."""
    base = project_root(manifest_path)

    # --- Layer 0: manifest ---
    manifest_digest = sha256_file(manifest_path)
    manifest_size = file_size(manifest_path)
    kb_rel_paths = load_manifest(manifest_path)

    # --- Layer 1: KB files ---
    kb_entries: list[dict] = []
    seen_claim_ids: set[str] = set()
    for rel in kb_rel_paths:
        kb_path = base / rel
        if not kb_path.exists():
            raise ValueError(f"missing KB file: {rel}")
        stem = kb_path.stem
        claim_id = stem.replace("claim_", "")
        seen_claim_ids.add(claim_id)
        kb_entries.append({
            "path": rel,
            "size": file_size(kb_path),
            "digest": sha256_file(kb_path),
            "claim_id": claim_id,
        })
    kb_entries.sort(key=lambda e: e["path"])
    kb_layer_hash = hashlib.sha256()
    for e in kb_entries:
        kb_layer_hash.update(e["digest"].encode("ascii"))
        kb_layer_hash.update(b"\n")
    kb_layer_digest = "sha256-kb-layer:" + kb_layer_hash.hexdigest()

    # --- Layer 2: results CSV ---
    results_path = results_dir / "verify_results.csv"
    results_digest = sha256_file(results_path)
    results_size = file_size(results_path)
    rows = load_results(results_dir)
    result_claim_ids: set[str] = set()
    verdict_counter: Counter = Counter()
    correct_count = 0
    total_findings = 0
    for row in rows:
        cid = row.get("claim_id", "")
        result_claim_ids.add(cid)
        verdict_counter[row.get("verdict", "UNKNOWN")] += 1
        if row.get("correct", "0") == "1":
            correct_count += 1
        n_findings = row.get("n_findings", "0")
        try:
            total_findings += int(n_findings)
        except ValueError:
            pass

    missing_kb = result_claim_ids - seen_claim_ids
    if missing_kb:
        raise ValueError(f"results reference claims with no KB: {sorted(missing_kb)[:5]}...")
    missing_result = seen_claim_ids - result_claim_ids
    if missing_result:
        raise ValueError(f"KBs have no results: {sorted(missing_result)[:5]}...")

    results_layer_hash = hashlib.sha256()
    results_layer_hash.update(results_digest.encode("ascii"))
    results_layer_hash.update(b"\n")
    for row in sorted(rows, key=lambda r: r.get("claim_id", "")):
        results_layer_hash.update(row.get("claim_id", "").encode("ascii"))
        results_layer_hash.update(b"\n")
        results_layer_hash.update(row.get("verdict", "").encode("ascii"))
        results_layer_hash.update(b"\n")
        results_layer_hash.update(row.get("correct", "0").encode("ascii"))
        results_layer_hash.update(b"\n")
    results_layer_digest = "sha256-results-layer:" + results_layer_hash.hexdigest()

    # --- Layer 3: summary TXT ---
    summary_path = results_dir / "verify_summary.txt"
    summary_digest = sha256_file(summary_path)
    summary_size = file_size(summary_path)
    summary_text = load_summary(results_dir)
    summary_counts = parse_summary_counts(summary_text)

    if "claims" in summary_counts and summary_counts["claims"] != len(rows):
        raise ValueError(
            f"summary claims={summary_counts['claims']} != results rows={len(rows)}"
        )
    if "correct" in summary_counts and summary_counts["correct"] != correct_count:
        raise ValueError(
            f"summary correct={summary_counts['correct']} != results correct={correct_count}"
        )

    summary_layer_hash = hashlib.sha256()
    summary_layer_hash.update(summary_digest.encode("ascii"))
    summary_layer_hash.update(b"\n")
    summary_layer_hash.update(summary_text.encode("utf-8"))
    summary_layer_digest = "sha256-summary-layer:" + summary_layer_hash.hexdigest()

    # --- Chain root ---
    layer_digests = [
        manifest_digest,
        kb_layer_digest,
        results_layer_digest,
        summary_layer_digest,
    ]
    root = chain_root(layer_digests)

    report = {
        "chain_root": root,
        "schema": "truth_verify_chain_v1",
        "layers": {
            "manifest": {
                "path": str(manifest_path),
                "size": manifest_size,
                "digest": manifest_digest,
                "kb_count": len(kb_entries),
            },
            "kb_layer": {
                "digest": kb_layer_digest,
                "kbs": kb_entries,
            },
            "results_layer": {
                "path": str(results_path),
                "size": results_size,
                "digest": results_digest,
                "row_count": len(rows),
                "correct_count": correct_count,
                "verdicts": dict(verdict_counter),
                "total_findings": total_findings,
            },
            "summary_layer": {
                "path": str(summary_path),
                "size": summary_size,
                "digest": summary_digest,
                "counts": summary_counts,
            },
        },
    }
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path, help="manifest.tsv listing .tl KB paths")
    parser.add_argument(
        "--results-dir",
        type=Path,
        default=Path("evals/truth/fever"),
        help="directory containing verify_results.csv and verify_summary.txt",
    )
    parser.add_argument(
        "--report",
        type=Path,
        help="write JSON chain report to this path (default: print to stdout)",
    )
    args = parser.parse_args()

    if not args.manifest.exists():
        print(f"error: manifest not found: {args.manifest}", file=sys.stderr)
        return 2
    if not args.results_dir.is_dir():
        print(f"error: results dir not found: {args.results_dir}", file=sys.stderr)
        return 2

    try:
        report = verify_chain(args.manifest, args.results_dir)
    except ValueError as exc:
        print(f"CHAIN BROKEN: {exc}", file=sys.stderr)
        return 1

    text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(text, encoding="utf-8")
    print(text)
    print(f"CHAIN OK: root={report['chain_root']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())