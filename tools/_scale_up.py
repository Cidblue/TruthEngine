# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""WordNet/PPDB scale-up: extract curated synonym pairs for gen_sem_synonymy_data.py.
Regeneration instrument (owned in tools/AGENTS.md; the corpus of record is
gen_sem_synonymy_data.py). Deterministic: run `python tools/_scale_up.py` from
the project root to regenerate evals/truth/_wordnet_scaleup.tsv. SPHERE env var
controls the sphere-balancing negative count (default 48000).
"""
from nltk.corpus import wordnet as wn
from collections import defaultdict
import re, os, random

GEN = os.path.join(os.path.dirname(__file__), "gen_sem_synonymy_data.py")
with open(GEN) as f:
    src = f.read()
existing_pairs = set()
for m in re.finditer(r"\('([^']+)','([^']+)'\)", src):
    a, b = m.group(1), m.group(2)
    existing_pairs.add((a, b))
    existing_pairs.add((b, a))
print(f"Existing corpus: {len(existing_pairs)//2} symmetric pairs tracked")

POS_MAP = {"n": "noun", "v": "verb", "a": "adj", "s": "adj", "r": "adv"}
by_pos = defaultdict(list)
# Sort synsets by name for deterministic iteration (NLTK's all_synsets()
# order is otherwise non-deterministic across Python runs).
for syn in sorted(wn.all_synsets(), key=lambda s: (s.pos(), s.name())):
    pos = POS_MAP.get(syn.pos())
    if not pos:
        continue
    lemmas = []
    for l in syn.lemmas():
        name = l.name()
        if "_" in name or "-" in name or not name.isalpha() or not name.islower():
            continue
        if len(name) < 3 or len(name) > 20:
            continue
        lemmas.append(name)
    if len(lemmas) >= 2 and len(lemmas) <= 5:
        by_pos[pos].append(sorted(set(lemmas)))
print(f"Synsets: " + ", ".join(f"{pos}: {len(ss)}" for pos, ss in by_pos.items()))

synonym_pairs = defaultdict(set)
for pos, syns in by_pos.items():
    for lemmas in syns:
        for i in range(len(lemmas)):
            for j in range(i + 1, len(lemmas)):
                a, b = lemmas[i], lemmas[j]
                if a == b:
                    continue
                pair = (min(a, b), max(a, b))
                if pair in existing_pairs:
                    continue
                synonym_pairs[pos].add(pair)
print(f"Candidates: " + ", ".join(f"{pos}: {len(p)}" for pos, p in synonym_pairs.items()))

# --- Filter antonym pairs ---
def is_antonym_pair(a, b, pos_tag):
    wn_pos = {"noun": "n", "verb": "v", "adj": "a", "adv": "r"}[pos_tag]
    for syn in wn.synsets(a, pos=wn_pos):
        for l in syn.lemmas():
            if l.name().lower() == a:
                for ant in l.antonyms():
                    if ant.name().lower() == b:
                        return True
    return False

filtered_no_ant = defaultdict(set)
for pos, pairs in synonym_pairs.items():
    removed = 0
    for a, b in pairs:
        if is_antonym_pair(a, b, pos):
            removed += 1
            continue
        filtered_no_ant[pos].add((a, b))
    print(f"  {pos}: removed {removed} antonym pairs")
synonym_pairs = filtered_no_ant

# --- Compositionality filter ---
def is_composite_trap(a, b):
    if len(a) > len(b):
        a, b = b, a
    if b.startswith(a) and len(a) >= 4:
        return True
    return False

filtered_pairs = defaultdict(set)
for pos, pairs in synonym_pairs.items():
    for a, b in pairs:
        if is_composite_trap(a, b):
            continue
        filtered_pairs[pos].add((a, b))
print(f"After filter: " + ", ".join(f"{pos}: {len(p)}" for pos, p in filtered_pairs.items()))


# --- Score pairs by lemma frequency (common words = higher score) ---
lemma_freq = defaultdict(int)
for syn in wn.all_synsets():
    for l in syn.lemmas():
        name = l.name()
        if "_" in name or "-" in name or not name.isalpha() or not name.islower():
            continue
        if len(name) < 3 or len(name) > 20:
            continue
        lemma_freq[name] += 1

def pair_score(pair):
    a, b = pair
    return lemma_freq.get(a, 0) + lemma_freq.get(b, 0)

TARGET_TOTAL = 2000
targets = {"noun": 800, "verb": 600, "adj": 400, "adv": 200}
selected = {}
for pos, target in targets.items():
    # Sort by descending score, then lexicographic (a, b) for deterministic
    # tie-breaking (set iteration order is non-deterministic without this).
    candidates = sorted(filtered_pairs.get(pos, set()),
                        key=lambda p: (-pair_score(p), p[0], p[1]))
    selected[pos] = candidates[:target]
    print(f"  {pos}: {len(selected[pos])} / {len(candidates)} selected")

total_selected = sum(len(v) for v in selected.values())
print(f"Total new positive: {total_selected}")

# --- Negative generation with PER-TERM COVERAGE ---
# Lesson (Sep 10 session): terms with zero negative pairs never separate
# from unrelated terms in the contrastive geometry (nothing pushes them
# away) — they become "hubs" whose direction is arbitrary init drift, and
# hubs falsely attest anything across the 0.50 grounding threshold
# (observed: cast~born=0.76 flipped 2 FEVER Added-Inapplicable-Data
# findings). Fix: guarantee every term in the UNION vocabulary
# (curated + WordNet) has >= 2 negative pairs.
def parse_curated(src):
    """Section-aware parse of the generator's POS/NEG/NEG_REL lists."""
    pos_i = src.find("POS = [")
    neg_i = src.find("NEG = [")
    negrel_i = src.find("NEG_REL = [")
    main_i = src.find("if __name__")
    cpos = set(); cneg = set()
    for m in re.finditer(r"\('([^']+)','([^']+)'\)",
                         src[pos_i:neg_i if neg_i > 0 else main_i]):
        cpos.add((m.group(1), m.group(2)))
    for m in re.finditer(r"\('([^']+)','([^']+)'\)",
                         src[neg_i:negrel_i if negrel_i > 0 else main_i]):
        cneg.add((m.group(1), m.group(2)))
    for m in re.finditer(r"\('([^']+)','([^']+)'\)",
                         src[negrel_i:main_i if main_i > 0 else len(src)]):
        cneg.add((m.group(1), m.group(2)))
    return cpos, cneg

