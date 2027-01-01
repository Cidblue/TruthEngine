#!/usr/bin/env python3
# Date: 2027-01-01
# Created: 2027-01-01
# Revised: 2027-01-01
"""Target 10 - baseline comparison experiment (FEVER).

Subcommands, run from the project root:

    python tools/fever_baseline.py split --seed 20270101 --n-per-label 194
    python tools/fever_baseline.py freeze
    python tools/fever_baseline.py run --model MoritzLaurer/DeBERTa-v3-base-mnli-fever-anli

split
  Builds the held-out FEVER split from evals/truth/fever/paper_dev.jsonl and
  the local wiki-pages.zip. The 60 dev claim ids (subset.jsonl) are excluded.
  Candidate pool:
    - SUPPORTS / REFUTES claims whose gold evidence pages all exist in the
      local wiki dump (evidence text resolved from the dump, page=None rows
      skipped, same rule as truth_fever.py resolve);
    - NOT ENOUGH INFO claims whose claim text matches a local page title
      (entity retrieval, same rule as truth_fever.py retrieve_nei_evidence).
  Takes --n-per-label claims per label with random.Random(seed). Writes the
  blind evidence file, the gold file, and split metadata to
  evals/truth/fever/baseline/.

freeze
  Writes FREEZE.json: SHA-256 of the code, data, and threshold-bearing files
  that the experiment depends on, plus the git HEAD.

run
  Scores every claim with an off-the-shelf NLI model (premise = evidence
  sentences, hypothesis = claim). Argmax map: entailment -> SUPPORTS,
  contradiction -> REFUTES, neutral -> NOT ENOUGH INFO. A confidence
  threshold t (max prob < t -> NOT ENOUGH INFO) is tuned on the 60-claim dev
  subset only, then applied to the held-out split. Writes result CSV and
  summary TXT for both sets: accuracy with Wilson 95% CI, per-label accuracy,
  abstention rates, reliability bins, and (dev only) the symbolic-engine
  comparison read from evals/truth/fever/verify_results.csv.

External dependency: torch + transformers, imported only by `run`. The other
Layer 3 tools stay stdlib-only. All communication with Layer 2 is file-based.

Reproduce (after `split` and `freeze`):
    python tools/fever_baseline.py run
"""

import argparse
import csv
import hashlib
import io
import json
import math
import os
import random
import re
import subprocess
import sys
import zipfile

FEVER_DIR = os.path.join("evals", "truth", "fever")
BASE_DIR = os.path.join(FEVER_DIR, "baseline")
PAPER_DEV = os.path.join(FEVER_DIR, "paper_dev.jsonl")
WIKI_ZIP = os.path.join(FEVER_DIR, "wiki-pages.zip")
SUBSET = os.path.join(FEVER_DIR, "subset.jsonl")
SUBSET_EVIDENCE_BLIND = os.path.join(FEVER_DIR, "subset_evidence_blind.json")
SUBSET_GOLD = os.path.join(FEVER_DIR, "subset_gold.json")
VERIFY_RESULTS = os.path.join(FEVER_DIR, "verify_results.csv")

HELDOUT_EVIDENCE = os.path.join(BASE_DIR, "heldout_evidence.json")
HELDOUT_GOLD = os.path.join(BASE_DIR, "heldout_gold.json")
SPLIT_META = os.path.join(BASE_DIR, "split_meta.json")
FREEZE_JSON = os.path.join(BASE_DIR, "FREEZE.json")
FREEZE_FILES = [
    "src/truth_verify.c",
    "src/truth_engine.c",
    "src/sem_synonymy.c",
    "include/truth_engine.h",
    "evals/truth/sem_synonymy_data.tsv",
    "evals/truth/fever/subset.jsonl",
    "evals/truth/fever/subset_evidence_blind.json",
    "evals/truth/fever/subset_gold.json",
    "evals/truth/fever/extracted_claims.json",
    "evals/truth/fever/manifest.tsv",
    "evals/truth/fever/verify_results.csv",
    "evals/truth/fever/verify_summary.txt",
    "evals/truth/fever/paper_dev.jsonl",
    "evals/truth/fever/wiki-pages.zip",
    "tools/truth_fever.py",
    "tools/truth_verify_chain.py",
    "tools/fever_baseline.py",
]
LABELS = ("SUPPORTS", "REFUTES", "NOT ENOUGH INFO")


