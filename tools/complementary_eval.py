#!/usr/bin/env python3
# Date: 2027-01-01
# Created: 2027-01-01
# Revised: 2027-01-01
"""Target 12 - evaluate the symbolic layer as a complementary layer.

Subcommands, run from the project root:

    python tools/complementary_eval.py llm --model Qwen/Qwen2.5-0.5B-Instruct
    python tools/complementary_eval.py analyze

llm
  Defines the raw-evidence baseline: an off-the-shelf instruct LLM reads the
  claim + raw evidence sentences (no symbolic layer, no extracted tuples) and
  answers exactly one label: SUPPORTS / REFUTES / NOT ENOUGH INFO.
  Writes evals/truth/fever/complementary/llm_baseline_dev60.csv.
  Uses torch + transformers (installed locally); stdlib otherwise.

analyze
  Compares five systems on the same 60 FEVER dev claims:
    1. LLM baseline (raw evidence text, no symbolic layer)
    2. NLI baseline (Target 10 raw-evidence baseline)
    3. Symbolic engine (verify_results.csv; extracted facts + audit + derivation)
    4. LLM + symbolic veto (claim-side Falsehood/Contrary Facts REFUTES overrides)
    5. LLM + symbolic veto + attested support
  Reports accuracy with Wilson 95% CI, per-class precision/recall/F1, macro
  F1, abstention, paired bootstrap CI on accuracy deltas, overlap cells,
  symbolic error-flag coverage of the LLM baseline errors, and symbolic
  audit/provenance counts. Writes metrics CSV + summary TXT to
  evals/truth/fever/complementary/.
"""

import argparse
import csv
import json
import math
import os
import random
import re
import sys

FEVER_DIR = os.path.join("evals", "truth", "fever")
OUT_DIR = os.path.join(FEVER_DIR, "complementary")
SUBSET_EVIDENCE_BLIND = os.path.join(FEVER_DIR, "subset_evidence_blind.json")
SUBSET_GOLD = os.path.join(FEVER_DIR, "subset_gold.json")
NLI_DEV60 = os.path.join(FEVER_DIR, "baseline", "dev60_results.csv")
VERIFY_RESULTS = os.path.join(FEVER_DIR, "verify_results.csv")
LLM_CSV = os.path.join(OUT_DIR, "llm_baseline_dev60.csv")
METRICS_CSV = os.path.join(OUT_DIR, "per_system_metrics.csv")
SUMMARY_TXT = os.path.join(OUT_DIR, "complementary_summary.txt")
LABELS = ("SUPPORTS", "REFUTES", "NOT ENOUGH INFO")


def evidence_text(rec):
    out = []
    for grp in rec.get("evidence_groups", []):
        for s in grp:
            t = (s.get("text", "") or "").split("\t", 1)[0].strip()
            if t and t not in out:
                out.append(t)
    return " ".join(out)


def wilson(k, n, z=1.959963984540054):
    if n == 0:
        return (0.0, 0.0)
    p = k / n
    den = 1 + z * z / n
    center = (p + z * z / (2 * n)) / den
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / den
    return (max(0.0, center - half), min(1.0, center + half))


def bootstrap_delta(a, b, iters=20000, seed=20270101):
    """Paired bootstrap 95% CI for accuracy(a) - accuracy(b), same items."""
    rng = random.Random(seed)
    n = len(a)
    idx = range(n)
    deltas = []
    for _ in range(iters):
        s = 0
        for _i in range(n):
            j = rng.randrange(n)
            s += a[j] - b[j]
        deltas.append(s / n)
    deltas.sort()
    lo = deltas[int(0.025 * iters)]
    hi = deltas[int(0.975 * iters) - 1]
    return lo, hi