curated_pos, curated_neg = parse_curated(src)
print(f"Curated: {len(curated_pos)} pos pairs, {len(curated_neg)} neg pairs")

# Union vocabulary and positive-partner map
vocab = set()
pos_partners = defaultdict(set)
all_syns = set()
for a, b in curated_pos:
    vocab.add(a); vocab.add(b)
    pos_partners[a].add(b); pos_partners[b].add(a)
    all_syns.add((a, b)); all_syns.add((b, a))
for pos_pairs in selected.values():
    for a, b in pos_pairs:
        vocab.add(a); vocab.add(b)
        pos_partners[a].add(b); pos_partners[b].add(a)
        all_syns.add((a, b)); all_syns.add((b, a))

# Existing negative pairs (curated) and per-term negative degree
neg_pairs = set()
neg_deg = defaultdict(int)
for a, b in curated_neg:
    p = (min(a, b), max(a, b))
    neg_pairs.add(p)
    neg_deg[a] += 1; neg_deg[b] += 1

# Negative generation: 3 phases, each with its OWN Random instance + fixed
# seed so regeneration is reproducible regardless of prior-phase draw count.
# Phase 1: random per-class negatives. Phase 2: coverage pass (every term
# >= 2 negatives). Phase 3: dense sphere-balancing negatives (tiles the
# hypersphere so the unseen-pair distribution collapses below the
# attestation threshold — see Sep 10 note below).
rng1 = random.Random(20260909)
vocab_by_pos = {}
for pos_name, pairs in selected.items():
    vocab_by_pos[pos_name] = list(set(t for p in pairs for t in p))
total_neg_target = int(total_selected * 0.8)
attempts = 0
while len(neg_pairs) < total_neg_target and attempts < 500000:
    pos = rng1.choice(list(vocab_by_pos.keys()))
    terms = vocab_by_pos[pos]
    if len(terms) < 2:
        attempts += 1; continue
    a, b = rng1.sample(terms, 2)
    pair = (min(a, b), max(a, b))
    if pair in existing_pairs or pair in all_syns or pair in neg_pairs:
        attempts += 1; continue
    neg_pairs.add(pair); neg_deg[a] += 1; neg_deg[b] += 1; attempts += 1
print(f"Random negatives: {len(neg_pairs)}")