# ------------------------------------------------------------------ #
# helpers
# ------------------------------------------------------------------ #

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return "sha256:" + h.hexdigest()


def page_key(s):
    k = re.sub(r"[\-_]?LRB[\-_]?", "", str(s), flags=re.IGNORECASE)
    k = re.sub(r"[\-_]?RRB[\-_]?", "", k, flags=re.IGNORECASE)
    return re.sub(r"[^a-z0-9]", "", k.lower())


def entity_candidates(claim_text):
    out = []
    for m in re.finditer(r"\b[A-Z][a-zA-Z'\-]+(?:\s+[A-Z][a-zA-Z'\-]+)*\b", claim_text):
        if len(m.group(0)) >= 3:
            out.append(m.group(0))
    for m in re.finditer(r"\b([A-Z][a-zA-Z'\-]{4,})\b", claim_text):
        if m.group(1) not in out:
            out.append(m.group(1))
    return out


def read_wiki_pages():
    """page_name -> {sent_idx: text} from the local wiki-pages.zip."""
    pages = {}
    with zipfile.ZipFile(WIKI_ZIP) as zf:
        for name in zf.namelist():
            if not name.endswith(".jsonl"):
                continue
            with zf.open(name) as raw:
                for line in io.TextIOWrapper(raw, encoding="latin-1"):
                    line = line.strip().lstrip("\ufeff")
                    if not line.startswith("{"):
                        continue
                    obj = json.loads(line)
                    sents = {}
                    for part in str(obj.get("lines", "")).split("\n"):
                        if "\t" in part:
                            idx, text = part.split("\t", 1)
                            try:
                                sents[int(idx)] = text
                            except ValueError:
                                pass
                    pages[obj["id"]] = sents
    return pages


def strip_ner(text):
    if not text:
        return ""
    return text.split("\t", 1)[0].strip()


def evidence_sentences(record):
    out = []
    for grp in record.get("evidence_groups", []):
        for s in grp:
            t = strip_ner(s.get("text", ""))
            if t and t not in out:
                out.append(t)
    return out


def wilson(k, n, z=1.959963984540054):
    if n == 0:
        return (0.0, 0.0)
    p = k / n
    den = 1 + z * z / n
    center = (p + z * z / (2 * n)) / den
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / den
    return (max(0.0, center - half), min(1.0, center + half))


def newcombe(k1, n1, k2, n2):
    """Difference of two proportions, Newcombe method 10, 95% CI."""
    p1, p2 = k1 / n1, k2 / n2
    l1, u1 = wilson(k1, n1)
    l2, u2 = wilson(k2, n2)
    d = p1 - p2
    lo = d - math.sqrt((p1 - l1) ** 2 + (u2 - p2) ** 2)
    hi = d + math.sqrt((u1 - p1) ** 2 + (p2 - l2) ** 2)
    return d, lo, hi


def pct(x):
    return "%.2f%%" % (100.0 * x)


# ------------------------------------------------------------------ #
# split
# ------------------------------------------------------------------ #