def metrics(rows, name):
    """rows: list of (gold, verdict). Returns dict of metrics."""
    n = len(rows)
    correct = sum(1 for g, v in rows if g == v)
    acc = correct / n
    lo, hi = wilson(correct, n)
    per = {}
    f1s = []
    for lab in LABELS:
        tp = sum(1 for g, v in rows if g == lab and v == lab)
        fp = sum(1 for g, v in rows if g != lab and v == lab)
        fn = sum(1 for g, v in rows if g == lab and v != lab)
        prec = tp / (tp + fp) if (tp + fp) else 0.0
        rec = tp / (tp + fn) if (tp + fn) else 0.0
        f1 = 2 * prec * rec / (prec + rec) if (prec + rec) else 0.0
        per[lab] = (prec, rec, f1, tp, fp, fn)
        f1s.append(f1)
    abst = sum(1 for _, v in rows if v == "NOT ENOUGH INFO") / n
    return {
        "name": name, "n": n, "correct": correct, "accuracy": acc,
        "ci_lo": lo, "ci_hi": hi, "macro_f1": sum(f1s) / len(f1s),
        "abstention": abst, "per": per,
    }


def cmd_llm(args):
    from transformers import AutoTokenizer, AutoModelForCausalLM
    import torch

    with open(SUBSET_EVIDENCE_BLIND, encoding="utf-8") as f:
        ev = json.load(f)
    with open(SUBSET_GOLD, encoding="utf-8") as f:
        gold = {str(g["id"]): g["label"] for g in json.load(f)}

    tok = AutoTokenizer.from_pretrained(args.model)
    model = AutoModelForCausalLM.from_pretrained(args.model, torch_dtype=torch.float32)
    model.eval()
    print("LLM model loaded:", args.model, flush=True)

    prompt = ("You are a fact verification system. Read the evidence and the claim. "
              "Answer with exactly one label and nothing else: SUPPORTS, REFUTES, "
              "or NOT ENOUGH INFO.\n\nEvidence: {evidence}\n\nClaim: {claim}\nLabel:")
    rows = []
    for i, rec in enumerate(ev):
        cid = str(rec["id"])
        ev_text = evidence_text(rec) or "(no evidence retrieved)"
        msgs = [{"role": "user", "content": prompt.format(evidence=ev_text, claim=rec["claim"])}]
        text = tok.apply_chat_template(msgs, tokenize=False, add_generation_prompt=True)
        inp = tok(text, return_tensors="pt", truncation=True, max_length=3072)
        with torch.no_grad():
            out = model.generate(**inp, max_new_tokens=10, do_sample=False)
        raw = tok.decode(out[0][inp["input_ids"].shape[1]:], skip_special_tokens=True).strip()
        up = raw.upper()
        verdict = None
        if re.search(r"NOT\s+ENOUGH\s+INFO", up):
            verdict = "NOT ENOUGH INFO"
        elif "SUPPORTS" in up:
            verdict = "SUPPORTS"
        elif "REFUTES" in up:
            verdict = "REFUTES"
        else:
            verdict = "NOT ENOUGH INFO"  # unparseable -> abstain (counted separately)
        rows.append({"claim_id": cid, "gold": gold[cid], "verdict": verdict,
                     "correct": int(verdict == gold[cid]), "raw_output": raw})
        print("  %d/%d %s -> %s (gold %s)" % (i + 1, len(ev), cid, verdict, gold[cid]),
              flush=True)

    os.makedirs(OUT_DIR, exist_ok=True)
    with open(LLM_CSV, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["claim_id", "gold", "verdict", "correct", "raw_output"])
        w.writeheader()
        w.writerows(rows)
    k = sum(r["correct"] for r in rows)
    print("LLM baseline: %d/%d = %.4f -> %s" % (k, len(rows), k / len(rows), LLM_CSV))
    return 0