rng2 = random.Random(20260910)
vocab_list = sorted(vocab)
zero_deg = [t for t in vocab_list if neg_deg[t] < 2]
print(f"Coverage pass: {len(zero_deg)} terms below 2 negatives")
covered = 0
for t in zero_deg:
    need = 2 - neg_deg[t]; got = 0; tries = 0
    while got < need and tries < 2000:
        tries += 1
        u = rng2.choice(vocab_list)
        if u == t or u in pos_partners[t]: continue
        pair = (min(t, u), max(t, u))
        if pair in neg_pairs or pair in existing_pairs or pair in all_syns: continue
        neg_pairs.add(pair); neg_deg[t] += 1; neg_deg[u] += 1; got += 1; covered += 1
print(f"Coverage negatives added: {covered}")
remaining = [t for t in vocab_list if neg_deg[t] < 2]
print(f"Terms still below 2 negatives: {len(remaining)} {remaining[:10]}")

# Phase 3: SPHERE-BALANCING NEGATIVES (dense random cross-cluster pairs).
# Measurement (Sep 10): with only ~3 negatives/term the unseen-pair
# distribution collapsed to mean cos 0.32 with 12.8% of random pairs
# >= 0.50 — the attestation threshold sat INSIDE the unseen mass, so
# ~1 in 8 random token pairs falsely attested (flower~trail=0.69,
# train~driving=0.67 flipped 3 grounding findings). Dense random
# negatives tile the hypersphere: each term gets ~25 random repulsion
# directions, shrinking the unseen distribution below the threshold.
# One-directional rows (an unordered pair is one constraint).
print(f"Total negative pairs before sphere block: {len(neg_pairs)}")
SPHERE_TARGET = int(os.environ.get("SPHERE", "48000"))
rng3 = random.Random(20260911)
sphere_added = 0; vocab_arr = vocab_list
while sphere_added < SPHERE_TARGET:
    i = rng3.randrange(len(vocab_arr)); j = rng3.randrange(len(vocab_arr))
    if i == j: continue
    a, b = vocab_arr[i], vocab_arr[j]
    pair = (min(a, b), max(a, b))
    if pair in neg_pairs or pair in existing_pairs or pair in all_syns: continue
    neg_pairs.add(pair); neg_deg[a] += 1; neg_deg[b] += 1; sphere_added += 1
print(f"Sphere negatives added: {sphere_added}")
print(f"Total negative pairs: {len(neg_pairs)}")

# --- Write WordNet TSV data file for gen_synonymy_data.py to merge ---
wn_tsv = "evals/truth/_wordnet_scaleup.tsv"
with open(wn_tsv, "w") as f:
    f.write("term_a\tterm_b\tlabel\n")
    for pos in ["noun", "verb", "adj", "adv"]:
        for a, b in sorted(selected[pos]):  # sort for deterministic output
            f.write(f"{a}\t{b}\t1\n")
            f.write(f"{b}\t{a}\t1\n")
    for a, b in sorted(neg_pairs):
        f.write(f"{a}\t{b}\t0\n")
        f.write(f"{b}\t{a}\t0\n")
wn_pos = sum(len(v) for v in selected.values())
wn_neg = len(neg_pairs)
print(f"WordNet TSV written to {wn_tsv} ({wn_pos} pos + {wn_neg} neg pairs)")

# --- Output summary text (for review) ---
out_path = "tools/_scale_up_output.txt"
with open(out_path, "w") as out:
    out.write("POSITIVE PAIRS\n" + "=" * 60 + "\n")
    for pos in ["noun", "verb", "adj", "adv"]:
        pairs = selected[pos]
        out.write(f"\n    # === SCALE-UP (WordNet): {pos} ({len(pairs)} pairs) ===\n")
        for i in range(0, len(pairs), 3):
            row = pairs[i:i + 3]
            line = ", ".join(f"('{a}','{b}')" for a, b in row)
            out.write(f"    {line},\n")
    out.write("\n" + "=" * 60 + "\nNEGATIVE PAIRS\n" + "=" * 60 + "\n")
    neg_list = sorted(neg_pairs)
    out.write(f"\n    # === SCALE-UP (WordNet): negatives ({len(neg_list)} pairs) ===\n")
    for i in range(0, len(neg_list), 3):
        row = neg_list[i:i + 3]
        line = ", ".join(f"('{a}','{b}')" for a, b in row)
        out.write(f"    {line},\n")
    out.write(f"\n=== SUMMARY ===\nNew positive: {total_selected}\nNew negative: {len(neg_pairs)}\n"
              f"Projected: {199 + total_selected} pos + {184 + len(neg_pairs)} neg\n")
print(f"\nOutput written to {out_path}")