def cmd_split(args):
    with open(SUBSET, encoding="utf-8") as f:
        subset_ids = {json.loads(line)["id"] for line in f}
    pages = read_wiki_pages()
    page_keys = {page_key(p): p for p in pages}

    pools = {lab: [] for lab in LABELS}
    with open(PAPER_DEV, encoding="utf-8") as f:
        for line in f:
            d = json.loads(line)
            if d["id"] in subset_ids:
                continue
            gold_pages = set()
            for grp in (d.get("evidence") or []):
                for ev in grp:
                    if ev and ev[2]:
                        gold_pages.add(ev[2])
            if gold_pages:
                if not gold_pages <= set(pages):
                    continue
                groups = []
                for grp in (d.get("evidence") or []):
                    g = []
                    for ev in grp:
                        if not ev or ev[2] is None:
                            continue
                        text = pages.get(ev[2], {}).get(ev[3])
                        if text is not None:
                            g.append({"page": ev[2], "sent": ev[3], "text": text})
                    if g:
                        groups.append(g)
                if groups:
                    pools[d["label"]].append({
                        "id": d["id"], "claim": d["claim"], "evidence_groups": groups,
                        "label": d["label"],
                    })
            else:
                # NEI: entity-based retrieval from claim text (Target 4 rule).
                got = []
                for cand in entity_candidates(d["claim"]):
                    ck = page_key(cand)
                    for pk, pname in page_keys.items():
                        if ck and (ck == pk or ck in pk or pk in ck):
                            if pname not in got:
                                got.append(pname)
                    if len(got) >= 3:
                        break
                if not got:
                    continue
                groups = []
                for pname in got[:3]:
                    sents = pages[pname]
                    g = [{"page": pname, "sent": i, "text": sents[i]}
                         for i in sorted(sents)[:2]]
                    if g:
                        groups.append(g)
                if groups:
                    pools[d["label"]].append({
                        "id": d["id"], "claim": d["claim"], "evidence_groups": groups,
                        "label": d["label"],
                    })

    rng = random.Random(args.seed)
    picked = []
    counts = {}
    for lab in LABELS:
        pool = pools[lab]
        pool.sort(key=lambda r: r["id"])
        rng.shuffle(pool)
        take = pool[: args.n_per_label]
        picked.extend(take)
        counts[lab] = {"available": len(pool), "taken": len(take)}

    os.makedirs(BASE_DIR, exist_ok=True)
    # Blind evidence file: no label field.
    blind = [{"id": r["id"], "claim": r["claim"], "evidence_groups": r["evidence_groups"]}
             for r in picked]
    with open(HELDOUT_EVIDENCE, "w", encoding="utf-8") as f:
        json.dump(blind, f, ensure_ascii=False, indent=1)
    # Gold file: id -> label only.
    gold_list = [{"id": r["id"], "label": r["label"]} for r in picked]
    with open(HELDOUT_GOLD, "w", encoding="utf-8") as f:
        json.dump(gold_list, f, ensure_ascii=False, indent=1)
    meta = {
        "seed": args.seed,
        "n_per_label": args.n_per_label,
        "total": len(picked),
        "counts": counts,
        "excluded": "subset.jsonl (60 dev claim ids)",
        "wiki_zip_sha256": sha256_file(WIKI_ZIP),
        "paper_dev_sha256": sha256_file(PAPER_DEV),
        "nei_retrieval": "entity title match on local wiki pages; first 2 sentences per page, max 3 pages",
        "gold_evidence": "all gold evidence pages present in local wiki dump; page=None rows skipped",
    }
    with open(SPLIT_META, "w", encoding="utf-8") as f:
        json.dump(meta, f, ensure_ascii=False, indent=1)
    print("held-out split: %d claims -> %s" % (len(picked), BASE_DIR))
    for lab in LABELS:
        c = counts[lab]
        print("  %-15s available=%d taken=%d" % (lab, c["available"], c["taken"]))
    return 0


# ------------------------------------------------------------------ #
# freeze
# ------------------------------------------------------------------ #

def cmd_freeze(args):
    os.makedirs(BASE_DIR, exist_ok=True)
    files = {}
    for rel in FREEZE_FILES:
        if os.path.exists(rel):
            files[rel] = {"sha256": sha256_file(rel), "bytes": os.path.getsize(rel)}
        else:
            files[rel] = {"missing": True}
    try:
        head = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    except Exception:
        head = None
    doc = {
        "date": "2027-01-01",
        "git_head": head,
        "note": "Thresholds are constants inside the hashed source files (e.g. tsyn in src/truth_verify.c).",
        "files": files,
    }
    with open(FREEZE_JSON, "w", encoding="utf-8") as f:
        json.dump(doc, f, indent=1, sort_keys=True)
    print("wrote", FREEZE_JSON)
    return 0