def load_llm():
    out = {}
    with open(LLM_CSV, encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            out[r["claim_id"]] = r["verdict"]
    return out


def load_nli():
    out = {}
    with open(NLI_DEV60, encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            out[r["claim_id"]] = r["verdict"]
    return out


def load_symbolic():
    out = {}
    with open(VERIFY_RESULTS, encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            out[r["claim_id"]] = r
    return out


def cmd_analyze(args):
    with open(SUBSET_GOLD, encoding="utf-8") as f:
        gold = {str(g["id"]): g["label"] for g in json.load(f)}
    ids = sorted(gold, key=lambda x: int(x))
    llm = load_llm()
    nli = load_nli()
    sym = load_symbolic()

    def sym_verdict(cid):
        v = sym[cid]["verdict"]
        return "NOT ENOUGH INFO" if v == "UNKNOWN" else v

    systems = {
        "llm_baseline": [llm[i] for i in ids],
        "nli_baseline": [nli[i] for i in ids],
        "symbolic": [sym_verdict(i) for i in ids],
    }
    # Rule R1: symbolic claim-side REFUTES findings override the LLM verdict.
    r1 = []
    for i in ids:
        basis = sym[i].get("basis", "")
        if sym_verdict(i) == "REFUTES" and basis in ("claim_falsehood", "claim_contrary_facts"):
            r1.append("REFUTES")
        else:
            r1.append(llm[i])
    systems["llm_plus_symbolic_veto"] = r1
    # Rule R1+R2: also accept symbolic attested_support when LLM abstains.
    r12 = []
    for i in ids:
        basis = sym[i].get("basis", "")
        v = llm[i]
        if sym_verdict(i) == "REFUTES" and basis in ("claim_falsehood", "claim_contrary_facts"):
            v = "REFUTES"
        elif v == "NOT ENOUGH INFO" and basis == "attested_support":
            v = "SUPPORTS"
        r12.append(v)
    systems["llm_plus_symbolic_veto_attest"] = r12

    gold_list = [gold[i] for i in ids]
    results = []
    for name, verdicts in systems.items():
        rows = list(zip(gold_list, verdicts))
        m = metrics(rows, name)
        results.append(m)

    # Accuracy delta vs LLM (paired bootstrap) and fixed/broken.
    llm_rows = list(zip(gold_list, systems["llm_baseline"]))
    llm_acc_vec = [1 if g == v else 0 for g, v in llm_rows]
    delta_lines = []
    for name, verdicts in systems.items():
        vec = [1 if g == v else 0 for g, v in zip(gold_list, verdicts)]
        if name == "llm_baseline":
            continue
        fixed = sum(1 for a, b in zip(llm_acc_vec, vec) if a == 0 and b == 1)
        broken = sum(1 for a, b in zip(llm_acc_vec, vec) if a == 1 and b == 0)
        lo, hi = bootstrap_delta(vec, llm_acc_vec)
        delta_lines.append((name, vec, fixed, broken, lo, hi))

    # Symbolic error-flag coverage of LLM baseline errors.
    def has_claim_finding(cid):
        return sym[cid].get("basis", "") in ("claim_falsehood", "claim_contrary_facts")
    def disagree(cid):
        return sym_verdict(cid) != llm[cid]
    def broad_flag(cid):
        return bool((sym[cid].get("findings") or "").strip())

    llm_err = [i for i in ids if llm[i] != gold[i]]
    llm_ok = [i for i in ids if llm[i] == gold[i]]
    strict_flagged_err = sum(1 for i in llm_err if disagree(i) or has_claim_finding(i))
    broad_flagged_err = sum(1 for i in llm_err if broad_flag(i))
    strict_flagged_ok = sum(1 for i in llm_ok if disagree(i) or has_claim_finding(i))
    broad_flagged_ok = sum(1 for i in llm_ok if broad_flag(i))

    # Overlap cells vs symbolic.
    both_ok = sum(1 for i in ids if llm[i] == gold[i] and sym_verdict(i) == gold[i])
    llm_only = sum(1 for i in ids if llm[i] == gold[i] and sym_verdict(i) != gold[i])
    sym_only = sum(1 for i in ids if llm[i] != gold[i] and sym_verdict(i) == gold[i])
    neither = sum(1 for i in ids if llm[i] != gold[i] and sym_verdict(i) != gold[i])

    # Symbolic audit/basis counts.
    basis = {}
    conf = {}
    findings = {}
    verdicts = {}
    for i in ids:
        basis[sym[i].get("basis", "")] = basis.get(sym[i].get("basis", ""), 0) + 1
        c = sym[i].get("confidence", "")
        conf[c] = conf.get(c, 0) + 1
        v = sym[i].get("verdict", "")
        verdicts[v] = verdicts.get(v, 0) + 1
        for f in (sym[i].get("findings") or "").split("; "):
            if f:
                findings[f] = findings.get(f, 0) + 1

    # Write metrics CSV.
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(METRICS_CSV, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["system", "n", "correct", "accuracy", "ci_lo", "ci_hi",
                    "macro_f1", "abstention",
                    "SUPPORTS_P", "SUPPORTS_R", "SUPPORTS_F1",
                    "REFUTES_P", "REFUTES_R", "REFUTES_F1",
                    "NEI_P", "NEI_R", "NEI_F1"])
        for m in results:
            p_s, p_r, p_f = m["per"]["SUPPORTS"][:3]
            q_s, q_r, q_f = m["per"]["REFUTES"][:3]
            n_s, n_r, n_f = m["per"]["NOT ENOUGH INFO"][:3]
            w.writerow([m["name"], m["n"], m["correct"], "%.4f" % m["accuracy"],
                        "%.4f" % m["ci_lo"], "%.4f" % m["ci_hi"],
                        "%.4f" % m["macro_f1"], "%.4f" % m["abstention"],
                        "%.4f" % p_s, "%.4f" % p_r, "%.4f" % p_f,
                        "%.4f" % q_s, "%.4f" % q_r, "%.4f" % q_f,
                        "%.4f" % n_s, "%.4f" % n_r, "%.4f" % n_f])

    lines = [
        "Target 12 - symbolic layer as a complementary layer (FEVER dev60)",
        "Same 60 claims, same blind evidence text for the raw-evidence baselines.",
        "",
    ]
    for m in results:
        lines.append("%-32s acc=%2d/%2d=%.4f  CI=[%.4f, %.4f]  macroF1=%.4f  abstain=%.4f"
                     % (m["name"], m["correct"], m["n"], m["accuracy"],
                        m["ci_lo"], m["ci_hi"], m["macro_f1"], m["abstention"]))
        for lab in LABELS:
            p, r, f1, tp, fp, fn = m["per"][lab]
            lines.append("    %-15s P=%.4f R=%.4f F1=%.4f (tp=%d fp=%d fn=%d)"
                         % (lab, p, r, f1, tp, fp, fn))
    lines += ["", "Accuracy delta vs LLM baseline (paired bootstrap 95% CI):"]
    for name, vec, fixed, broken, lo, hi in delta_lines:
        k = sum(vec)
        delta = (k - sum(llm_acc_vec)) / len(vec)
        lines.append("  %-32s delta=%+.4f pp=%+.2f  CI=[%+.4f, %+.4f]  fixed=%d broken=%d"
                     % (name, delta, delta * 100, lo, hi, fixed, broken))
    lines += [
        "",
        "Symbolic error-flag coverage of LLM baseline errors:",
        "  LLM errors: %d  strict-flagged by symbolic (disagree or claim-side Falsehood/Contrary): %d (%s)"
        % (len(llm_err), strict_flagged_err,
           ("%.1f%%" % (100.0 * strict_flagged_err / len(llm_err))) if llm_err else "n/a"),
        "  LLM errors broad-flagged (any symbolic finding): %d (%s)"
        % (broad_flagged_err,
           ("%.1f%%" % (100.0 * broad_flagged_err / len(llm_err))) if llm_err else "n/a"),
        "  LLM correct: %d  strict-flagged: %d (%s)  broad-flagged: %d (%s)"
        % (len(llm_ok), strict_flagged_ok,
           ("%.1f%%" % (100.0 * strict_flagged_ok / len(llm_ok))) if llm_ok else "n/a",
           broad_flagged_ok,
           ("%.1f%%" % (100.0 * broad_flagged_ok / len(llm_ok))) if llm_ok else "n/a"),
        "",
        "Overlap vs LLM baseline (correctness):",
        "  both correct=%d  LLM only correct=%d  symbolic only correct=%d  neither=%d"
        % (both_ok, llm_only, sym_only, neither),
        "",
        "Symbolic verdict basis distribution: %s" % json.dumps(basis, sort_keys=True),
        "Symbolic confidence tiers: %s" % json.dumps(conf, sort_keys=True),
        "Symbolic findings by outpoint: %s" % json.dumps(findings, sort_keys=True),
        "Symbolic verdicts: %s" % json.dumps(verdicts, sort_keys=True),
        "",
    ]
    text = "\n".join(lines) + "\n"
    with open(SUMMARY_TXT, "w", encoding="utf-8") as f:
        f.write(text)
    print(text)
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    l = sub.add_parser("llm")
    l.add_argument("--model", default="Qwen/Qwen2.5-0.5B-Instruct")
    sub.add_parser("analyze")
    args = ap.parse_args(argv)
    return {"llm": cmd_llm, "analyze": cmd_analyze}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
