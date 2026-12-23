# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""Mine paraphrase-pair candidates from the FEVER extraction (label-free).

Source data (E3.5 scope f slice 5 follow-up, Sep 8, 2026):
  - evals/truth/fever/extracted_claims.json  (query + evidence records per claim)
  - evals/truth/fever/subset_evidence.json   (claim text + evidence sentences)

LABEL-FREE CONTRACT: this tool NEVER reads the 'gold' field of
extracted_claims.json or the 'label' field of subset_evidence.json. All
signals are properties of the extraction step's own provenance (what the
extraction produced from the same claim text), never benchmark verdicts.

Miners
------
A. Co-extraction pairs: within one claim, the QUERY predicate and the
   EVIDENCE predicates are two namings of the same state of affairs (both
   were extracted from the same claim text by the same pass, decision D4).
   A pair (P_q, P_e), P_q != P_e, is a paraphrase CANDIDATE.

B. Connective-phrase words: anchor the camel-split query args in the claim
   text (with possessive-tolerant matching); the text BETWEEN the two arg
   surfaces is the predicate's natural-language surface. Content words of
   that phrase that differ from the predicate's camel-split words are
   paraphrase CANDIDATES at word level (e.g. StudentCount vs "student
   number totaled" -> count~number).

B2. Evidence-sentence connective words (Sep 9, 2026): the same anchoring as
   B, but on the EVIDENCE sentences — the exact text truth_fever.py emits
   as DocText. Each evidence record is matched to its own source page via
   the SAME `_sentence_pool` page matching truth_fever.py uses for ProvTime
   mining (imported here so miner and emitter share one implementation).
   For a 2-arg evidence record anchored in its source-page sentence, the
   between-args text is the predicate's EVIDENCE-SIDE natural surface;
   content words differing from the predicate's camel-split words AND from
   both args' words are word-level paraphrase candidates. This mines the
   vocabulary where grounding attestation actually operates (an assertion
   token absent from DocText is attested when a trained synonym is
   present — `bag_covers_sem` per-token callback).

Curation record (decisions applied to tools/gen_sem_synonymy_data.py)
---------------------------------------------------------------------
ACCEPTED (miner B, word positives): aired~ran (121016 "ran on" / AiredOn),
  count~number + count~totaled (100038 "student number totaled in at" /
  StudentCount), birth~born (90589 "was born in" / BirthMonth),
  spoken~speakers (72578 "has speakers in" / SpokenIn),
  compete~competes (32958 "compete in" / CompetesInConference),
  is~are (101359 "are a" / IsA) — DOCUMENTED ONLY: proposed but NOT added to
  the generator (unmined by the curate path; see generator POS list for the
  7 accepted word pairs), release~released (25458 "was released in" /
  ReleaseYear).
ACCEPTED (miner A, whole-name positive): StudiedAtSchool~StudiedAt (both
  directions; the one genuine whole-name paraphrase in the subset).
ACCEPTED AS NEGATIVES (miner A): the composition pairs the extraction
  itself decomposes into separate evidence records — AllMaleCast~CastMember,
  NarratedComputerGame~Narrated, AmericanMusician~American,
  AmericanMusician~Rapper — plus FilmActor~WonOscarFor (relatedness, not
  equivalence). Non-equivalence is provable from the extraction's own
  structure (the components appear as SEPARATE records), no labels needed.
REJECTED heuristic: "two predicates share a connective phrase" (miner B
  cross-claim variant). Occupation/"was an", Profession/"is a" and
  IsA/"are a" share copulas; the same evidence would justify the FALSE
  pair Occupation~IsA. Copulas are not paraphrase evidence — only
  within-claim content-word alignment is used.
MINER B2 YIELD (Sep 9, 2026): 9 anchored records over the 60-claim subset —
  the evidence-side between-args spans are dominated by appositive content
  (dates, wiki markup artifacts, proper nouns), so yield is LOW by
  construction. ACCEPTED: count~stood (100038 "student body stood at" ~
  StudentCount — the evidence-side sibling of count~totaled, bridging the
  DocText the grounding attestation reads). REJECTED: count~body (the
  phrase-level paraphrase is compositional; body is a collective noun, not
  a number word — the §4.12 word-compositionality family); directed ~
  DirectorialDebut (the whole-name question DirectorialDebut~DirectedBy is
  relatedness, not equivalence — a debut is specifically the FIRST work;
  FilmActor~WonOscarFor family); american/film/drama (DirectedBy),
  widely/revolutionising (CreditedAltering), chain/street (Sells) —
  sentence content, not predicate surface. Honest scale-up finding: the
  claim-text miner B is the high-signal variant; B2's value is PROVENANCE
  (its candidates quote the exact DocText text the attestation must bridge)
  more than volume. Wiki markup tokens (lrb/rrb/lsb/rsb) are filtered as
  artifacts in B2 only.
Run from the project root:  python tools/truth_fever_mine_pairs.py
"""

import json
import re
from collections import Counter

CLAIMS_PATH = 'evals/truth/fever/extracted_claims.json'
EVIDENCE_PATH = 'evals/truth/fever/subset_evidence.json'

# Miner B2 reuses truth_fever's page matching so the miner's sentences are
# exactly the ones the DocText text layer emits (one implementation of the
# LLM-normalized-source -> wiki-page matching rule; same pattern as
# truth_extract_validate.py importing the shared emitter from truth_ingest).
from truth_fever import _sentence_pool

STOPWORDS = {'a', 'an', 'the', 'in', 'at', 'on', 'of', 'to', 'is', 'was',
             'were', 'are', 'been', 'be', 'has', 'have', 'had', 'his',
             'her', 'its', 'their', 'not', 'from', 'for', 'with', 'by'}

# Wikipedia dump markup brackets ("-LRB-" etc. survive tokenization as
# lrb/rrb/lsb/rsb) — artifacts, never paraphrase candidates. B2 only:
# these tokens never occur in claim text.
WIKI_TOKENS = {'lrb', 'rrb', 'lsb', 'rsb'}


def camel_split(s):
    return re.findall(r'[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|\d+', s)


def norm_token(w):
    w = w.lower().replace('\u2019', "'")
    return w[:-2] if w.endswith("'s") else w


def tokens_match(a, b):
    """Equal, or possessive-tolerant: 'winters' ~ "winter's" -> 'winter'."""
    if a == b:
        return True
    if a.rstrip('s') == b.rstrip('s') and len(a) > 3:
        return True
    return False


def find_seq(words, toks):
    n = len(toks)
    for i in range(len(words) - n + 1):
        if all(tokens_match(words[i + j], toks[j]) for j in range(n)):
            return i
    return -1


def load():
    claims = json.load(open(CLAIMS_PATH, encoding='utf-8'))['claims']
    subset_ev = json.load(open(EVIDENCE_PATH, encoding='utf-8'))
    return claims, {e['id']: e for e in subset_ev}, subset_ev


def mine_co_extraction(claims):
    pairs = Counter()
    for c in claims:
        qp = c['query']['relation']
        for e in c['evidence']:
            if e['relation'] != qp:
                pairs[(qp, e['relation'])] += 1
    return pairs


def mine_connectives(claims, ev_by_id):
    rows = []
    for c in claims:
        e = ev_by_id[c['id']]
        words = [norm_token(w) for w in
                 re.findall(r"[A-Za-z0-9']+", e['claim'])]
        args = c['query']['args']
        if len(args) != 2:
            continue
        t1 = [norm_token(w) for w in camel_split(args[0])]
        t2 = [norm_token(w) for w in camel_split(args[1])]
        i1, i2 = find_seq(words, t1), find_seq(words, t2)
        if i1 < 0 or i2 < 0 or i1 == i2:
            continue
        if i1 < i2:
            lo, hi = i1 + len(t1), i2
        else:
            lo, hi = i2 + len(t2), i1
        conn = words[lo:hi]
        pw = [w.lower() for w in camel_split(c['query']['relation'])]
        cand = sorted({w for w in conn
                       if w not in STOPWORDS and w not in pw and len(w) > 2})
        rows.append((c['id'], c['query']['relation'], pw, conn, cand))
    return rows


def mine_evidence_connectives(claims, subset_ev):
    """Miner B2: connective-phrase words from the EVIDENCE sentences.

    The evidence records were extracted from these sentences (the same
    sentences truth_fever.py emits as DocText). Anchoring each 2-arg
    record's camel-split args in its source-page sentence gives the
    predicate's evidence-side natural surface; content words differing
    from the predicate's words and both args' words are word-level
    candidates — the exact (assertion-token, doc-token) bridge the
    grounding attestation (bag_covers_sem) needs.
    """
    rows = []
    for c in claims:
        for ev in c.get('evidence', []):
            pred = ev.get('relation')
            args = ev.get('args') or []
            src = ev.get('source')
            if not pred or not src or len(args) != 2:
                continue
            pool, found = _sentence_pool(subset_ev, c['id'], src)
            if not found:
                continue
            pw = [w.lower() for w in camel_split(pred)]
            t1 = [norm_token(w) for w in camel_split(args[0])]
            t2 = [norm_token(w) for w in camel_split(args[1])]
            excl = set(pw) | set(t1) | set(t2)
            for text in pool:
                words = [norm_token(w) for w in
                         re.findall(r"[A-Za-z0-9']+", text)]
                i1, i2 = find_seq(words, t1), find_seq(words, t2)
                if i1 < 0 or i2 < 0 or i1 == i2:
                    continue
                if i1 < i2:
                    lo, hi = i1 + len(t1), i2
                else:
                    lo, hi = i2 + len(t2), i1
                conn = words[lo:hi]
                cand = sorted({w for w in conn
                               if w not in STOPWORDS and w not in WIKI_TOKENS
                               and w not in excl and len(w) > 2})
                if cand:
                    rows.append((c['id'], pred, pw, conn, cand))
    return rows


def main():
    claims, ev_by_id, subset_ev = load()
    pairs = mine_co_extraction(claims)
    rows = mine_connectives(claims, ev_by_id)
    rows2 = mine_evidence_connectives(claims, subset_ev)

    print('=== A. co-extraction whole-name candidates (query ~ evidence) ===')
    for (a, b), n in pairs.most_common():
        print(f'{n}  {a} ~ {b}')

    print('\n=== B. connective-phrase word candidates (claim text) ===')
    print('claim_id | predicate | predicate-words | connective | candidates')
    for cid, pred, pw, conn, cand in rows:
        print(f'{cid:>7} | {pred:<22} | {" ".join(pw):<22} | '
              f'{" ".join(conn):<40} | {" ".join(cand)}')

    print('\n=== B2. evidence-sentence connective word candidates ===')
    print('claim_id | predicate | predicate-words | connective | candidates')
    for cid, pred, pw, conn, cand in rows2:
        print(f'{cid:>7} | {pred:<22} | {" ".join(pw):<22} | '
              f'{" ".join(conn):<40} | {" ".join(cand)}')

    agg = Counter()
    preds_by_cand = {}
    for _, pred, _, _, cand in rows2:
        for w in cand:
            agg[w] += 1
            preds_by_cand.setdefault(w, set()).add(pred)
    print('\n=== B2 aggregated (candidate word -> count, proposing predicates) ===')
    for w, n in agg.most_common():
        print(f'{n}  {w}  <- {", ".join(sorted(preds_by_cand[w]))}')

    print(f'\nmined: {len(pairs)} whole-name candidates, '
          f'{len(rows)}/{len(claims)} claims with anchored connectives, '
          f'{len(rows2)} evidence-sentence anchored records')


if __name__ == '__main__':
    main()