# ------------------------------------------------------------------ #
# NLI baseline
# ------------------------------------------------------------------ #

def score_records(model_name, records, batch_size=8):
    import torch
    from transformers import AutoTokenizer, AutoModelForSequenceClassification
    tok = AutoTokenizer.from_pretrained(model_name)
    model = AutoModelForSequenceClassification.from_pretrained(model_name)
    model.eval()
    idx = {}
    for i, lab in model.config.id2label.items():
        l = str(lab).lower()
        if "entail" in l:
            idx["ent"] = i
        elif "contra" in l:
            idx["con"] = i
        elif "neutral" in l:
            idx["neu"] = i
    if len(idx) != 3:
        raise SystemExit("model labels not recognised: %s" % model.config.id2label)

    pairs = []
    for r in records:
        premise = " ".join(evidence_sentences(r))
        pairs.append((premise, r["claim"]))
    out = []
    for i in range(0, len(pairs), batch_size):
        batch = pairs[i:i + batch_size]
        enc = tok([p[0] for p in batch], [p[1] for p in batch],
                  return_tensors="pt", padding=True, truncation=True, max_length=512)
        with torch.no_grad():
            logits = model(**enc).logits
        for probs in torch.softmax(logits, dim=-1).tolist():
            out.append({
                "p_entail": probs[idx["ent"]],
                "p_neutral": probs[idx["neu"]],
                "p_contradict": probs[idx["con"]],
            })
        print("  scored %d/%d" % (min(i + batch_size, len(pairs)), len(pairs)), flush=True)
    return out


NLI_TO_VERDICT = {
    "p_entail": "SUPPORTS",
    "p_contradict": "REFUTES",
    "p_neutral": "NOT ENOUGH INFO",
}


def predict(probs, threshold):
    best = max(NLI_TO_VERDICT, key=lambda k: probs[k])
    conf = probs[best]
    if conf < threshold:
        return "NOT ENOUGH INFO", conf
    return NLI_TO_VERDICT[best], conf


def tune_threshold(rows, gold):
    best = (None, -1.0)
    for i in range(0, 96, 5):
        t = i / 100.0
        correct = 0
        for r, g in zip(rows, gold):
            v, _ = predict(r, t)
            correct += int(v == g)
        acc = correct / len(rows)
        if acc > best[1] + 1e-12:
            best = (t, acc)
    return best[0], best[1]


def build_rows(probs_list, gold_list, threshold):
    rows = []
    for probs, gold in zip(probs_list, gold_list):
        verdict, conf = predict(probs, threshold)
        rows.append({
            "gold": gold,
            "verdict": verdict,
            "correct": int(verdict == gold),
            "confidence": conf,
            "p_entail": probs["p_entail"],
            "p_neutral": probs["p_neutral"],
            "p_contradict": probs["p_contradict"],
        })
    return rows


def summarize(title, rows, threshold, extra=()):
    n = len(rows)
    k = sum(r["correct"] for r in rows)
    lo, hi = wilson(k, n)
    lines = [
        title,
        "threshold: max_prob < %.2f -> NOT ENOUGH INFO" % threshold,
        "",
        "claims: %d  correct: %d  accuracy: %.4f  Wilson95: [%.4f, %.4f]" % (n, k, k / n, lo, hi),
        "",
        "Per gold label:",
    ]
    for lab in LABELS:
        sub = [r for r in rows if r["gold"] == lab]
        if not sub:
            continue
        nl = len(sub)
        kl = sum(r["correct"] for r in sub)
        l2, h2 = wilson(kl, nl)
        dist = {v: sum(1 for r in sub if r["verdict"] == v) for v in ("SUPPORTS", "REFUTES", "NOT ENOUGH INFO")}
        lines.append("  %-15s n=%3d correct=%3d acc=%.4f CI=[%.4f, %.4f]  [SUPPORTS=%d REFUTES=%d NEI=%d]"
                     % (lab, nl, kl, kl / nl, l2, h2, dist["SUPPORTS"], dist["REFUTES"], dist["NOT ENOUGH INFO"]))
    # Abstention (verdict == NOT ENOUGH INFO).
    abst = sum(1 for r in rows if r["verdict"] == "NOT ENOUGH INFO")
    nei = [r for r in rows if r["gold"] == "NOT ENOUGH INFO"]
    non = [r for r in rows if r["gold"] != "NOT ENOUGH INFO"]
    nei_abst = sum(1 for r in nei if r["verdict"] == "NOT ENOUGH INFO")
    non_abst = sum(1 for r in non if r["verdict"] == "NOT ENOUGH INFO")
    lines += [
        "",
        "Abstention (verdict NOT ENOUGH INFO):",
        "  overall: %d/%d = %s" % (abst, n, pct(abst / n)),
        "  gold NEI abstention rate: %d/%d = %s" % (nei_abst, len(nei), pct(nei_abst / len(nei)) if nei else "n/a"),
        "  gold SUPPORTS/REFUTES wrongly abstained: %d/%d = %s"
        % (non_abst, len(non), pct(non_abst / len(non)) if non else "n/a"),
    ]
    # Reliability bins on max prob.
    bins = [(0.0, 0.4), (0.4, 0.6), (0.6, 0.8), (0.8, 1.01)]
    lines += ["", "Confidence calibration (max prob bins):",
              "  bin            n    mean_conf  accuracy"]
    ece = 0.0
    for lo_b, hi_b in bins:
        sub = [r for r in rows if lo_b <= r["confidence"] < hi_b]
        if not sub:
            lines.append("  [%.1f,%.1f)     0       -         -" % (lo_b, min(hi_b, 1.0)))
            continue
        mb = len(sub)
        mc = sum(r["confidence"] for r in sub) / mb
        acc = sum(r["correct"] for r in sub) / mb
        ece += (mb / n) * abs(acc - mc)
        lines.append("  [%.1f,%.1f)  %4d      %.4f    %.4f" % (lo_b, min(hi_b, 1.0), mb, mc, acc))
    lines.append("  expected calibration error (ECE): %.4f" % ece)
    lines += list(extra)
    return "\n".join(lines) + "\n"


def write_csv(path, rows, ids):
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["claim_id", "gold", "verdict", "correct", "confidence",
                    "p_entail", "p_neutral", "p_contradict"])
        for cid, r in zip(ids, rows):
            w.writerow([cid, r["gold"], r["verdict"], r["correct"],
                        "%.4f" % r["confidence"], "%.4f" % r["p_entail"],
                        "%.4f" % r["p_neutral"], "%.4f" % r["p_contradict"]])


def symbolic_rows():
    rows = []
    with open(VERIFY_RESULTS, encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f):
            rows.append({
                "gold": row["gold"],
                "verdict": row["verdict"],
                "correct": int(row["correct"]),
                "confidence": row.get("confidence", ""),
            })
    return rows


def cmd_run(args):
    for p in (HELDOUT_EVIDENCE, HELDOUT_GOLD):
        if not os.path.exists(p):
            raise SystemExit("missing %s - run `split` first" % p)
    with open(HELDOUT_EVIDENCE, encoding="utf-8") as f:
        held = json.load(f)
    with open(HELDOUT_GOLD, encoding="utf-8") as f:
        held_gold = {str(g["id"]): g["label"] for g in json.load(f)}
    with open(SUBSET_EVIDENCE_BLIND, encoding="utf-8") as f:
        dev = json.load(f)
    with open(SUBSET_GOLD, encoding="utf-8") as f:
        dev_gold = {str(g["id"]): g["label"] for g in json.load(f)}

    print("NLI model:", args.model)
    print("scoring dev60 ...", flush=True)
    dev_probs = score_records(args.model, dev, args.batch_size)
    print("scoring held-out ...", flush=True)
    held_probs = score_records(args.model, held, args.batch_size)

    dev_gold_list = [dev_gold[str(r["id"])] for r in dev]
    held_gold_list = [held_gold[str(r["id"])] for r in held]

    threshold, dev_acc = tune_threshold(dev_probs, dev_gold_list)
    print("threshold tuned on dev60: %.2f (dev accuracy %.4f)" % (threshold, dev_acc))

    dev_rows = build_rows(dev_probs, dev_gold_list, threshold)
    held_rows = build_rows(held_probs, held_gold_list, threshold)

    # Symbolic engine on the same 60 dev claims (same blind evidence source).
    sym = symbolic_rows()
    sym_k = sum(r["correct"] for r in sym)
    sym_n = len(sym)
    base_k = sum(r["correct"] for r in dev_rows)
    d, dlo, dhi = newcombe(base_k, len(dev_rows), sym_k, sym_n)
    sym_nei = [r for r in sym if r["gold"] == "NOT ENOUGH INFO"]
    sym_nei_abst = sum(1 for r in sym_nei if r["verdict"] == "UNKNOWN")

    dev_extra = [
        "",
        "Symbolic engine on the same 60 dev claims (evals/truth/fever/verify_results.csv):",
        "  claims: %d  correct: %d  accuracy: %.4f  Wilson95: [%.4f, %.4f]"
        % (sym_n, sym_k, sym_k / sym_n, *wilson(sym_k, sym_n)),
        "  baseline minus symbolic: %.4f  95%% CI [%.4f, %.4f] (Newcombe)"
        % (d, dlo, dhi),
        "  symbolic abstention (UNKNOWN) on gold NEI: %d/%d = %s"
        % (sym_nei_abst, len(sym_nei), pct(sym_nei_abst / len(sym_nei)) if sym_nei else "n/a"),
        "  symbolic abstention (UNKNOWN) on gold SUPPORTS/REFUTES: %d/%d = %s"
        % (sum(1 for r in sym if r["gold"] != "NOT ENOUGH INFO" and r["verdict"] == "UNKNOWN"),
           sum(1 for r in sym if r["gold"] != "NOT ENOUGH INFO"),
           pct(sum(1 for r in sym if r["gold"] != "NOT ENOUGH INFO" and r["verdict"] == "UNKNOWN")
               / max(1, sum(1 for r in sym if r["gold"] != "NOT ENOUGH INFO")))),
        "  same records: both read evals/truth/fever/subset_evidence_blind.json evidence text",
        "  note: symbolic verdicts come from LLM-extracted facts; baseline reads raw evidence text",
    ]

    dev_summary = "Target 10 - NLI baseline on FEVER dev60\nmodel: %s\n" % args.model
    dev_summary += summarize("Dev60 (dev set used to tune threshold)", dev_rows, threshold, dev_extra)
    held_summary = "Target 10 - NLI baseline on held-out FEVER split\nmodel: %s\n" % args.model
    held_summary += summarize("Held-out split (threshold from dev60)", held_rows, threshold)

    write_csv(os.path.join(BASE_DIR, "dev60_results.csv"), dev_rows, [r["id"] for r in dev])
    write_csv(os.path.join(BASE_DIR, "heldout_results.csv"), held_rows, [r["id"] for r in held])
    with open(os.path.join(BASE_DIR, "dev60_summary.txt"), "w", encoding="utf-8") as f:
        f.write(dev_summary)
    with open(os.path.join(BASE_DIR, "heldout_summary.txt"), "w", encoding="utf-8") as f:
        f.write(held_summary)
    print()
    print(dev_summary)
    print(held_summary)
    return 0


def main(argv=None):
    p = argparse.ArgumentParser(description="Target 10 FEVER baseline experiment")
    sub = p.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("split", help="build held-out FEVER split")
    s.add_argument("--seed", type=int, default=20270101)
    s.add_argument("--n-per-label", type=int, default=194)
    sub.add_parser("freeze", help="write FREEZE.json snapshot hashes")
    r = sub.add_parser("run", help="score NLI baseline on dev60 + held-out")
    r.add_argument("--model", default="MoritzLaurer/DeBERTa-v3-base-mnli-fever-anli")
    r.add_argument("--batch-size", type=int, default=8)
    args = p.parse_args(argv)
    return {"split": cmd_split, "freeze": cmd_freeze, "run": cmd_run}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
