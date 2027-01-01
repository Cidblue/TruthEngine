/*
 * truth_verify.c — TruthEngine Target D: claim-verification runner.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2027-01-01 (Target 3: canonical key via truth_atom_key)
 *
 * Reads a manifest (TSV, 8 fields, header names in this order: claim_id,
 * kb_path, rel, arg1, arg2, functional, neg, gold — OC-037) produced by
 * tools/truth_fever.py emit (FEVER, 3-way) or tools/truth_hallumix.py
 * emit (HalluMix, binary). functional/neg are 0|1 flags (the extraction
 * template's y|n is also accepted; OC-045). For each claim:
 *   1. loads the per-claim .tl KB (evidence facts ONLY — the claim itself is
 *      never asserted; it is the query),
 *   2. forward-chains,
 *   3. issues a three-way STRUCTURAL verdict:
 *        SUPPORTS : the claim fact is present (base or derived),
 *        REFUTES  : the negated claim fact is present, OR the relation is
 *                   functional and a different arg2 holds for the same arg1,
 *        UNKNOWN  : neither (FEVER's NOT ENOUGH INFO — explicit-negation
 *                   semantics preserve "unknown"),
 *   4. runs the full truth_engine_audit outpoint scan.
 *   5. E2 semantic matching v1: when the structural verdict is UNKNOWN and the
 *      claim is positive (neg=0), fall back to analogical fact matching over
 *      the claim KB's positive DOMAIN facts via the TlDB3 dense layer:
 *        - relation similarity: lexical bigram-Dice kernel between the claim
 *          relation and each KB domain relation (untrained symbol embeddings
 *          carry no semantic signal, so the lexical kernel IS the v1 relation
 *          representation; documented limitation),
 *        - argument match: TlDB3 bilinear query tl_db_query > 0.5 (dense-layer
 *          object test; for a stored pair it reads ~1, otherwise cross-talk),
 *        - combined score = rel_sim x (object match ? 1.0 : OBJ_W).
 *        - a score >= T_SYN flips the verdict to SUPPORTS; the analogical
 *          object mass (tl_db_decode, temperature T=1) is reported too.
 *      Arity discipline: a binary query matches only binary facts, a unary
 *      query only unary facts (stored as self-pairs). The claim's own relation
 *      is excluded (same-relation different-object is altered-value territory,
 *      handled by the functional-conflict path). Meta relations (Prov*,
 *      Mention, Before*) and negated facts are excluded.
 *      Thresholds: --tsyn (default 0.30) and --objw (default 0.80), chosen on
 *      the HalluMix h006 `Holding` vs `Using` FN (KU3); every flip is logged
 *      with its score in the results CSV and the summary.
 *
 *      E2 also FIXES the functional-conflict path (REFUTES path 2): the old
 *      code passed a 1-arg pattern to tl_kb_match_neg, which requires pattern
 *      arity == fact arity, so the path could never match a 2-arg fact (dead
 *      code since Target D). The pattern is now {arg1, NULL} with n_args=2
 *      (NULL = wildcard), so a functional relation with a different arg2 in
 *      the KB correctly REFUTES.
 *
 *   6. Findings → verdict derivation (E3.5 scope f slice 2, design doc §4.7):
 *      the structural verdict is the PROPOSAL; the audit findings may amend
 *      it. Rule 1 (attested support, `truth_engine_derive_verdict`): a
 *      SUPPORT whose every Prov row for the exact claim tuple is flagged
 *      "Added Inapplicable Data" (assertion content not attested by the
 *      corpus text) is CIRCULAR support (OC-010) — demoted to UNKNOWN.
 *      Never REFUTES (absence of attestation is not contradiction); declines
 *      on rule-derived support (no Prov backing) and negated claims
 *      (grounding v1 exempts ProvNeg rows). CSV carries a `demoted` column;
 *      the summary lists every demotion.
 *
 * Outputs: per-claim results CSV (claim_id,gold,verdict,correct,n_findings,
 * findings,fallback,sim,tlq,matched_rel,demoted,confidence,basis) + an aggregate
 * summary (accuracy
 * overall, per gold label, confusion counts, per-outpoint finding totals, the
 * findings→verdict derivation report, the E2 fallback section (parameters,
 * flips with scores, per-UNKNOWN-claim best candidates), the E5 per-source
 * track records (label-free: ProvSrc-attributed assertions vs findings
 * attributed to them, Skill 10), and the Skill-12 calibrated-confidence
 * section (per-verdict tier + tier x gold calibration table; gold is
 * EVALUATION data only — tiers compute from the KB + findings).
 *
 * Layer 2 program (design doc §2): includes ONLY tl_lang.h/truth_engine.h
 * + C stdlib. Build (per docs/memory/lessons_critical.md; sem_synonymy.c
 * joined with E2 v2 — a single-file build fails to link):
 *   gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src/truth_verify.c src/sem_synonymy.c -lm
 * Run from the PROJECT ROOT:
 *   bin_truth_verify.exe [--binary] [--merge-shared-ids] [--tsyn V] [--objw V]
 *                        [--grades <out.jsonl>] [manifest.tsv]
 *                        [results.csv] [summary.txt]
 *   --binary : HalluMix binary mode (gold 0=faithful, 1=hallucinated; correct
 *              iff verdict matches support status). Without it, gold is the
 *              3-way FEVER label (SUPPORTS/REFUTES/NOT ENOUGH INFO).
 *   Multi-KB (3b, design doc §13): a row's kb_path may be a ';'-separated
 *              list of up to 8 .tl files — merged into ONE evidence pool
 *              (accumulate-load + a single forward-chain), ONE verdict per
 *              claim. Relation overlap is expected (shared §4 conventions);
 *              shared CONSTANTS across a row's files REFUSE the run
 *              (belt-style cleanup, exit 1) unless --merge-shared-ids
 *              asserts the overlap is intentional.
 *   --grades : Phase 3 delivery — also write the machine-readable per-claim
 *              grading export (JSONL: header, one record per claim, summary
 *              trailer; schema truth-grades/1, design doc §4.16). Opt-in:
 *              without the flag no grades file is written and the results
 *              CSV + summary text are byte-identical to a plain run.
 *   Non-vacuity (OC-049): the run REFUSES to verify nothing while reporting
 *              success. Exit 1 + ERROR on stderr, no receipt written (or the
 *              partial one removed), when: the manifest yields 0 rows valid
 *              for the current mode (e.g. numeric 0|1 golds without
 *              --binary), the manifest is empty/header-only, every row's KB
 *              fails to load, or any output path IS the manifest. A receipt
 *              is valid only with claims > 0 AND exit 0.
 *   Startup KB pre-pass (§13 open item 2, Oct 14 2026): BEFORE any output is
 *              opened, every countable row's kb_path is resolved and run
 *              through the SAME identity guard the per-row load uses (shared
 *              kb_row_resolve / kb_row_guard — they cannot drift), and every
 *              DISTINCT .tl file is read and parsed exactly once into a cache
 *              the loop then loads from. Two effects: (a) a §13 structural
 *              refusal (malformed/duplicate list, shared constants, bad or
 *              false Namespace declaration) is a clean exit 1 that NEVER
 *              creates an artifact — so it no longer has to destroy one, and
 *              a PREVIOUS receipt at the output paths survives (v1 truncated
 *              it on fopen and then removed it); (b) no per-row re-parse cost
 *              on shared-KB corpora (a 69-row corpus parsed its KB 69 times
 *              before). A missing/unparseable file is still ROW-SKIPPABLE,
 *              reported per claim as before — only structural refusals moved
 *              to startup. The exit code remains the gate.
 * Flags: --disable <outpoint name> (repeatable; Target 11 leave-one-out mask).
 * Defaults: evals/truth/fever/{manifest.tsv, verify_results.csv, verify_summary.txt}
 */

#define TENSOR_LOGIC_IMPLEMENTATION
#define TL_LANG_IMPLEMENTATION
#include "truth_engine.h"
#include "sem_synonymy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>

#define MAX_FINDINGS 64
#define MAX_OUTPOINTS 16
#define LINE_CAP 1024

/* ---- E2 semantic matching v1 parameters ------------------------------- */

#define TL_DIM 128          /* TlDB3 embedding dimension (power of 2)       */
#define TL_SEED 20260901u   /* fixed per-instance RNG seed (determinism)    */
#define T_SYN_DEFAULT 0.30f /* synonym-support threshold (chosen on h006)   */
#define OBJ_W_DEFAULT 0.80f /* object-mismatch weight                       */
#define E2_MAX_FLIPS 128    /* summary flip/candidate log capacity          */

static float e2_tsyn = T_SYN_DEFAULT;
static float e2_objw = OBJ_W_DEFAULT;

/* Semantic-synonymy model (E2 v2 relation similarity). Trained on labeled
 * synonym pairs; provides general semantic equivalence that the bigram-Dice
 * kernel cannot see (e.g. Holding~Using). NULL = disabled. */
static SemSynonymy *e2_sem = NULL;

/* Token-level semantic attestation for the grounding detector (E3.5 scope f
 * slice 6): the same trained model, queried per (content-token, doc-token).
 * Tokens are already lowercase from the grounding tokenizers; the service
 * lookup is exact, so only lowercase-vocabulary pairs (word paraphrases
 * such as count~number) can attest — capitalized whole-name pairs
 * (Holding~Using) never match here by construction. */
static float sem_tok_sim(const char *a, const char *b, void *ctx) {
    return sem_synonymy_similarity((SemSynonymy *)ctx, a, b);
}

/* Debug trace log (NULL = disabled). */
static FILE *dbg = NULL;

typedef struct {
    int n_total;
    int n_correct;
    /* confusion[gold][verdict] counts; gold: 0=SUP 1=REF 2=NEI,
     * verdict: 0=SUP 1=REF 2=UNKNOWN */
    int confusion[3][3];
} Stats;
/* E4 item 2: Wilson 95% CI for proportion correct/n */
typedef struct { double center, lower, upper; } WilsonCI;
static WilsonCI wilson_ci(int correct, int n) {
    WilsonCI c = {0.0, 0.0, 0.0};
    if (n <= 0) return c;
    const double z = 1.959964;
    const double ph = (double)correct / (double)n;
    const double zn = z * z;
    const double denom = 1.0 + zn / (double)n;
    const double center = (ph + zn / (2.0 * (double)n)) / denom;
    const double half = z / denom * sqrt(ph*(1.0-ph)/(double)n + zn/(4.0*(double)n*(double)n));
    c.center = center; c.lower = center - half; c.upper = center + half;
    if (c.lower < 0.0) c.lower = 0.0;
    if (c.upper > 1.0) c.upper = 1.0;
    return c;
}

static const char *GOLD_NAMES[3] = {"SUPPORTS", "REFUTES", "NOT ENOUGH INFO"};

static int gold_index(const char *g) {
    if (strcmp(g, "SUPPORTS") == 0) return 0;
    if (strcmp(g, "REFUTES") == 0) return 1;
    if (strcmp(g, "NOT ENOUGH INFO") == 0) return 2;
    return -1;
}

static int verdict_index(const char *v) {
    if (strcmp(v, "SUPPORTS") == 0) return 0;
    if (strcmp(v, "REFUTES") == 0) return 1;
    return 2;
}

/* ==== Phase 3 delivery: machine-readable grading export (JSONL) ========
 * One JSON object per line, written only when --grades <path> is given, so
 * every pre-existing receipt (results CSV + summary text) stays
 * byte-identical. Records: "header" (schema + corpus + parameters),
 * "claim" (one per manifest line: query, structural proposal, findings,
 * derived verdict + basis, fallback, confidence tier, pluspoint coverage),
 * "summary" (the corpus aggregates the text summary reports). Hand-rolled
 * writer — Layer 2 is C stdlib only. Schema documented in the design doc
 * §4.16; validated by tools/truth_grade_check.py (which cross-checks every
 * field against the CSV, the independent artifact). */
#define TRUTH_GRADES_SCHEMA "truth-grades/1"

static FILE *gr = NULL;    /* grades export stream (NULL = disabled) */

/* JSON string escape into out (always NUL-terminates; truncates rather than
 * overflow, so a pathological string yields a short VALID string). Escapes
 * backslash, double quote, and every control character — mandatory because
 * finding outpoint names contain literal quotes (Assumed "Identities" Not
 * Identical) and `location`/`detail` are free text. */
static void jesc(const char *s, char *out, size_t cap) {
    size_t o = 0;
    if (!out || cap == 0) return;
    if (!s) { out[0] = '\0'; return; }
    for (; *s && o + 7 < cap; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
        else if (c == '\n') { out[o++] = '\\'; out[o++] = 'n'; }
        else if (c == '\r') { out[o++] = '\\'; out[o++] = 'r'; }
        else if (c == '\t') { out[o++] = '\\'; out[o++] = 't'; }
        else if (c < 0x20) o += (size_t)snprintf(out + o, cap - o, "\\u%04x", c);
        else out[o++] = (char)c;
    }
    out[o] = '\0';
}

/* Write a JSON string literal (escaped). `or_null` writes null for an empty
 * string — used for absent optionals so a consumer sees absence, not "". */
static void jstr(FILE *f, const char *s, int or_null) {
    char buf[512];
    if (or_null && (!s || !s[0])) { fputs("null", f); return; }
    jesc(s, buf, sizeof(buf));
    fputc('"', f);
    fputs(buf, f);
    fputc('"', f);
}

/* CSV field escape (RFC 4180): inside a quoted field every embedded double
 * quote must be DOUBLED. The writer used to emit them raw, which made the
 * results CSV mis-parse for the first corpus whose outpoint names contain
 * literal quotes (the demo's Assumed "Identities" Not Identical) — caught by
 * tools/truth_grade_check.py's CSV/JSONL cross-check, not by eye. */
static void cesc(const char *s, char *out, size_t cap) {
    size_t o = 0;
    if (!out || cap == 0) return;
    if (!s) { out[0] = '\0'; return; }
    for (; *s && o + 2 < cap; s++) {
        if (*s == '"') out[o++] = '"';
        out[o++] = *s;
    }
    out[o] = '\0';
}

/* Read an entire file into a malloc'd NUL-terminated buffer. */
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    long sz;
    char *buf;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf);
        fclose(f);
        return NULL;
    }
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

/* ==== 3b multi-KB (design doc §13, Oct 4, 2026) ==========================
 * A manifest row's kb_path may be a ';' -separated LIST of .tl files
 * (';' because ':' is a Windows drive letter). The files are loaded into
 * ONE KB (tl_kb_load accumulates: facts dedup, rules append) and
 * forward-chained ONCE — a merged evidence pool with a single verdict per
 * claim. Single-path rows take the same sequence as before (byte-identical
 * receipts).
 *
 * Identity contract: RELATIONS are the shared language of every corpus
 * (design §4 conventions — Prov, SourceRank, EntityClass, ...), so overlap
 * there is expected. CONSTANTS are the per-corpus identity namespace (E00,
 * T01, p0001, D00, ...) — two files that BOTH define a constant would
 * silently conflate identities in the merged pool (the merge-equivalent of
 * OC-049's silent vacuous run). So any shared constant between files of
 * one row REFUSES the run (belt-style cleanup, exit 1) unless
 * --merge-shared-ids asserts the overlap is intentional (e.g. splitting
 * one corpus across two files).
 *
 * Namespace gate (design §13, Oct 13, 2026 — the intake-namespace future
 * shipped): an intake run with --namespace NS mints every id as NS_... and
 * emits the declaration FACT `Namespace(NS).` A row whose files ALL declare
 * a namespace and whose namespaces are pairwise DISTINCT skips the
 * shared-token refusal entirely — the declarations assert prefix-disjoint
 * identity, so a remaining shared token is shared §4 vocabulary (class
 * names, tier names, relation names in schema rows), never a conflation.
 * The gate is SOUND, not trusting: a declared-namespace file containing a
 * BARE minted-id-shaped constant (E00 / T01 / S1 / P0001 / D00) is itself
 * refused — the declaration asserts every identity token carries the
 * prefix, and a false declaration would smuggle unprefixed identity back
 * into the merge. Everything else keeps v1 behavior byte-for-byte: same
 * namespace in two files, mixed declared/undeclared, or no declarations at
 * all → the shared-token loop (and --merge-shared-ids) as before. A file
 * with more than one Namespace fact, or a wrong-arity one, refuses like a
 * duplicate path (an ambiguous declaration cannot gate anything). */

#define KB_LIST_MAX 8

/* Split a kb_path field on ';' in place. Returns the segment count, or -1
 * on an empty segment / more than KB_LIST_MAX files. */
static int split_kb_list(char *field, char *paths[], int max) {
    int n = 0;
    char *p = field;
    if (!field || !*field) return -1;
    for (;;) {
        char *q = strchr(p, ';');
        if (n >= max) return -1;
        if (q) *q = '\0';
        if (!*p) return -1;               /* empty segment */
        paths[n++] = p;
        if (!q) break;
        p = q + 1;
    }
    return n;
}

/* Relations whose arguments are declarations/metadata (class names, level
 * names, surface text, namespace names) rather than entity identities.
 * Mirror of tools/truth_ingest.py's DECL_RELATIONS, plus the purely
 * metadata relations that are RESERVED but not in the intake's declaration
 * set (EntityClass, Namespace, MentionText, DocText). Skipping these args
 * in the identity set lets distinct corpora legitimately share vocabulary
 * (e.g. `Thing`, `L1`, `Place`) without the §13 shared-identity guard
 * refusing the merge. Entity ids that appear in declaration relations are
 * still collected when they occur in domain facts. */
static const char *const DECL_RELATIONS[] = {
    "SourceRank", "RelReq", "Importance", "Target",
    "SchemaArg1", "ExpectedWindow", "SameAs", "SourceTime",
    "TierAbove", "SlotClass", "RelationEq",
    "EntityClass", "Namespace", "MentionText", "DocText",
};
#define N_DECL_RELATIONS (sizeof(DECL_RELATIONS) / sizeof(DECL_RELATIONS[0]))

static int is_decl_rel(const char *name) {
    if (!name || !name[0]) return 0;
    for (size_t i = 0; i < N_DECL_RELATIONS; i++)
        if (strcmp(DECL_RELATIONS[i], name) == 0) return 1;
    return 0;
}

/* Set of IDENTITY tokens a parsed program uses. FACT args are ground
 * strings regardless of case — this is where the per-corpus namespaces
 * live (E00, T01, D00 uppercase; Prov statement ids like p0001 lowercase)
 * and a cross-file collision conflates identities. RULE args are collected
 * uppercase-only: a lowercase rule arg is a VARIABLE (tl_lang's convention)
 * and x/y/z are shared by every rule on earth — not identity. Linear
 * storage is fine at corpus scale (a few thousand tokens; O(n*m) scan). */
typedef struct { char **v; int n, cap; } ConstSet;

static void constset_add(ConstSet *s, const char *name) {
    if (!name || !name[0]) return;
    for (int i = 0; i < s->n; i++)
        if (strcmp(s->v[i], name) == 0) return;
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 64;
        s->v = (char **)realloc(s->v, (size_t)s->cap * sizeof(char *));
    }
    if (!s->v) { s->n = s->cap = 0; return; }
    s->v[s->n] = strdup(name);
    if (s->v[s->n]) s->n++;
}

static void constset_collect(ConstSet *s, const TlProgram *prog) {
    for (size_t i = 0; i < prog->n_stmts; i++) {
        const TlStmt *st = &prog->stmts[i];
        if (st->kind == TL_STMT_FACT) {
            /* Declaration relations carry metadata, not entity identity.
             * Skip their args so shared vocabulary (class/level names) does
             * not trigger a false shared-identity refusal across KBs. */
            if (is_decl_rel(st->name)) continue;
            for (size_t j = 0; j < st->n_args; j++) constset_add(s, st->args[j].name);
        } else if (st->kind == TL_STMT_RULE) {
            for (size_t j = 0; j < st->n_args; j++) {
                const char *nm = st->args[j].name;
                if (nm && nm[0] >= 'A' && nm[0] <= 'Z') constset_add(s, nm);
            }
            for (size_t j = 0; j < st->n_body; j++)
                for (size_t k = 0; k < st->body[j].n_args; k++) {
                    const char *nm = st->body[j].args[k].name;
                    if (nm && nm[0] >= 'A' && nm[0] <= 'Z') constset_add(s, nm);
                }
        }
    }
}

/* Namespace declarations (design §13): collect the file's declared identity
 * namespace from its `Namespace(ns).` FACT. Returns:
 *    1  exactly one well-formed Namespace(ns) fact — ns copied to out
 *    0  no declaration
 *   -1  malformed (wrong arity / empty arg / more than one fact) — the
 *       caller must refuse: an ambiguous declaration cannot gate anything */
static int prog_namespace(const TlProgram *prog, char *out, size_t cap) {
    int found = 0;
    for (size_t i = 0; i < prog->n_stmts; i++) {
        const TlStmt *st = &prog->stmts[i];
        if (st->kind != TL_STMT_FACT || !st->name ||
            strcmp(st->name, "Namespace") != 0)
            continue;
        if (st->n_args != 1 || !st->args[0].name || !st->args[0].name[0])
            return -1;
        if (found)
            return -1;   /* second declaration — ambiguous */
        snprintf(out, cap, "%s", st->args[0].name);
        found = 1;
    }
    return found;
}

/* BARE minted-id-shaped token detector (the namespace gate's soundness
 * check): a token shaped exactly like an intake-minted id with NO prefix —
 * E + digits, T + digits, S + digits, P + digits, or D + digits (the five
 * id families mint_ids / emit_tl produce). A file that DECLARES a namespace
 * must contain none of these as fact args or uppercase rule constants:
 * the declaration asserts every identity token carries the prefix. A bare
 * id here means the declaration is false (a hand-built file, or an intake
 * run that minted before prefixing) — accepting it would smuggle
 * unprefixed identity into the merged pool behind the gate's assertion.
 * Vocabulary tokens (person, Official, L3, relation names) never match
 * this shape: a digit-only tail after a single capital letter. */
static int token_is_bare_minted_id(const char *t) {
    if (!t || (t[0] != 'E' && t[0] != 'T' && t[0] != 'S' &&
               t[0] != 'P' && t[0] != 'D'))
        return 0;
    if (t[1] < '0' || t[1] > '9') return 0;
    for (const char *q = t + 1; *q; q++)
        if (*q < '0' || *q > '9') return 0;
    return 1;
}

/* Scan a program's identity positions (all fact args + uppercase rule
 * args — the same positions constset_collect collects) for a bare
 * minted-shaped id. Returns the offending token or NULL. */
static const char *prog_find_bare_id(const TlProgram *prog) {
    for (size_t i = 0; i < prog->n_stmts; i++) {
        const TlStmt *st = &prog->stmts[i];
        if (st->kind == TL_STMT_FACT) {
            for (size_t j = 0; j < st->n_args; j++)
                if (token_is_bare_minted_id(st->args[j].name))
                    return st->args[j].name;
        } else if (st->kind == TL_STMT_RULE) {
            for (size_t j = 0; j < st->n_args; j++) {
                const char *nm = st->args[j].name;
                if (nm && nm[0] >= 'A' && nm[0] <= 'Z' &&
                    token_is_bare_minted_id(nm))
                    return nm;
            }
            for (size_t j = 0; j < st->n_body; j++)
                for (size_t k = 0; k < st->body[j].n_args; k++) {
                    const char *nm = st->body[j].args[k].name;
                    if (nm && nm[0] >= 'A' && nm[0] <= 'Z' &&
                        token_is_bare_minted_id(nm))
                        return nm;
                }
        }
    }
    return NULL;
}

static void constset_free(ConstSet *s) {
    for (int i = 0; i < s->n; i++) free(s->v[i]);
    free(s->v);
    s->v = NULL; s->n = s->cap = 0;
}

/* First shared constant between two sets, or NULL. One sample is enough —
 * the refusal message names the collision, not the full intersection.
 * Read-only: the cache shares these sets across the whole run. */
static const char *constset_shared(const ConstSet *a, const ConstSet *b) {
    for (int i = 0; i < a->n; i++)
        for (int j = 0; j < b->n; j++)
            if (strcmp(a->v[i], b->v[j]) == 0) return a->v[i];
    return NULL;
}

/* ==== §13 startup KB pre-pass: the parse cache ==========================
 * A row's kb_path is a ';' -list, and the SAME file recurs across rows
 * (TIME: 69 rows over one KB; extclaim: 24 rows over a fact KB + a rule
 * sidecar). v1 read + tl_parse'd every file of every row — a 69-row corpus
 * parsed its KB 69 times — and the §13 identity guard only ran INSIDE the
 * per-row load, i.e. AFTER the results/grades outputs were already open, so
 * a refusal had to destroy them (belt-style cleanup).
 *
 * The cache parses each DISTINCT path exactly once and keeps it for the
 * whole run. That is sound because both the parser and the loader COPY:
 * tl_parse interns every name into the program's own arena (tl_lang.h:1099
 * and friends) and tl_kb_load re-interns each name into the KB's arena
 * (tl_str_arena_intern, tl_lang.h:1544 / 1674-1695), so one cached parse is
 * CONST input to any number of KB loads with no aliasing — a cached
 * TlProgram is never mutated by a load. The read buffer is kept alongside
 * the program for the cache's lifetime (the standing assumption in the v1
 * code: tl_parse output may alias it).
 *
 * The startup pre-pass then runs the SAME per-row guard over every countable
 * row BEFORE any output is opened, so a §13 refusal is a clean exit 1 that
 * never creates — and so never has to destroy — a receipt. Stated semantics
 * change: the incumbent receipt at the output paths now SURVIVES a refused
 * run (v1 truncated it on fopen and then removed it). The exit code remains
 * the gate — a receipt is valid only with claims > 0 AND exit 0, per this
 * file's header contract. */
#define KB_CACHE_MAX 128

typedef struct {
    char      *path;    /* owned: the path as written in the manifest */
    char      *text;    /* owned: read buffer (parser may alias it) */
    int64_t    mtime;   /* file modification time (for cache invalidation) */
    TlProgram  prog;    /* owned parse result (valid iff ok) */
    ConstSet   ids;     /* owned: identity tokens this file defines */
    char       ns[64];  /* declared Namespace(ns); "" when none */
    int        ns_rc;   /* prog_namespace(): 1 declared / 0 none / -1 malformed */
    int        ok;      /* 1 = read + parsed; 0 = unreadable or parse error */
} KbFile;

typedef struct {
    KbFile v[KB_CACHE_MAX];
    int    n;
} KbCache;

static void kb_cache_free(KbCache *c) {
    if (!c) return;
    for (int i = 0; i < c->n; i++) {
        constset_free(&c->v[i].ids);
        tl_program_free(&c->v[i].prog);
        free(c->v[i].text);
        free(c->v[i].path);
    }
    c->n = 0;
}

/* Forward declarations. */
static int kb_cache_load_from_disk(KbCache *c, const char *cache_path);
static int kb_cache_save_to_disk(KbCache *c, const char *cache_path);

/* Get file modification time. Returns 0 on error. */
static int64_t kb_file_mtime(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return (int64_t)st.st_mtime;
}

/* Save the KbCache to a disk file. Returns 1 on success, 0 on failure.
 * Format: magic "KBC1" + version + entry_count, then per entry:
 *   path (str), mtime (i64), ok (u32), ns (str), ns_rc (i32),
 *   ids_count (u32) + ids (str array), prog (serialized via tmp file).
 * Each entry's program is saved to a temp file via tl_program_save, read
 * back into a buffer, and written inline. */
static int kb_cache_save_to_disk(KbCache *c, const char *cache_path) {
    if (!c || !cache_path) return 0;
    FILE *f = fopen(cache_path, "wb");
    if (!f) return 0;
    int ok = 1;
    do {
        /* Header */
        if (fwrite("KBC1", 1, 4, f) != 4) { ok = 0; break; }
        uint32_t ver = 1;
        if (fwrite(&ver, sizeof(ver), 1, f) != 1) { ok = 0; break; }
        if (fwrite(&c->n, sizeof(c->n), 1, f) != 1) { ok = 0; break; }
        
        for (int i = 0; i < c->n; i++) {
            KbFile *e = &c->v[i];
            /* Path */
            uint32_t plen = e->path ? (uint32_t)strlen(e->path) : 0;
            if (fwrite(&plen, sizeof(plen), 1, f) != 1) { ok = 0; break; }
            if (plen > 0 && fwrite(e->path, 1, plen, f) != plen) { ok = 0; break; }
            /* Mtime */
            if (fwrite(&e->mtime, sizeof(e->mtime), 1, f) != 1) { ok = 0; break; }
            /* ok flag */
            if (fwrite(&e->ok, sizeof(e->ok), 1, f) != 1) { ok = 0; break; }
            /* ns */
            uint32_t nlen = (uint32_t)strlen(e->ns);
            if (fwrite(&nlen, sizeof(nlen), 1, f) != 1) { ok = 0; break; }
            if (nlen > 0 && fwrite(e->ns, 1, nlen, f) != nlen) { ok = 0; break; }
            /* ns_rc */
            if (fwrite(&e->ns_rc, sizeof(e->ns_rc), 1, f) != 1) { ok = 0; break; }
            /* ids */
            if (fwrite(&e->ids.n, sizeof(e->ids.n), 1, f) != 1) { ok = 0; break; }
            for (int j = 0; j < e->ids.n; j++) {
                uint32_t ilen = e->ids.v[j] ? (uint32_t)strlen(e->ids.v[j]) : 0;
                if (fwrite(&ilen, sizeof(ilen), 1, f) != 1) { ok = 0; break; }
                if (ilen > 0 && fwrite(e->ids.v[j], 1, ilen, f) != ilen) { ok = 0; break; }
            }
            if (!ok) break;
            /* Program: save to temp file, read bytes, write inline */
            char tmpname[256];
            snprintf(tmpname, sizeof(tmpname), "%s.prog", cache_path);
            if (!tl_program_save(&e->prog, tmpname)) { ok = 0; break; }
            FILE *tf = fopen(tmpname, "rb");
            if (!tf) { ok = 0; break; }
            fseek(tf, 0, SEEK_END);
            long psz = ftell(tf);
            rewind(tf);
            if (psz < 0) { fclose(tf); ok = 0; break; }
            uint32_t prog_size = (uint32_t)psz;
            if (fwrite(&prog_size, sizeof(prog_size), 1, f) != 1) { fclose(tf); ok = 0; break; }
            char *buf = (char*)malloc(psz > 0 ? psz : 1);
            if (!buf) { fclose(tf); ok = 0; break; }
            if (fread(buf, 1, psz, tf) != (size_t)psz) { free(buf); fclose(tf); ok = 0; break; }
            if (psz > 0 && fwrite(buf, 1, psz, f) != (size_t)psz) { free(buf); fclose(tf); ok = 0; break; }
            free(buf);
            fclose(tf);
            remove(tmpname);
        }
    } while (0);
    fclose(f);
    return ok;
}

/* Load the KbCache from a disk file previously saved by kb_cache_save_to_disk.
 * Returns 1 on success, 0 on failure (file missing, bad magic, version
 * mismatch, read error). On success, the cache is populated and ready for
 * use; the caller must still check mtime validity before trusting entries
 * (kb_cache_get() does this automatically). */
static int kb_cache_load_from_disk(KbCache *c, const char *cache_path) {
    if (!c || !cache_path) return 0;
    FILE *f = fopen(cache_path, "rb");
    if (!f) return 0;
    int ok = 1;
    do {
        char magic[5];
        if (fread(magic, 1, 4, f) != 4) { ok = 0; break; }
        magic[4] = '\0';
        if (strcmp(magic, "KBC1") != 0) { ok = 0; break; }
        uint32_t ver;
        if (fread(&ver, sizeof(ver), 1, f) != 1) { ok = 0; break; }
        if (ver != 1) { ok = 0; break; }
        int n_entries;
        if (fread(&n_entries, sizeof(n_entries), 1, f) != 1) { ok = 0; break; }
        if (n_entries < 0 || n_entries > KB_CACHE_MAX) { ok = 0; break; }

        for (int i = 0; i < n_entries; i++) {
            if (c->n >= KB_CACHE_MAX) { ok = 0; break; }
            KbFile *e = &c->v[c->n];
            memset(e, 0, sizeof(*e));

            /* Path */
            uint32_t plen;
            if (fread(&plen, sizeof(plen), 1, f) != 1) { ok = 0; break; }
            if (plen > 0) {
                e->path = (char*)malloc(plen + 1);
                if (!e->path) { ok = 0; break; }
                if (fread(e->path, 1, plen, f) != plen) { free(e->path); e->path = NULL; ok = 0; break; }
                e->path[plen] = '\0';
            } else {
                e->path = NULL;
            }
            /* Mtime */
            if (fread(&e->mtime, sizeof(e->mtime), 1, f) != 1) { ok = 0; break; }
            /* ok flag */
            uint32_t ok_flag;
            if (fread(&ok_flag, sizeof(ok_flag), 1, f) != 1) { ok = 0; break; }
            e->ok = (int)ok_flag;
            /* ns */
            uint32_t nlen;
            if (fread(&nlen, sizeof(nlen), 1, f) != 1) { ok = 0; break; }
            if (nlen > 0 && nlen < sizeof(e->ns)) {
                if (fread(e->ns, 1, nlen, f) != nlen) { ok = 0; break; }
                e->ns[nlen] = '\0';
            } else {
                e->ns[0] = '\0';
                if (nlen > 0) {
                    char skip[256];
                    uint32_t remaining = nlen;
                    while (remaining > 0) {
                        size_t chunk = remaining < 256 ? remaining : 256;
                        if (fread(skip, 1, chunk, f) != chunk) { ok = 0; break; }
                        remaining -= (uint32_t)chunk;
                    }
                    if (!ok) break;
                }
            }
            /* ns_rc */
            if (fread(&e->ns_rc, sizeof(e->ns_rc), 1, f) != 1) { ok = 0; break; }
            /* ids */
            int32_t ids_n;
            if (fread(&ids_n, sizeof(ids_n), 1, f) != 1) { ok = 0; break; }
            e->ids.n = 0;
            e->ids.cap = ids_n > 0 ? ids_n : 1;
            e->ids.v = (char**)calloc(e->ids.cap, sizeof(char*));
            if (!e->ids.v) { ok = 0; break; }
            for (int j = 0; j < ids_n; j++) {
                uint32_t ilen;
                if (fread(&ilen, sizeof(ilen), 1, f) != 1) { ok = 0; break; }
                if (ilen > 0) {
                    char *buf = (char*)malloc(ilen + 1);
                    if (!buf) { ok = 0; break; }
                    if (fread(buf, 1, ilen, f) != ilen) { free(buf); ok = 0; break; }
                    buf[ilen] = '\0';
                    e->ids.v[e->ids.n] = strdup(buf);
                    if (e->ids.v[e->ids.n]) e->ids.n++;
                    free(buf);
                }
                if (!ok) break;
            }
            if (!ok) break;
            /* Program: read inline bytes, write to temp file, load */
            uint32_t prog_size;
            if (fread(&prog_size, sizeof(prog_size), 1, f) != 1) { ok = 0; break; }
            char *prog_buf = (char*)malloc(prog_size > 0 ? prog_size : 1);
            if (!prog_buf) { ok = 0; break; }
            if (prog_size > 0 && fread(prog_buf, 1, prog_size, f) != prog_size) {
                free(prog_buf); ok = 0; break;
            }
            char tmpname[256];
            snprintf(tmpname, sizeof(tmpname), "%s.prog", cache_path);
            FILE *tf = fopen(tmpname, "wb");
            if (!tf) { free(prog_buf); ok = 0; break; }
            if (prog_size > 0 && fwrite(prog_buf, 1, prog_size, tf) != prog_size) {
                free(prog_buf); fclose(tf); ok = 0; break;
            }
            free(prog_buf);
            fclose(tf);
            if (!tl_program_load(&e->prog, tmpname)) {
                e->ok = 0;   /* program failed to load — mark as unreadable */
            }
            remove(tmpname);
            e->text = NULL;  /* text not cached; prog owns its strings */
            c->n++;
        }
        if (!ok) break;
    } while (0);
    fclose(f);
    if (!ok) {
        kb_cache_free(c);
    }
    return ok;
}
static int kb_cache_get(KbCache *c, const char *path) {
    /* Check if already cached (from disk or earlier in this run). */
    for (int i = 0; i < c->n; i++) {
        if (strcmp(c->v[i].path, path) == 0) {
            /* Mtime invalidation: if the file changed, re-parse. */
            int64_t mt = kb_file_mtime(path);
            if (mt > 0 && mt != c->v[i].mtime) {
                constset_free(&c->v[i].ids);
                tl_program_free(&c->v[i].prog);
                free(c->v[i].text);
                c->v[i].text = NULL;
                c->v[i].mtime = mt;
                if (dbg) fprintf(dbg, "kb re-parse (mtime changed): %s\n", path);
                c->v[i].text = read_file(path);
                if (!c->v[i].text) { c->v[i].ok = 0; return i; }
                c->v[i].prog = tl_parse(c->v[i].text);
                if (!tl_program_ok(&c->v[i].prog)) {
                    fprintf(stderr, "PARSE ERROR in %s: %s\n", path, c->v[i].prog.err);
                    c->v[i].ok = 0;
                    return i;
                }
                constset_collect(&c->v[i].ids, &c->v[i].prog);
                c->v[i].ns_rc = prog_namespace(&c->v[i].prog, c->v[i].ns, sizeof(c->v[i].ns));
                c->v[i].ok = 1;
            }
            return i;
        }
    }
    if (c->n >= KB_CACHE_MAX) return -1;
    /* Cache miss — read + parse. */
    if (dbg) fprintf(dbg, "kb parse: %s\n", path);
    KbFile *e = &c->v[c->n];
    memset(e, 0, sizeof(*e));
    e->path = strdup(path);
    if (!e->path) return -1;
    e->mtime = kb_file_mtime(path);
    e->text = read_file(path);
    if (!e->text) { e->ok = 0; return c->n++; }
    e->prog = tl_parse(e->text);
    if (!tl_program_ok(&e->prog)) {
        fprintf(stderr, "PARSE ERROR in %s: %s\n", path, e->prog.err);
        e->ok = 0;
        return c->n++;
    }
    constset_collect(&e->ids, &e->prog);
    e->ns_rc = prog_namespace(&e->prog, e->ns, sizeof(e->ns));
    e->ok = 1;
    return c->n++;
}

/* Resolve one row's kb_path into cached file indices: split the ';' -list,
 * refuse an empty segment / more than KB_LIST_MAX files / a duplicate path,
 * and parse each DISTINCT path once. Shared by the startup pre-pass and the
 * per-row load so the two resolve a row IDENTICALLY (the row_countable
 * discipline, applied to the list). Returns 1 (resolved), 0 (a file failed
 * to read/parse — row-skippable), -1 (structural refusal; why_out set).
 * paths[] receives segment pointers into buf. */
static int kb_row_resolve(KbCache *cache, const char *kb_field,
                          char *buf, size_t buf_cap, char **paths,
                          int *idx, int *n_out, const char **why_out) {
    int i, j;
    *why_out = NULL;
    if (strlen(kb_field) >= buf_cap) {
        *why_out = "kb_path exceeds the line buffer";
        return -1;
    }
    snprintf(buf, buf_cap, "%s", kb_field);
    int n = split_kb_list(buf, paths, KB_LIST_MAX);
    if (n < 0) {
        *why_out = "malformed kb_path (empty segment or more than 8 files)";
        return -1;
    }
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++)
            if (strcmp(paths[i], paths[j]) == 0) {
                *why_out = "duplicate kb path in the row's list";
                return -1;
            }
    for (i = 0; i < n; i++) {
        idx[i] = kb_cache_get(cache, paths[i]);
        if (idx[i] < 0) {
            *why_out = "kb_path cache exhausted (too many distinct files)";
            return -1;
        }
        if (!cache->v[idx[i]].ok) { *n_out = n; return 0; }
    }
    *n_out = n;
    return 1;
}

/* Defined below (manifest-line helpers). Forward-declared here because the
 * startup pre-pass — which shares the loop's exact row predicate and field
 * split, so pre-pass and loop cannot drift — is defined first. */
static int split_tabs(char *line, char *fields[], int max_fields);

/* --- Relation + modifier pair key (Target 13; atom key Target 3) ------
 * The manifest carries `rel` (single-word base) and `modifier` (a separate
 * phrase). The canonical predicate key is base + "__" + modifier atom,
 * delegated to truth_atom_key() (Layer 2, include/truth_engine.h) so the
 * C and Python (tools/truth_ingest.py atom_key) definitions are one
 * algorithm. Legacy fused manifests have no modifier column: their `rel` is
 * the whole name and the key is `rel` unchanged (aliases). */
static void rel_pair_key(const char *rel, const char *modifier,
                         char *out, size_t cap) {
    const char *labels[1];
    int n = 0;
    if (modifier && modifier[0]) { labels[0] = modifier; n = 1; }
    truth_atom_key(rel, labels, n, out, cap);
}

/* Split a canonical key at the FIRST "__" into base and modifier. Legacy
 * fused names have no separator: base = whole name, modifier = "". */
static void rel_split_key(const char *key, char *base, size_t cap,
                          const char **modifier) {
    const char *sep = strstr(key, "__");
    if (!sep) {
        snprintf(base, cap, "%s", key);
        *modifier = "";
        return;
    }
    size_t blen = (size_t)(sep - key);
    if (blen >= cap) blen = cap - 1;
    memcpy(base, key, blen);
    base[blen] = '\0';
    *modifier = sep + 2;
}

/* Manifest column map, built from the header line. Legacy manifests (no
 * `modifier` column) use the historical positions; new manifests name
 * every column, so `modifier` sits next to rel. */
typedef struct {
    int id, kb, rel, mod, arg1, arg2, func, neg, gold, text;
    int pred, arity, slots, atime, mods, sense;
} ManifestCols;

static void manifest_cols_legacy(ManifestCols *c) {
    c->id = 0; c->kb = 1; c->rel = 2; c->mod = -1;
    c->arg1 = 3; c->arg2 = 4; c->func = 5; c->neg = 6;
    c->gold = 7; c->text = 8;
    c->pred = c->arity = c->slots = c->atime = c->mods = c->sense = -1;
}

static int manifest_header_cols(char *fields[], int nf, ManifestCols *c) {
    if (nf < 2 || strcmp(fields[0], "claim_id") != 0) return 0;
    manifest_cols_legacy(c);
    for (int i = 0; i < nf; i++) {
        const char *name = fields[i];
        if (strcmp(name, "claim_id") == 0) c->id = i;
        else if (strcmp(name, "kb_path") == 0) c->kb = i;
        else if (strcmp(name, "rel") == 0) c->rel = i;
        else if (strcmp(name, "modifier") == 0) c->mod = i;
        else if (strcmp(name, "arg1") == 0) c->arg1 = i;
        else if (strcmp(name, "arg2") == 0) c->arg2 = i;
        else if (strcmp(name, "functional") == 0) c->func = i;
        else if (strcmp(name, "neg") == 0) c->neg = i;
        else if (strcmp(name, "gold") == 0) c->gold = i;
        else if (strcmp(name, "claim_text") == 0) c->text = i;
        else if (strcmp(name, "pred") == 0) c->pred = i;
        else if (strcmp(name, "arity") == 0) c->arity = i;
        else if (strcmp(name, "slots") == 0) c->slots = i;
        else if (strcmp(name, "time") == 0) c->atime = i;
        else if (strcmp(name, "mods") == 0) c->mods = i;
        else if (strcmp(name, "sense") == 0) c->sense = i;
    }
    return 1;
}

static const char *col_field(char *fields[], int nf, int idx) {
    return (idx >= 0 && idx < nf) ? fields[idx] : "";
}

static int row_countable(int nf, int binary, const char *gold);

/* The §13 identity guard over ONE row's resolved file list. Shared verbatim
 * by the startup pre-pass and the per-row load so the two can never disagree
 * about what a merge means (the row_countable discipline). Returns 1
 * (proceed) or -1 (structural refusal; why_out set and the reason already
 * printed to stderr). A row with fewer than 2 files needs no identity check
 * — v1's `n > 1` condition. */
static int kb_row_guard(const KbCache *cache, const int *idx, int n,
                        char **paths, int allow_shared_ids,
                        const char **why_out) {
    int i, j;
    *why_out = NULL;
    if (n < 2) return 1;

    int all_ns = 1, distinct = 1;
    for (i = 0; i < n; i++) {
        if (cache->v[idx[i]].ns_rc < 0) {
            fprintf(stderr,
                    "MALFORMED NAMESPACE: %s declares Namespace more than "
                    "once or with wrong arity — exactly one Namespace(ns) "
                    "fact per file (design §13).\n", paths[i]);
            *why_out = "malformed namespace declaration";
            return -1;
        }
        if (!cache->v[idx[i]].ns_rc) all_ns = 0;
    }
    if (all_ns) {
        for (i = 0; i < n && distinct; i++)
            for (j = i + 1; j < n; j++)
                if (strcmp(cache->v[idx[i]].ns, cache->v[idx[j]].ns) == 0)
                    distinct = 0;
    }
    if (all_ns && distinct) {
        for (i = 0; i < n; i++) {
            const char *bare = prog_find_bare_id(&cache->v[idx[i]].prog);
            if (bare) {
                fprintf(stderr,
                        "FALSE NAMESPACE: %s declares Namespace(%s) but "
                        "uses unprefixed id-shaped constant %s — the "
                        "declaration asserts every identity token carries "
                        "the prefix (design §13). Regenerate the file "
                        "with the intake's --namespace flag.\n",
                        paths[i], cache->v[idx[i]].ns, bare);
                *why_out = "namespace declaration contradicted by bare ids";
                return -1;
            }
        }
        if (dbg) {
            fprintf(dbg, "  namespace gate: distinct declarations");
            for (i = 0; i < n; i++) fprintf(dbg, " %s", cache->v[idx[i]].ns);
            fprintf(dbg, " — shared-token check skipped\n");
            fflush(dbg);
        }
    } else if (allow_shared_ids) {
        /* flag: v1 skips the loop anyway */
    } else {
        for (i = 0; i < n; i++)
            for (j = i + 1; j < n; j++) {
                const char *shared = constset_shared(&cache->v[idx[i]].ids,
                                                     &cache->v[idx[j]].ids);
                if (shared) {
                    fprintf(stderr,
                            "SHARED IDENTITY: %s and %s both define constant %s — "
                            "merging would conflate identities (design §13). "
                            "Namespace ids per corpus at the intake (--namespace), "
                            "or pass --merge-shared-ids if the overlap is "
                            "intentional.\n",
                            paths[i], paths[j], shared);
                    *why_out = "shared constants across the row's KB files";
                    return -1;
                }
            }
    }
    return 1;
}

/* Load a kb_path field that may be a ';' -separated list of .tl files
 * (design §13). Returns:
 *    1  success — one merged, forward-chained KB;
 *    0  row-skippable failure (missing file / parse error / load error —
 *       pre-3b semantics: the row is skipped, the belt decides whether the
 *       run went vacuous);
 *   -1  STRUCTURAL refusal (empty segment, duplicate path in the list, or
 *       shared constants across files without --merge-shared-ids). The
 *       caller must discard this run's outputs and exit non-zero — a
 *       partial receipt over a mis-merged pool is as wrong as a vacuous
 *       one. The KB is initialized in every case (tl_kb_free-safe).
 * why_out receives the refusal reason (NULL unless rc == -1). */
static int load_kb_list(KbCache *cache, const char *kb_field, TlKB *kb,
                        int allow_shared_ids, const char **why_out) {
    char buf[LINE_CAP];
    char *paths[KB_LIST_MAX];
    int idx[KB_LIST_MAX];
    int n = 0, rc, i;
    *why_out = NULL;
    tl_kb_init(kb);
    rc = kb_row_resolve(cache, kb_field, buf, sizeof(buf), paths, idx, &n,
                        why_out);
    if (rc <= 0) return rc;
    rc = kb_row_guard(cache, idx, n, paths, allow_shared_ids, why_out);
    if (rc <= 0) return rc;
    for (i = 0; i < n; i++) tl_kb_load(kb, &cache->v[idx[i]].prog);
    if (!kb->ok) {
        fprintf(stderr, "KB LOAD ERROR in %s: %s\n", kb_field, kb->err);
        return 0;
    }
    if (tl_kb_forward(kb) < 0) {
        fprintf(stderr, "FORWARD ERROR in %s\n", kb_field);
        return 0;
    }
    return 1;
}

/* §13 per-KB verdict provenance (honest-scope item 2). Given ONE cached
 * program, load it into a private KB, forward-chain, and determine which
 * verdict that file ALONE would produce for the claim — the SAME structural
 * test the merged pool runs (has_neg / has_pos / has_conflict, then the
 * exact negated/non-negated decision order of the main loop), so for a
 * single-file row this reproduces the structural proposal byte-for-byte.
 * Returns "SUPPORTS", "REFUTES", or "UNKNOWN"; NULL on load/forward error.
 *
 * Called once per individual KB file in a row's kb_path list, so the dbg log
 * and the grades export can report which file carried the support. Owns its
 * private KB internally; never touches the merged pool. */
static const char *kb_file_verdict(const TlProgram *prog,
                                   const char *rel, const char *a1,
                                   const char *a2, int functional, int negated) {
    const char *verdict = "UNKNOWN";
    const char *pat[2];
    size_t n_args, cnt;
    int has_neg = 0, has_pos = 0, has_conflict = 0;
    TlKB kbuf;

    tl_kb_init(&kbuf);
    tl_kb_load(&kbuf, prog);
    if (!kbuf.ok) return NULL;
    if (tl_kb_forward(&kbuf) < 0) { tl_kb_free(&kbuf); return NULL; }

    pat[0] = a1;
    pat[1] = a2;
    n_args = (strcmp(a2, "-") == 0) ? 1 : 2;

    /* REFUTES path 1: explicitly negated claim fact present. */
    {
        const TlFact **f = tl_kb_match_neg(&kbuf, rel, pat, n_args, 1, &cnt);
        has_neg = (cnt > 0);
        if (f) free(f);
    }
    /* SUPPORTS path: positive claim fact present (base or derived). */
    {
        const TlFact **f = tl_kb_match_neg(&kbuf, rel, pat, n_args, 0, &cnt);
        has_pos = (cnt > 0);
        if (f) free(f);
    }
    /* REFUTES path 2: functional relation, different arg2 for arg1. */
    if (functional && n_args == 2) {
        const char *pat1[2];
        const TlFact **f;
        pat1[0] = a1;
        pat1[1] = NULL;
        f = tl_kb_match_neg(&kbuf, rel, pat1, 2, 0, &cnt);
        for (size_t i = 0; f && i < cnt; i++) {
            if (f[i]->n_args == 2 && f[i]->args[1] &&
                strcmp(f[i]->args[1], a2) != 0) {
                has_conflict = 1;
                break;
            }
        }
        if (f) free(f);
    }

    /* Exact decision order of the main loop's structural proposal. */
    if (negated) {
        if (has_neg)      verdict = "SUPPORTS";
        else if (has_pos) verdict = "REFUTES";
        else              verdict = "UNKNOWN";
    } else {
        if (has_neg || has_conflict) verdict = "REFUTES";
        else if (has_pos)            verdict = "SUPPORTS";
        else                         verdict = "UNKNOWN";
    }

    tl_kb_free(&kbuf);
    return verdict;
}

/* §13 startup pre-pass: resolve + guard EVERY countable row BEFORE any
 * output is opened, so a §13 refusal is a clean exit 1 that creates no
 * artifact (and therefore has nothing to destroy). Populates the parse cache
 * the main loop then reuses — each distinct file is read and parsed exactly
 * once per run, which also removes the per-row re-parse cost on shared-KB
 * corpora (design §13 honest-scope item 2). A row whose file is missing or
 * unparseable is NOT refused here: it is row-skippable and the loop reports
 * it per claim, exactly as before. Returns 1 (proceed) or -1 (refuse;
 * why_out set and the reason already printed). Rewinds the stream either way.
 * Uses the same row_countable predicate and the same kb_row_resolve /
 * kb_row_guard as the loop, so pre-pass and loop cannot drift. */
static int kb_vocab_align(KbCache *cache);

static int kb_startup_prepass(FILE *mf, KbCache *cache, int binary,
                              const ManifestCols *cols,
                              int allow_shared_ids, const char **why_out) {
    char line[LINE_CAP];
    *why_out = NULL;
    while (fgets(line, sizeof(line), mf)) {
        char *f[24];
        int nf = split_tabs(line, f, 24);
        if (nf < 2 || strcmp(f[0], "claim_id") == 0) continue;
        if (nf < 8) continue;                       /* malformed */
        if (!row_countable(nf, binary, col_field(f, nf, cols->gold))) continue;
        char buf[LINE_CAP];
        char *paths[KB_LIST_MAX];
        int idx[KB_LIST_MAX], n = 0;
        int rrc = kb_row_resolve(cache, col_field(f, nf, cols->kb),
                                 buf, sizeof(buf), paths, idx,
                                 &n, why_out);
        if (rrc < 0) goto refuse;
        if (rrc == 0) continue;                     /* row-skippable file */
        if (kb_row_guard(cache, idx, n, paths, allow_shared_ids,
                         why_out) < 0) goto refuse;
    }

    /* §13 vocabulary-MentionText alignment over the merged pool. */
    kb_vocab_align(cache);

    rewind(mf);
    return 1;
refuse:
    fprintf(stderr,
            "ERROR: %s — refusing before any output is written "
            "(design §13 startup pre-pass; any previous receipt at the "
            "output paths is left untouched)\n", *why_out);
    if (dbg) { fprintf(dbg, "refused at startup: %s\n", *why_out); fclose(dbg); dbg = NULL; }
    rewind(mf);
    return -1;
}


/* §13 vocabulary-MentionText alignment check (design §13 honest-scope
 * item 1). Collects MentionText(entity, surface) declarations from every
 * parsed KB in the cache and reports:
 *   (a) entity ids used as fact/rule arguments that have NO MentionText
 *       anywhere in the merged pool — a vocabulary gap: cross-KB identity
 *       cannot be resolved through surface text,
 *   (b) surface texts shared by two or more different entity ids — a
 *       surface collision: ambiguous identity across KBs.
 * Output goes to the dbg channel only. Never a refusal — this is a
 * consistency report, not a structural guard. Returns 0. */
#define MENTION_MAX 4096
static int kb_vocab_align(KbCache *cache) {
    if (dbg) fprintf(dbg, "vocab-align: cache->n=%d\n", cache->n);
    static char ment_ent[MENTION_MAX][64];
    static char ment_surf[MENTION_MAX][64];
    static char fact_ent[MENTION_MAX][64];
    int n_ment = 0, n_fact_ent = 0;

    for (int k = 0; k < cache->n; k++) {
        if (!cache->v[k].ok) continue;
        TlProgram *prog = &cache->v[k].prog;
        for (size_t s = 0; s < prog->n_stmts; s++) {
            TlStmt *st = &prog->stmts[s];
            if (st->kind != TL_STMT_FACT && st->kind != TL_STMT_RULE) continue;
            if (strcmp(st->name, "Namespace") == 0) continue;

            /* Collect MentionText(entity, surface) pairs. */
            if (strcmp(st->name, "MentionText") == 0 && st->n_args >= 2) {
                if (n_ment < MENTION_MAX) {
                    snprintf(ment_ent[n_ment], sizeof(ment_ent[0]), "%.63s", st->args[0].name);
                    snprintf(ment_surf[n_ment], sizeof(ment_surf[0]), "%.63s", st->args[1].name);
                    n_ment++;
                }
                continue;
            }

            /* Collect every argument as a potential entity reference. */
            if (st->kind == TL_STMT_FACT) {
                for (size_t a = 0; a < st->n_args; a++) {
                    if (!st->args[a].name) continue;
                    int found = 0;
                    for (int i = 0; i < n_fact_ent; i++)
                        if (strcmp(fact_ent[i], st->args[a].name) == 0) { found = 1; break; }
                    if (!found && n_fact_ent < MENTION_MAX) {
                        snprintf(fact_ent[n_fact_ent], sizeof(fact_ent[0]), "%.63s", st->args[a].name);
                        n_fact_ent++;
                    }
                }
            } else {
                /* RULE: head args + body literal args (UPPERCASE only —
                 * lowercase rule args are variables, not identity tokens,
                 * matching constset_collect's convention). */
                for (size_t a = 0; a < st->n_args; a++) {
                    const char *nm = st->args[a].name;
                    if (!nm || nm[0] < 'A' || nm[0] > 'Z') continue;
                    int found = 0;
                    for (int i = 0; i < n_fact_ent; i++)
                        if (strcmp(fact_ent[i], nm) == 0) { found = 1; break; }
                    if (!found && n_fact_ent < MENTION_MAX) {
                        snprintf(fact_ent[n_fact_ent], sizeof(fact_ent[0]), "%.63s", nm);
                        n_fact_ent++;
                    }
                }
                for (size_t b = 0; b < st->n_body; b++) {
                    for (size_t a = 0; a < st->body[b].n_args; a++) {
                        const char *nm = st->body[b].args[a].name;
                        if (!nm || nm[0] < 'A' || nm[0] > 'Z') continue;
                        int found = 0;
                        for (int i = 0; i < n_fact_ent; i++)
                            if (strcmp(fact_ent[i], nm) == 0) { found = 1; break; }
                        if (!found && n_fact_ent < MENTION_MAX) {
                            snprintf(fact_ent[n_fact_ent], sizeof(fact_ent[0]), "%.63s", nm);
                            n_fact_ent++;
                        }
                    }
                }
            }
        }
    }

    /* (a) entities used as references without any MentionText declaration. */
    int n_gap = 0;
    for (int i = 0; i < n_fact_ent; i++) {
        int has_mt = 0;
        for (int j = 0; j < n_ment; j++)
            if (strcmp(ment_ent[j], fact_ent[i]) == 0) { has_mt = 1; break; }
        if (!has_mt) {
            if (dbg && n_gap == 0)
                fprintf(dbg, "vocab-align: entities without MentionText:\n");
            if (dbg) fprintf(dbg, "  %s\n", fact_ent[i]);
            n_gap++;
        }
    }

    /* (b) surfaces shared by two or more different entities (collision). */
    int n_coll = 0;
    for (int i = 0; i < n_ment; i++) {
        for (int j = i + 1; j < n_ment; j++) {
            if (strcmp(ment_surf[i], ment_surf[j]) == 0 &&
                strcmp(ment_ent[i], ment_ent[j]) != 0) {
                if (dbg && n_coll == 0)
                    fprintf(dbg, "vocab-align: surface collisions:\n");
                if (dbg)
                    fprintf(dbg, "  surface %s ↔ %s and %s\n",
                            ment_surf[i], ment_ent[i], ment_ent[j]);
                n_coll++;
            }
        }
    }

    if (dbg) {
        fprintf(dbg, "vocab-align: %d MentionText pairs, %d fact entities, "
                     "%d gaps, %d collisions\n",
                n_ment, n_fact_ent, n_gap, n_coll);
        fflush(dbg);
    }
    return 0;
}


/* Split a manifest line on tabs into fields (in-place). Returns field count. */
static int split_tabs(char *line, char *fields[], int max_fields) {
    int n = 0;
    char *p = line;
    fields[n++] = p;
    while (*p && n < max_fields) {
        if (*p == '\t') {
            *p = '\0';
            fields[n++] = p + 1;
        }
        p++;
    }
    /* strip trailing newline / CR on the last field */
    while (n > 0 && fields[n - 1][0]) {
        size_t L = strlen(fields[n - 1]);
        char c = fields[n - 1][L - 1];
        if (c == '\n' || c == '\r') fields[n - 1][L - 1] = '\0';
        else break;
    }
    return n;
}

/* A manifest row is COUNTABLE only if it parses (8 fields) AND its gold is
 * valid in the current mode — the exact predicates main() applies before
 * processing a row. Shared by the main loop and the OC-049 pre-scan so the
 * two can never drift (a pre-scan that disagreed with the loop would either
 * refuse a good corpus or accept a vacuous one). */
static int row_countable(int nf, int binary, const char *gold) {
    if (nf < 8) return 0;
    if (binary) return strcmp(gold, "0") == 0 || strcmp(gold, "1") == 0;
    return gold_index(gold) >= 0;
}

/* ==== E2 semantic matching v1 ========================================== */

/* Meta relations: provenance / mention / timeline scaffolding, plus the
 * schema conventions (E3.5 scope c: SchemaArg2/SchemaTime/EntityClass are
 * declarations, not domain evidence), source-standing conventions, and the
 * declaration relations — never used as domain evidence by the semantic
 * fallback.
 *
 * OC-054 (Oct 6, 2026): this list is a CONTRACT that silently drifts when a
 * new declaration relation is introduced by an INTAKE/emitter (that drift
 * put MentionText/DocText/SchemaArg1/SameAs/ProvEnd into the domain pool on
 * FEVER/extclaim). Whenever a declaration relation kind is added anywhere in
 * the pipeline, re-derive THIS list in the same change: diff against
 * tools/truth_ingest.py RESERVED_RELATIONS and every emitter
 * (truth_ingest --declarations, truth_extract_validate, truth_fever,
 * truth_hallumix, truth_bench). tools/truth_grade_check.py parses this
 * array and fails any grades file whose fallback.matched_rel is a name
 * listed here (the permanent detector). */
static int is_meta_rel(const char *r) {
    static const char *meta[] = {
        "Prov", "ProvSrc", "ProvRel", "ProvArg1", "ProvArg2",
        "ProvTime", "ProvNeg", "ProvEnd",
        "Mention", "MentionText", "DocText",
        "Before", "BeforeC",
        "SchemaArg1", "SchemaArg2", "SchemaTime", "EntityClass", "SameAs", "SlotClass",
        "SourceRank", "SourceTime", "RelReq", "TierAbove",
        "Importance", "ExpectedWindow", "Target", "Namespace", "RelationEq",
        "ValueExclusive"
    };
    for (size_t i = 0; i < sizeof(meta) / sizeof(meta[0]); i++)
        if (strcmp(r, meta[i]) == 0) return 1;
    return 0;
}

/* Relation equivalence (design doc §13 relation-equivalence, OC-067 fix).
 * `RelationEq(rel1, rel2)` declarations assert rel1 and rel2 are functionally
 * equivalent. Transitive closure over declared edges (BFS), symmetric: if
 * RelationEq(A,B) then RelationEq(B,A) holds by the same edge. Returns 1 when
 * r1 and r2 are the same name or connected by a declared path, else 0.
 * Declined (0) when either name is absent or no path exists — an undeclared
 * equivalence is a corpus gap, not a signal.
 *
 * CORPUS AUTHOR CONTRACT (the system does not enforce this):
 *   - Declare RelationEq ONLY between relations that denote the same
 *     functional relationship over the same entity types.
 *   - DO NOT declare relations equivalent merely because they sound similar.
 *     Example: EstablishedIn (place) and EstablishedOn (date) refer to
 *     different entity types and must NOT be declared equivalent.
 *   - The system treats every RelationEq declaration as an axiom: it never
 *     second-guesses or auto-infers equivalences. An incorrect declaration
 *     produces an incorrect refutation — the author is responsible for its
 *     validity.
 */
static int relation_eq(const TlKB *kb, const char *r1, const char *r2) {
    if (!kb || !r1 || !r2) return 0;
    if (strcmp(r1, r2) == 0) return 1;
    enum { EQCAP = 64 };
    char queue[EQCAP][64], seen[EQCAP][64];
    int qh = 0, qt = 0, ns = 0;
    size_t ne = 0;
    const TlFact **edges = tl_kb_match(kb, "RelationEq", NULL, 0, &ne);
    if (!edges) return 0;
    snprintf(queue[qt++], sizeof(queue[0]), "%s", r1);
    snprintf(seen[ns++], sizeof(seen[0]), "%s", r1);
    while (qh < qt) {
        const char *cur = queue[qh++];
        for (size_t i = 0; i < ne; i++) {
            const TlFact *e = edges[i];
            if (e->n_args < 2) continue;
            /* Symmetric: either direction of the edge traverses. */
            if (strcmp(e->args[0], cur) == 0) {
                const char *nb = e->args[1];
                int already = 0;
                for (int k = 0; k < ns; k++)
                    if (strcmp(seen[k], nb) == 0) { already = 1; break; }
                if (already) continue;
                if (strcmp(nb, r2) == 0) { free(edges); return 1; }
                if (qt < EQCAP) {
                    snprintf(queue[qt++], sizeof(queue[0]), "%s", nb);
                    snprintf(seen[ns++], sizeof(seen[0]), "%s", nb);
                }
            } else if (strcmp(e->args[1], cur) == 0) {
                const char *nb = e->args[0];
                int already = 0;
                for (int k = 0; k < ns; k++)
                    if (strcmp(seen[k], nb) == 0) { already = 1; break; }
                if (already) continue;
                if (strcmp(nb, r2) == 0) { free(edges); return 1; }
                if (qt < EQCAP) {
                    snprintf(queue[qt++], sizeof(queue[0]), "%s", nb);
                    snprintf(seen[ns++], sizeof(seen[0]), "%s", nb);
                }
            }
        }
    }
    free(edges);
    return 0;
}

/* Relation-similarity kernel (v1): delegates to the shared bigram-Dice
 * service (mention_sim_dice in truth_engine.h) — the ONE similarity
 * implementation the mention-similarity family shares. */

/* Simple string->index table over the claim KB's entities. */
#define ENT_CAP 512
typedef struct {
    char  *names[ENT_CAP];
    int    n;
} EntTable;

static int ent_idx(EntTable *t, const char *name) {
    for (int i = 0; i < t->n; i++)
        if (strcmp(t->names[i], name) == 0) return i;
    if (t->n >= ENT_CAP) return -1;
    t->names[t->n] = strdup(name);
    if (!t->names[t->n]) return -1;
    return t->n++;
}

static void ent_free(EntTable *t) {
    for (int i = 0; i < t->n; i++) free(t->names[i]);
    t->n = 0;
}

/* Result of the semantic fallback for one claim (best candidate overall,
 * whether or not it crossed the threshold — used for KU3 analysis). */
typedef struct {
    int   fired;        /* 1 if best score >= threshold                  */
    int   refute;       /* 1 = flip to REFUTES (functional + value miss) */
    float sim;          /* relation similarity of the best candidate     */
    float tlq;          /* TlDB3 bilinear object score of the candidate  */
    float score;        /* combined score = sim * (match ? 1 : objw)     */
    float mass;         /* analogical object mass (tl_db_decode, T=1)    */
    char  matched_rel[64];
} SemResult;

/* E2 summary bookkeeping: one record per UNKNOWN-verdict claim. */
typedef struct {
    char id[32];
    char gold[24];
    char matched_rel[64];
    char verdict[12];
    float sim, tlq, score, mass;
    int  fired;
    int  valid;
} E2LogRow;

/* Analogical fact matching over the claim KB (E2 v1). Returns 1 when the
 * fallback FIRES (best score >= e2_tsyn) — the caller flips UNKNOWN to
 * SUPPORTS, or to REFUTES when out->refute is set (functional claim whose
 * best synonym candidate connects arg1 to a DIFFERENT value — altered value
 * across a synonym relation). out (may be NULL) always carries the best
 * candidate seen. An exact-object synonym match takes precedence over a
 * value mismatch. */
static int sem_fallback(TlKB *kb, const char *q_rel, const char *a1,
                        const char *a2, int binary_query, int functional,
                        SemResult *out) {
    char q_base[64];
    const char *q_mod = "";
    rel_split_key(q_rel, q_base, sizeof(q_base), &q_mod);
    EntTable ents; ents.n = 0;
    char rel_names[128][64];
    int n_rels = 0;
    int triples[512][3];   /* (rel_idx, subj_idx, obj_idx) */
    int n_triples = 0;

    /* Pass 1: collect domain relations, entities and positive triples.
     * Unary facts are stored as self-pairs (r, x, x).
     * Entities are indexed from ALL relations (including meta) so that
     * claim-arg entity indices stay stable regardless of which relations
     * are classified as meta (OC-054 added SourceTime to is_meta_rel,
     * which removed AcqFEVER/T2018_06 from the EntTable and shifted E02's
     * index, altering claim 43042's tlq from -0.1047 to -0.0745).
     * Meta relations' triples are NOT added to the TlDB3 evidence pool
     * and they are not fallback candidates (Pass 2 skips meta relations). */
    for (size_t ri = 0; ri < kb->n_rels; ri++) {
        TlRelation *r = &kb->rels[ri];
        int is_meta = is_meta_rel(r->name);
        int ridx = -1;
        if (!is_meta) {
            for (int i = 0; i < n_rels; i++)
                if (strcmp(rel_names[i], r->name) == 0) { ridx = i; break; }
            if (ridx < 0) {
                if (n_rels >= 128) continue;
                snprintf(rel_names[n_rels], sizeof(rel_names[n_rels]), "%.63s", r->name);
                ridx = n_rels++;
            }
        }
        for (size_t fi = 0; fi < r->n_facts; fi++) {
            const TlFact *f = &r->facts[fi];
            if (f->neg) continue;
            if (binary_query ? (f->n_args != 2) : (f->n_args != 1)) continue;
            int x = ent_idx(&ents, f->args[0]);   /* always index entities */
            int y = binary_query ? ent_idx(&ents, f->args[1]) : x;
            if (x < 0 || y < 0) continue;
            if (is_meta) continue;                  /* meta: entities only, no triples */
            if (n_triples < 512) {
                triples[n_triples][0] = ridx;
                triples[n_triples][1] = x;
                triples[n_triples][2] = y;
                n_triples++;
            }
        }
    }
    if (n_rels == 0 || ents.n == 0) { ent_free(&ents); return 0; }

    /* Claim args must be indexed even when absent from the KB (their random
     * embeddings then yield ~cross-talk dense scores, as intended). */
    int qa1 = ent_idx(&ents, a1);
    int qa2 = binary_query ? ent_idx(&ents, a2) : qa1;
    if (qa1 < 0 || qa2 < 0) { ent_free(&ents); return 0; }

    /* Build the TlDB3 dense layer (relation-symbol axis + per-relation cores). */
    TlDB3 *db = tl_db_create(n_rels, ents.n, TL_DIM, TL_SEED);
    if (!db) { ent_free(&ents); return 0; }
    {
        int rel_a[512], sx[512], sy[512];
        int nt = (n_triples < 512) ? n_triples : 512;
        for (int i = 0; i < nt; i++) {
            rel_a[i] = triples[i][0];
            sx[i] = triples[i][1];
            sy[i] = triples[i][2];
        }
        tl_db_build(db, rel_a, sx, sy, nt);
    }

    /* Pass 2: enumerate subject-anchored candidates and score them.
     * The TlDB3 bilinear object test is per-RELATION: it asks whether the
     * matched relation connects the claim's arg1 to the CLAIM's arg2
     * (dense-layer analogue of an exact pair check; ~1 for stored pairs,
     * ~cross-talk otherwise, which drives the OBJ_W weight). */
    int fired = 0;
    SemResult best_sup, best_ref;
    memset(&best_sup, 0, sizeof(best_sup));
    memset(&best_ref, 0, sizeof(best_ref));
    best_sup.score = -1.0f;
    best_ref.score = -1.0f;
    for (size_t ri = 0; ri < kb->n_rels; ri++) {
        TlRelation *r = &kb->rels[ri];
        if (is_meta_rel(r->name)) continue;
        /* Relation + modifier pair: modifier is compared STRUCTURALLY (exact
         * match; different modifiers never bridge), then similarity runs on
         * the base relation only (synonymy operates on the relation). */
        char r_base[64];
        const char *r_mod = "";
        rel_split_key(r->name, r_base, sizeof(r_base), &r_mod);
        if (strcmp(q_mod, r_mod) != 0) continue;
        int is_equiv = (strcmp(r_base, q_base) == 0) ||
                       relation_eq(kb, q_base, r_base);
        int ridx = -1;
        for (int i = 0; i < n_rels; i++)
            if (strcmp(rel_names[i], r->name) == 0) { ridx = i; break; }
        if (ridx < 0) continue;
        float sim;
        if (is_equiv) {
            /* Declared equivalent (or the same relation): full similarity.
             * Same object = support; different object + functional = refute. */
            sim = 1.0f;
        } else {
            /* Non-equivalent different relation: lexical + semantic synonymy. */
            sim = mention_sim_dice(q_base, r_base);
            /* E2 v2: combine lexical bigram-Dice with the learned
             * semantic-synonymy service. The semantic layer catches
             * equivalences the surface kernel misses (Holding~Using);
             * max() so either signal can fire the match. */
            if (e2_sem) {
                float sem_sim = sem_synonymy_similarity(e2_sem, q_base, r_base);
                if (sem_sim > sim) sim = sem_sim;
            }
            if (sim <= 0.0f) continue;
        }
        float tlq = tl_db_query(db, ridx, qa1, qa2);
        int match = (tlq > 0.5f);
        for (size_t fi = 0; fi < r->n_facts; fi++) {
            const TlFact *f = &r->facts[fi];
            if (f->neg) continue;
            if (binary_query ? (f->n_args != 2) : (f->n_args != 1)) continue;
            if (strcmp(f->args[0], a1) != 0) continue;
            float score = sim * (match ? 1.0f : e2_objw);
            SemResult *slot = match ? &best_sup : &best_ref;
            if (score > slot->score) {
                slot->fired = 0;  /* set after the sweep */
                /* OC-067 fix: equivalent relation + different object +
                 * functional claim => sound cross-relation refutation. */
                slot->refute = (is_equiv && !match && functional) ? 1 : 0;
                slot->sim = sim;
                slot->tlq = tlq;
                slot->score = score;
                snprintf(slot->matched_rel, sizeof(slot->matched_rel),
                         "%.63s", r->name);
            }
        }
    }

    /* Decision: an exact-object synonym match always supports. A value
     * mismatch on a DIFFERENT relation (best_ref) is neutral evidence —
     * neither support nor refutation — UNLESS the relations are declared
     * equivalent (RelationEq) and the claim is functional, in which case a
     * different object is a sound cross-relation refutation (OC-067 fix).
     * A functional constraint is per-relation: `functional=True` on
     * EstablishedIn means at most one place per subject; it does not exclude
     * date facts (EstablishedOn) unless RelationEq declares them equivalent. */
    SemResult *chosen = NULL;
    if (best_sup.score >= 0.0f && best_sup.score >= e2_tsyn) {
        chosen = &best_sup;
    } else if (best_ref.score >= 0.0f && best_ref.refute &&
               best_ref.score >= e2_tsyn) {
        chosen = &best_ref;
    }
    if (chosen) {
        chosen->fired = 1;
        fired = 1;
    }

    /* Analogical object mass (temperature knob, T=1) for the reported
     * candidate: soft distribution over objects given (matched_rel, arg1) —
     * reported as confidence context, not used in the v1 decision. */
    SemResult report;
    memset(&report, 0, sizeof(report));
    if (chosen) {
        report = *chosen;
    } else if (best_sup.score >= best_ref.score) {
        report = best_sup;
    } else {
        report = best_ref;
    }
    if (report.score >= 0.0f) {
        int bridx = -1;
        for (int i = 0; i < n_rels; i++)
            if (strcmp(rel_names[i], report.matched_rel) == 0) { bridx = i; break; }
        if (bridx >= 0) {
            float *core = (float*)malloc(sizeof(float) * (size_t)TL_DIM * TL_DIM);
            float *scores = (float*)malloc(sizeof(float) * (size_t)ents.n);
            if (core && scores) {
                tl_db_core(db, bridx, core);
                tl_db_decode(db, core, qa1, 1.0f, scores);
                report.mass = scores[qa2];
            }
            free(core);
            free(scores);
        }
    }

    tl_db_free(db);
    if (out) *out = report;
    ent_free(&ents);
    return fired;
}

/* Parse a 0|1 manifest flag. The extraction template spells these y|n, so
 * accept both; WARN on any other token rather than silently reading it as 0
 * (OC-045: the TIME manifest's y|n read by a '1'-only test made all four
 * negated claims positive, and they REFUTED against their own evidence). */
static int manifest_flag(const char *tok, const char *name, const char *claim_id) {
    if (tok[0] == '1' || tok[0] == 'y' || tok[0] == 'Y' ||
        tok[0] == 't' || tok[0] == 'T') return 1;
    if (tok[0] == '0' || tok[0] == 'n' || tok[0] == 'N' ||
        tok[0] == 'f' || tok[0] == 'F') return 0;
    fprintf(stderr, "WARN: claim %s: unrecognized %s flag '%s' "
            "(expected 0|1); read as 0\n", claim_id, name, tok);
    return 0;
}

/* Discard THIS run's outputs and refuse (OC-049 belt semantics, shared by
 * the post-loop belt and the §13 structural refusals): the results CSV
 * already open for writing is removed, the grades stream (if any) is closed
 * and removed, the summary is never opened. mf/rf must already be closed by
 * the caller. The exit code is the gate — a receipt is valid only with
 * claims > 0 AND exit 0, and a refused run leaves NO artifact behind. */
static int refuse_run(const char *results_path, const char *grades_path,
                      const char *manifest, const char *why) {
    remove(results_path);
    if (gr) { fclose(gr); gr = NULL; remove(grades_path); }
    fprintf(stderr, "ERROR: %s (manifest %s) — refusing to leave a partial "
            "or vacuous receipt (OC-049/§13)\n", why, manifest);
    if (dbg) { fprintf(dbg, "refused: %s\n", why); fclose(dbg); dbg = NULL; }
    if (e2_sem) { sem_synonymy_free(e2_sem); e2_sem = NULL; }
    return 1;
}
int main(int argc, char **argv) {
    dbg = fopen("truth_verify_debug.log", "w");
    if (dbg) fprintf(dbg, "start\n");
    /* --binary flag selects HalluMix binary mode: gold 0=faithful (correct iff
     * verdict=SUPPORTS), gold 1=hallucinated (correct iff verdict!=SUPPORTS). */
    int binary = 0;
    int merge_shared_ids = 0;   /* §13: assert intentional constant overlap */
    const char *grades_path = NULL;   /* Phase 3: opt-in grading export */
    const char *cache_path = NULL;     /* KbCache on-disk persistence */
    const char *source_ranks_path = NULL; /* E5 slice 2: SourceRank/RelReq emission */

    int argi = 1;
    while (argi < argc && argv[argi][0] == '-') {
        if (strcmp(argv[argi], "--binary") == 0) {
            binary = 1; argi++;
        } else if (strcmp(argv[argi], "--merge-shared-ids") == 0) {
            merge_shared_ids = 1; argi++;
        } else if (strcmp(argv[argi], "--disable") == 0 && argi + 1 < argc) {
            truth_engine_disable_detector(argv[argi + 1]); argi += 2;
        } else if (strcmp(argv[argi], "--tsyn") == 0 && argi + 1 < argc) {
            e2_tsyn = (float)atof(argv[argi + 1]); argi += 2;
        } else if (strcmp(argv[argi], "--objw") == 0 && argi + 1 < argc) {
            e2_objw = (float)atof(argv[argi + 1]); argi += 2;
        } else if (strcmp(argv[argi], "--grades") == 0 && argi + 1 < argc) {
            grades_path = argv[argi + 1]; argi += 2;
        } else if (strcmp(argv[argi], "--cache") == 0 && argi + 1 < argc) {
            cache_path = argv[argi + 1]; argi += 2;
        } else if (strcmp(argv[argi], "--source-ranks") == 0 && argi + 1 < argc) {
            source_ranks_path = argv[argi + 1]; argi += 2;
        } else {
            break;
        }
    }
    const char *manifest = (argi < argc) ? argv[argi++]
        : "evals/truth/fever/manifest.tsv";
    const char *results_path = (argi < argc) ? argv[argi++]
        : "evals/truth/fever/verify_results.csv";
    const char *summary_path = (argi < argc) ? argv[argi++]
        : "evals/truth/fever/verify_summary.txt";

    FILE *mf = fopen(manifest, "r");
    ManifestCols mcols;
    manifest_cols_legacy(&mcols);
    FILE *rf = NULL;
    Stats st;
    char op_names[MAX_OUTPOINTS][40];
    int op_findings[MAX_OUTPOINTS];
    int op_claims[MAX_OUTPOINTS];
    int n_op = 0;
    /* §13 parse cache: every DISTINCT .tl file the manifest references, read
     * and parsed exactly once (populated by the startup pre-pass, consumed by
     * load_kb_list). Owned by main(); freed on every exit path. */
    KbCache kb_cache;
    memset(&kb_cache, 0, sizeof(kb_cache));
    E2LogRow e2log[E2_MAX_FLIPS];
    int n_e2 = 0, n_e2_flips = 0;
    /* Findings→verdict demotion log (E3.5 scope f slice 2, rule 1). */
#define DEMOTED_CAP 64
    char demoted_ids[DEMOTED_CAP][32];
    int n_demoted = 0;
    TlKB lex;
    int have_lex = 0;
    int atom_rows = 0;
    int atom_time_absent = 0, atom_time_conflict = 0, atom_no_sense = 0;
    int atom_declines = 0;

    /* Findings→verdict v2 basis tally (design §4.7 findings-first flow):
     * every claim's verdict states WHICH basis decided it, and how many
     * verdicts were decided by the findings layer vs by evidence geometry
     * with the claim-side detectors declining. */
#define N_BASIS 11
    static const char *const BASIS_NAMES[N_BASIS] = {
        "claim_falsehood", "claim_contrary_facts", "no_record_decides",
        "attestation_gap_support", "attested_support", "structural_support",
        "rule_derived_support", "structural_refutes", "structural_absent",
        "semantic_fallback", "cross_vocab_bridge"
    };
    int basis_n[N_BASIS];
    int n_findings_driven = 0;
    memset(basis_n, 0, sizeof(basis_n));

    /* E5 (P4): per-source track records + calibrated confidence (Skill 12).
     * Track records are LABEL-FREE: each ProvSrc-attributed prov row is an
     * assertion by that source; a finding whose location leads with that
     * prov id is flagged against it (Skill 10 track-record factor). Sources
     * are per-claim KB ids, so the track key is (claim, source). */
#define TRACK_CAP 256
#define TRACK_TYPES_CAP 96
    typedef struct {
        char claim[32];
        char src[16];
        int  n_assert;
        int  n_flag;
        char types[TRACK_TYPES_CAP];
    } TrackRow;
    TrackRow tracks[TRACK_CAP];
    int n_tracks = 0;
    long tr_assert_total = 0, tr_flag_total = 0;
    int  tr_sources = 0, tr_sources_flagged = 0;
    /* Skill 12 tiers: HIGH / MEDIUM / LOW (see summary rubric). */
#define TIER_HIGH 0
#define TIER_MEDIUM 1
#define TIER_LOW 2
    static const char *const TIER_NAMES[3] = { "HIGH", "MEDIUM", "LOW" };
    int tier_n[3], tier_correct[3];
    int tier_gold[3][3];        /* [tier][gold index] */
    memset(tracks, 0, sizeof(tracks));
    memset(tier_n, 0, sizeof(tier_n));
    memset(tier_correct, 0, sizeof(tier_correct));
    memset(tier_gold, 0, sizeof(tier_gold));

    /* P5 (pluspoint pass): the dual-of-decline scope log. Marks are emitted
     * by the detectors themselves at their own decision point, so a pluspoint
     * cannot drift from the outpoint logic it mirrors. The log is per claim;
     * the aggregates below are per corpus. Density is reported as calibration
     * CONTEXT for the tier table — this pass MEASURES, it does not re-tune the
     * tiers (verdicts and tiers are unchanged from the P4 receipts). */
    static TruthScopeLog g_plog;
    int plp_judged[TRUTH_PLUSPOINT_COUNT], plp_sat[TRUTH_PLUSPOINT_COUNT];
    int plp_vio[TRUTH_PLUSPOINT_COUNT];
    int plp_claims = 0;
    double plp_density_sum = 0.0, tier_plp_density[3] = {0.0, 0.0, 0.0};
    int tier_plp_n[3] = {0, 0, 0};
    long plp_dropped = 0;
    memset(plp_judged, 0, sizeof(plp_judged));
    memset(plp_sat, 0, sizeof(plp_sat));
    memset(plp_vio, 0, sizeof(plp_vio));

    memset(&st, 0, sizeof(st));
    if (!mf) { fprintf(stderr, "ERROR: cannot open manifest %s\n", manifest); return 1; }
    /* Refuse an output path that IS the manifest (P4's positional-arg
     * mis-assignment truncated a manifest to 0 bytes) — and make the OC-049
     * refusal path's remove() safe: outputs are only ever THIS run's own
     * artifacts, never the input. Textual compare, like any path guard. */
    if (strcmp(manifest, results_path) == 0 ||
        strcmp(manifest, summary_path) == 0 ||
        (grades_path && strcmp(manifest, grades_path) == 0)) {
        fprintf(stderr, "ERROR: an output path equals the manifest %s — "
                "refusing (would destroy the input)\n", manifest);
        fclose(mf);
        return 1;
    }
    memset(&lex, 0, sizeof(lex));
    {
        char lex_err[128];
        have_lex = truth_lexicon_load("resources/data/lexicon.tl", &lex,
                                      lex_err, sizeof(lex_err));
        if (!have_lex)
            fprintf(stderr, "WARN: lexicon not loaded (%s); atom rows use no lexicon checks\n",
                    lex_err);
    }
    /* OC-049 (fixed Oct 4, 2026): REFUSE a manifest that yields 0 countable
     * rows in this mode BEFORE any output is opened. The original defect: a
     * --binary-less run on HalluMix's numeric golds skipped every row
     * (gold_index("0|1") = -1), wrote a header-only results CSV + a claims:0
     * summary + grades, and exited 0 — vacuous success. Same guard covers an
     * empty / header-only manifest. Rewinds, so the loop below re-reads the
     * same bytes under the SAME row_countable predicate. */
    {
        char pline[LINE_CAP];
        int rows = 0, countable = 0;
        ManifestCols pc;
        manifest_cols_legacy(&pc);
        while (fgets(pline, sizeof(pline), mf)) {
            char *pf[12];
            int pnf = split_tabs(pline, pf, 12);
            if (manifest_header_cols(pf, pnf, &pc)) continue;
            if (pnf < 8) continue;            /* malformed */
            rows++;
            if (row_countable(pnf, binary, col_field(pf, pnf, pc.gold)))
                countable++;
        }
        mcols = pc;
        rewind(mf);
        if (countable == 0) {
            fprintf(stderr,
                    "ERROR: manifest %s yields 0 claims in %s mode "
                    "(%d data row(s), %d countable) — refusing to write a "
                    "vacuous receipt (OC-049). Numeric 0|1 golds need "
                    "--binary; 3-way golds must not use it.\n",
                    manifest, binary ? "--binary" : "three-way",
                    rows, countable);
            fclose(mf);
            return 1;
        }
    }
    /* Load on-disk cache (if provided) BEFORE the startup pre-pass, so
     * entries are already in the cache and kb_cache_get skips parsing on
     * a warm run (mtime match → 0 parses). */
    if (cache_path) {
        if (kb_cache_load_from_disk(&kb_cache, cache_path))
            fprintf(stderr, "kb cache loaded from %s (%d entries)\n",
                    cache_path, kb_cache.n);
    }

    /* §13 startup pre-pass (open item 2): resolve + guard EVERY countable
     * row BEFORE any output is opened, so a §13 refusal is a clean exit 1
     * that creates no artifact (and therefore has nothing to destroy). The
     * cache it populates is what the loop below loads from, so each distinct
     * .tl file is read and parsed exactly once per run — v1 re-read and
     * re-parsed every file of every row (a 69-row corpus parsed its KB 69
     * times). Runs after the OC-049 countable pre-scan so a vacuous manifest
     * still fails on its own, cheaper check first. The cache lives for the
     * whole function and is freed on every exit path below. */
    {
        const char *prep_why = NULL;
        if (kb_startup_prepass(mf, &kb_cache, binary, &mcols,
                               merge_shared_ids, &prep_why) < 0) {
            fclose(mf);
            kb_cache_free(&kb_cache);
            return 1;
        }

        /* Open outputs ONLY after the manifest validates — an output opened for
         * writing before this check can truncate an input file if the caller
         * mis-assigns positional args (P4 session: this exact bug truncated a
         * generated manifest.tsv to 0 bytes). */
        rf = fopen(results_path, "w");
        if (!rf) { fprintf(stderr, "ERROR: cannot open results %s\n", results_path); fclose(mf); kb_cache_free(&kb_cache); return 1; }
    }

    /* Phase 3: open the grading export (opt-in) and write its header record —
     * self-describing, so a consumer never guesses the corpus, the mode or the
     * parameters (the OC-037 lesson: a generated artifact names what it is). */
    if (grades_path) {
        gr = fopen(grades_path, "w");
        if (!gr) {
            fprintf(stderr, "ERROR: cannot open grades %s\n", grades_path);
            fclose(rf); fclose(mf); kb_cache_free(&kb_cache); return 1;
        }
        fprintf(gr, "{\"schema\":\"%s\",\"type\":\"header\",\"generator\":\"truth_verify\",\"manifest\":",
                TRUTH_GRADES_SCHEMA);
        jstr(gr, manifest, 0);
        fprintf(gr, ",\"mode\":\"%s\",\"tsyn\":%.4f,\"objw\":%.4f,\"dim\":%d,\"seed\":%u}\n",
                binary ? "binary" : "three_way", e2_tsyn, e2_objw, TL_DIM, TL_SEED);
    }

    fprintf(rf, "claim_id,gold,verdict,correct,n_findings,findings,"
                "fallback,sim,tlq,matched_rel,demoted,confidence,basis\n");

    /* Train the semantic-synonymy model (E2 v2 relation similarity). The model
     * learns general term equivalence from labeled pairs; it complements the
     * bigram-Dice kernel by catching semantic synonyms (Holding~Using). */
    {
        const char *sem_data = "evals/truth/sem_synonymy_data.tsv";
        e2_sem = sem_synonymy_create();
        if (e2_sem) {
            int rc = sem_synonymy_train(e2_sem, sem_data, 128, 500, 0.10f, 0.20f,
                                        20260908u);
            if (rc != 0) {
                fprintf(stderr, "WARN: semantic-synonymy train failed (%s); "
                        "E2 using bigram-Dice only\n", sem_data);
                sem_synonymy_free(e2_sem);
                e2_sem = NULL;
            } else {
                printf("semantic-synonymy: %d terms trained\n",
                       sem_synonymy_n_terms(e2_sem));
                /* Grounding-side attestation (slice 6): absent content
                 * tokens attest via trained synonyms at >= 0.50 (the
                 * test-discipline separation: synonyms train to ~0.99,
                 * non-synonyms sit at ~0.20). NULL on train failure =
                 * surface-only grounding (prior behavior). */
                truth_engine_set_tok_sim(sem_tok_sim, e2_sem, 0.50f);
            }
        }
    }

    {
        char line[LINE_CAP];
        while (fgets(line, sizeof(line), mf)) {
            char *fields[24];
            int nf = split_tabs(line, fields, 24);
            if (manifest_header_cols(fields, nf, &mcols)) continue;
            const char *id, *kb_path, *rel, *modifier, *arg1, *arg2, *functional, *neg, *gold;
            const char *apred, *aarity, *aslots, *atime_s, *amods, *asense;
            TlKB kb;
            const char *pat[2];
            size_t n_args, cnt = 0;
            int has_neg, has_pos, has_conflict = 0;
            TruthAtom atom;
            TruthAtomResult am;
            char atom_err[128];
            int atom_mode = 0, atom_ok = 0, atom_declined = 0;
            const char *verdict;
            int gold_i, correct;
            TruthFinding findings[MAX_FINDINGS];
            int n_find = 0;
            /* Full list — sized for MAX_FINDINGS(64) x the longest outpoint
             * name. The old [256] silently truncated at ~11 findings, so a
             * findings-heavy corpus's CSV disagreed with the JSONL export
             * (truth_grade_check caught it, Sep 30, 2026). */
            char findings_str[4096] = "";
            size_t pos = 0;
            TruthClaim claim;
            const char *structural_reason = "";
            const char *basis_str;
            TruthVerdictDerivation vd;
            SemResult sem;
            int sem_fired = 0;
            int sem_scored = 0;   /* the fallback RAN (gate passed; fired or not) */
            memset(&sem, 0, sizeof(sem));
            int demoted = 0;
            int tier_this = TIER_MEDIUM;

            if (nf < 8) continue;               /* malformed */
            id = col_field(fields, nf, mcols.id);
            kb_path = col_field(fields, nf, mcols.kb);
            rel = col_field(fields, nf, mcols.rel);
            modifier = col_field(fields, nf, mcols.mod);
            arg1 = col_field(fields, nf, mcols.arg1);
            arg2 = col_field(fields, nf, mcols.arg2);
            functional = col_field(fields, nf, mcols.func);
            neg = col_field(fields, nf, mcols.neg);
            gold = col_field(fields, nf, mcols.gold);
            apred = col_field(fields, nf, mcols.pred);
            aarity = col_field(fields, nf, mcols.arity);
            aslots = col_field(fields, nf, mcols.slots);
            atime_s = col_field(fields, nf, mcols.atime);
            amods = col_field(fields, nf, mcols.mods);
            asense = col_field(fields, nf, mcols.sense);
            memset(&atom, 0, sizeof(atom));
            memset(&am, 0, sizeof(am));
            atom_err[0] = '\0';
            atom_mode = (mcols.pred >= 0 && apred[0] && strcmp(apred, "-") != 0);
            if (atom_mode) {
                atom_rows++;
                atom_ok = truth_atom_parse_fields(&atom, apred, aarity, aslots,
                                                  atime_s, amods, asense,
                                                  atom_err, sizeof(atom_err));
            }
            /* Shared with the OC-049 pre-scan: same predicate, no drift. */
            if (!row_countable(nf, binary, gold)) continue;
            /* Canonical RELATION + MODIFIER pair key: a match requires both
             * the base relation AND the modifier to agree (Target 13). */
            char rel_key[96];
            rel_pair_key(rel, modifier, rel_key, sizeof(rel_key));
            gold_i = binary ? (strcmp(gold, "0") == 0 ? 0 : 1)
                            : gold_index(gold);

            if (dbg) { fprintf(dbg, "load %s\n", id); fflush(dbg); }
            {
                /* §13: kb_path may be a ';' -separated list of KBs merged
                 * into one evidence pool. rc -1 = structural refusal —
                 * discard the whole run: a partial receipt must never
                 * ship, and a receipt over a mis-merged pool is wrong. */
                const char *refuse_why = NULL;
                int lrc = load_kb_list(&kb_cache, kb_path, &kb, merge_shared_ids, &refuse_why);
                if (lrc < 0) {
                    tl_kb_free(&kb);
                    fclose(mf);
                    fclose(rf);
                    kb_cache_free(&kb_cache);
                    return refuse_run(results_path, grades_path, manifest, refuse_why);
                }
                if (lrc == 0) {
                    fprintf(stderr, "claim %s: KB load failed (%s)\n", id, kb_path);
                    tl_kb_free(&kb);
                    continue;
                }
            }
            if (dbg) { fprintf(dbg, "loaded %s\n", id); fflush(dbg); }

            /* Build the CLAIM as an audit participant (E3.5 scope d). The
             * claim is NOT asserted into the KB — it is the datum being
             * checked, examined against the evidence by the claim-side
             * detectors (claim-side Contrary Facts / claim-side Falsehood). */
            {
                memset(&claim, 0, sizeof(claim));
                snprintf(claim.id, sizeof(claim.id), "%.23s", id);
                /* OC-045: never truncate silently. The old "%.23s" against
                 * char[24] cut the 24-char relation CalledForNonInterference
                 * to 23, so the structural verdict (which pattern-matches the
                 * full manifest string) and the claim-side detectors (which
                 * read this struct) disagreed on the same claim. */
                if (strlen(rel_key) >= sizeof(claim.relation)) {
                    fprintf(stderr, "WARN: claim %s: relation key '%s' exceeds "
                            "%d chars; truncated in the claim participant\n",
                            id, rel_key, (int)sizeof(claim.relation) - 1);
                }
                snprintf(claim.relation, sizeof(claim.relation), "%s", rel_key);
                if (strlen(arg1) >= sizeof(claim.args[0])) {
                    fprintf(stderr, "WARN: claim %s: arg1 '%s' exceeds %d "
                            "chars; truncated in the claim participant\n",
                            id, arg1, (int)sizeof(claim.args[0]) - 1);
                }
                snprintf(claim.args[0], sizeof(claim.args[0]), "%s", arg1);
                if (strcmp(arg2, "-") != 0 && arg2[0]) {
                    if (strlen(arg2) >= sizeof(claim.args[1])) {
                        fprintf(stderr, "WARN: claim %s: arg2 '%s' exceeds %d "
                                "chars; truncated in the claim participant\n",
                                id, arg2, (int)sizeof(claim.args[1]) - 1);
                    }
                    snprintf(claim.args[1], sizeof(claim.args[1]), "%s", arg2);
                    claim.n_args = 2;
                } else {
                    claim.n_args = 1;
                }
                /* Manifest flags are 0|1 (truth_fever.py / truth_hallumix.py
                 * emit numerals). The extraction template spells them y|n, so
                 * manifest_flag accepts both and WARNS on anything else: a
                 * y|n manifest read by a '1'-only test silently made every
                 * negated claim positive, and the four negated TIME claims
                 * REFUTED against their own attesting evidence (OC-046). */
                claim.functional = manifest_flag(functional, "functional", id);
                claim.negated    = manifest_flag(neg, "neg", id);
                snprintf(claim.source, sizeof(claim.source), "the claim");
            }

            n_args = (strcmp(arg2, "-") == 0) ? 1 : 2;
            if (atom_mode) {
                has_neg = has_pos = has_conflict = 0;
                if (!atom_ok) {
                    snprintf(am.verdict, sizeof(am.verdict), "UNKNOWN");
                    snprintf(am.reason, sizeof(am.reason), "%s",
                             atom_err[0] ? atom_err : "fused name rejected");
                    am.declined = 1;
                } else if (!truth_atom_match(&kb, have_lex ? &lex : NULL, &atom,
                                            claim.functional, claim.negated, &am)) {
                    snprintf(am.verdict, sizeof(am.verdict), "UNKNOWN");
                    snprintf(am.reason, sizeof(am.reason), "no record decides");
                    am.declined = 1;
                }
                verdict = am.verdict;
                structural_reason = am.reason;
                atom_declined = am.declined;
                if (atom_declined) {
                    atom_declines++;
                    if (strcmp(am.reason, "time absent") == 0) atom_time_absent++;
                    else if (strcmp(am.reason, "time conflict") == 0) atom_time_conflict++;
                    else if (strcmp(am.reason, "no sense") == 0) atom_no_sense++;
                }
                has_pos = (!am.declined && strcmp(verdict, "SUPPORTS") == 0);
                has_neg = (!am.declined && strcmp(verdict, "REFUTES") == 0);
            } else {
            pat[0] = arg1;
            pat[1] = arg2;

            /* REFUTES path 1: explicitly negated claim fact present. */
            {
                const TlFact **f = tl_kb_match_neg(&kb, rel_key, pat, n_args, 1, &cnt);
                has_neg = (cnt > 0);
                if (f) free(f);
            }
            /* SUPPORTS path: positive claim fact present (base or derived). */
            {
                const TlFact **f = tl_kb_match_neg(&kb, rel_key, pat, n_args, 0, &cnt);
                has_pos = (cnt > 0);
                if (f) free(f);
            }
            /* REFUTES path 2: functional relation, different arg2 for arg1.
             * E2 FIX: the pattern is {arg1, NULL} with n_args=2 (NULL =
             * wildcard in tl_kb_match_neg). The old code passed a 1-arg
             * pattern, which can never match a 2-arg fact (pattern arity
             * must equal fact arity) — the path was dead code. */
            if (claim.functional && n_args == 2) {
                const char *pat1[2];
                const TlFact **f;
                pat1[0] = arg1;
                pat1[1] = NULL;
                f = tl_kb_match_neg(&kb, rel_key, pat1, 2, 0, &cnt);
                for (size_t i = 0; f && i < cnt; i++) {
                    if (f[i]->n_args == 2 && f[i]->args[1] &&
                        strcmp(f[i]->args[1], arg2) != 0) {
                        has_conflict = 1;
                        break;
                    }
                }
                if (f) free(f);
            }

            if (claim.negated) {
                /* The claim asserts !P: SUPPORTS iff the negated fact is
                 * derivable; REFUTES iff the positive fact is (evidence
                 * asserts P, contradicting the claim). */
                if (has_neg)      verdict = "SUPPORTS";
                else if (has_pos) verdict = "REFUTES";
                else              verdict = "UNKNOWN";
            } else {
                if (has_neg || has_conflict) verdict = "REFUTES";
                else if (has_pos)            verdict = "SUPPORTS";
                else                         verdict = "UNKNOWN";
            }

            /* The proposal's own reason — carried into the derivation so a
             * verdict resting on evidence geometry (the claim-side detectors
             * declined) can NAME the geometry that decided it. */
            structural_reason = has_conflict
                                  ? "functional value conflict "
                                    "(claim-side detectors declined)"
                              : has_neg ? "explicit negation witness"
                              : has_pos ? "evidence asserts the claimed tuple"
                              : "no record decides";
            }

            /* (E2 semantic matching — the analogical fallback — moved AFTER
             * the findings→verdict derivation: the derivation decides whether
             * the claim is still UNKNOWN when every findings-based basis
             * declined. See below.) */

            /* Outpoint audit over the evidence KB + the claim participant.
             * P5: the pluspoint sink is installed ONLY around the audit call,
             * so every mark traces to a detector decision on this claim's
             * data (never to a later bookkeeping step). */
            if (dbg) { fprintf(dbg, "pre-audit %s\n", id); fflush(dbg); }
            truth_scope_log_init(&g_plog);
            truth_engine_set_scope_mark(truth_scope_log_mark, &g_plog);
            int audit_ok = truth_engine_audit_claim(&kb, &claim, findings,
                                                    MAX_FINDINGS, &n_find);
            truth_engine_set_scope_mark(NULL, NULL);
            if (audit_ok) {
                if (dbg) { fprintf(dbg, "audit-ok %s n=%d\n", id, n_find); fflush(dbg); }
                int seen[MAX_OUTPOINTS];
                int n_seen = 0;
                for (int i = 0; i < n_find && i < MAX_FINDINGS; i++) {
                    int s;
                    for (s = 0; s < n_op; s++)
                        if (strcmp(op_names[s], findings[i].outpoint) == 0) break;
                    if (s == n_op && n_op < MAX_OUTPOINTS) {
                        snprintf(op_names[n_op], sizeof(op_names[n_op]), "%.39s",
                                 findings[i].outpoint);
                        op_findings[n_op] = 0;
                        op_claims[n_op] = 0;
                        n_op++;
                    }
                    if (s < n_op) {
                        int k, already = 0;
                        op_findings[s]++;
                        /* E3.5 fix: op_claims counts CLAIMS per outpoint type.
                         * The old code reset first_of_type=1 inside this loop,
                         * so claims_with always equaled findings. Track seen
                         * types per claim instead. */
                        for (k = 0; k < n_seen; k++)
                            if (seen[k] == s) { already = 1; break; }
                        if (!already && n_seen < MAX_OUTPOINTS) {
                            op_claims[s]++;
                            seen[n_seen++] = s;
                        }
                    }
                    if (pos < sizeof(findings_str) - 40) {
                        pos += (size_t)snprintf(findings_str + pos,
                                                sizeof(findings_str) - pos,
                                                "%s%s", (i > 0) ? "; " : "",
                                                findings[i].outpoint);
                    }
                }
            }

            /* Findings → verdict derivation v2 (design §4.7, outpoint-first):
             * the audit findings DECIDE the verdict when a claim-side
             * detector fired; otherwise the derivation records that the
             * detectors declined and which evidence geometry carried the
             * verdict. Rule 1 (attested support) is now one basis among the
             * rules, not a post-hoc amendment. */
            /* The structural proposal BEFORE the derivation — the CSV reports
             * only `demoted` (whether it changed); the grading export reports
             * both, so a consumer sees what the findings overrode. */
            const char *proposal_verdict = verdict;
            memset(&vd, 0, sizeof(vd));
            truth_engine_derive_verdict_ex(&kb, &claim, verdict,
                                           structural_reason, findings, n_find,
                                           &vd);
            verdict = vd.verdict;
            basis_str = vd.basis;
            demoted = vd.changed;
            if (vd.findings_judged) n_findings_driven++;
            /* A word-level atom decline is a named miss, not a falsehood:
             * keep UNKNOWN and do not let findings or fallback flip it. */
            if (atom_declined) {
                snprintf(vd.verdict, sizeof(vd.verdict), "UNKNOWN");
                snprintf(vd.basis, sizeof(vd.basis), "structural_absent");
                snprintf(vd.detail, sizeof(vd.detail), "%.170s",
                         structural_reason);
                vd.changed = 1;
                verdict = vd.verdict;
                basis_str = vd.basis;
                demoted = 1;
                if (n_findings_driven > 0 && vd.findings_judged)
                    n_findings_driven--;
            }

            /* E2 semantic matching v1: analogical fallback on UNKNOWN — but
             * NEVER over a verdict the findings layer decided as conclusive.
             * Rule 1's demotion (attestation_gap_support) means the tuple IS
             * addressed and its support is circular (OC-010); re-supporting
             * it by analogy would undo the attestation judgment.
             * Gates: positive claims only (a negated claim's UNKNOWN means
             * neither ¬P nor P is derivable — a lexically-similar positive
             * relation cannot support ¬P), and not attestation_gap_support.
             * Omitted Data (findings_judged=1, verdict=UNKNOWN,
             * basis=no_record_decides) means the claim is undecided — the
             * analogical fallback may still fire. The verdict=="UNKNOWN"
             * check already excludes Falsehood/Contrary Facts (verdict=REFUTES). */
            if (!atom_mode && strcmp(verdict, "UNKNOWN") == 0 && !claim.negated &&
                strcmp(basis_str, "attestation_gap_support") != 0) {
                int bq = (strcmp(arg2, "-") != 0);
                sem_scored = 1;
                sem_fired = sem_fallback(&kb, rel_key, arg1,
                                         bq ? arg2 : arg1,
                                         bq, claim.functional, &sem);
                if (sem_fired) verdict = sem.refute ? "REFUTES" : "SUPPORTS";
                if (n_e2 < E2_MAX_FLIPS) {
                    E2LogRow *row = &e2log[n_e2++];
                    snprintf(row->id, sizeof(row->id), "%.31s", id);
                    snprintf(row->gold, sizeof(row->gold), "%.23s", gold);
                    snprintf(row->matched_rel, sizeof(row->matched_rel),
                             "%.63s", sem.matched_rel);
                    snprintf(row->verdict, sizeof(row->verdict), "%.11s",
                             sem_fired ? verdict : "none");
                    row->sim = sem.sim;
                    row->tlq = sem.tlq;
                    row->score = sem.score;
                    row->mass = sem.mass;
                    row->fired = sem_fired;
                    row->valid = (sem.score >= 0.0f);
                    n_e2_flips += sem_fired;
                }
            }
            if (sem_fired) basis_str = "semantic_fallback";

            /* ---- Cross-vocabulary claim bridging (design §10) -------------
             * If the verdict is still UNKNOWN after E2 and the claim's
             * arguments are natural-language surfaces (not minted ids), try
             * to resolve them to KB entity ids via MentionText declarations.
             * If bridging succeeds, re-check the structural match against the
             * bridged entity ids — a match flips the verdict to SUPPORTS.
             * Honest-decline: no MentionText declarations, no match >=
             * threshold, or an ambiguous top score → no bridge, verdict stays.
             * Bridges never fire on already-minted-id surfaces. */
            if (!atom_mode && strcmp(verdict, "UNKNOWN") == 0) {
                TruthEntityMatch bridges[8];
                int n_bridged = truth_claim_bridge(&kb, &claim, bridges, 8, 0.85f);
                if (n_bridged > 0) {
                    /* Re-check structural match with bridged entity ids. */
                    const char *bridged_args[2] = { NULL, NULL };
                    int n_bridged_args = 0;
                    for (int bi = 0; bi < n_bridged && bi < claim.n_args; bi++) {
                        bridged_args[n_bridged_args] = bridges[bi].entity_id;
                        n_bridged_args++;
                    }
                    if (n_bridged_args == claim.n_args) {
                        const TlFact **bf = tl_kb_match_neg(
                            &kb, claim.relation, bridged_args,
                            claim.n_args, 0, &cnt);
                        has_pos = (cnt > 0);
                        if (bf) free(bf);
                        if (has_pos) {
                            verdict = "SUPPORTS";
                            basis_str = "cross_vocab_bridge";
                            if (dbg) {
                                fprintf(dbg, "bridge %s: %d surface(s) "
                                        "resolved → SUPPORTS\n", id, n_bridged);
                                fflush(dbg);
                            }
                        }
                    }
                }
            }

            /* Basis tally (which mechanism decided this verdict). */
            for (int b = 0; b < N_BASIS; b++) {
                if (strcmp(basis_str, BASIS_NAMES[b]) == 0) {
                    basis_n[b]++;
                    break;
                }
            }

            if (demoted) {
                if (n_demoted < DEMOTED_CAP)
                    snprintf(demoted_ids[n_demoted],
                             sizeof(demoted_ids[n_demoted]), "%.31s", id);
                n_demoted++;
                if (dbg) { fprintf(dbg, "demoted %s basis=%s\n", id, basis_str);
                           fflush(dbg); }
            }

            /* ---- E5 track records (P4): label-free source attribution ---
             * Every ProvSrc-attributed prov row is an assertion by that
             * source; a finding whose location leads with that prov id is
             * flagged against it (Skill 10 track-record factor). Mention-
             * family findings lead with entity ids and claim-side findings
             * lead with "claim " — both stay unattributed. */
            {
                char seen_src[8][16];
                int n_seen_src = 0, timed_any = 0;
                size_t npr = 0;
                const TlFact **pr = tl_kb_match(&kb, "Prov", NULL, 0, &npr);
                for (size_t i = 0; pr && i < npr; i++) {
                    char pid[64], s[16], tv[64];
                    int r = -1, dup = 0, k;
                    if (!pr[i] || pr[i]->n_args < 1) continue;
                    snprintf(pid, sizeof(pid), "%s", pr[i]->args[0]);
                    if (!prov_val(&kb, "ProvSrc", pid, s, sizeof(s))) continue;
                    for (k = 0; k < n_tracks; k++)
                        if (strcmp(tracks[k].claim, id) == 0 &&
                            strcmp(tracks[k].src, s) == 0) { r = k; break; }
                    if (r < 0 && n_tracks < TRACK_CAP) {
                        r = n_tracks++;
                        snprintf(tracks[r].claim,
                                 sizeof(tracks[r].claim), "%.31s", id);
                        snprintf(tracks[r].src,
                                 sizeof(tracks[r].src), "%.15s", s);
                        tr_sources++;
                    }
                    if (r >= 0) tracks[r].n_assert++;
                    tr_assert_total++;
                    for (k = 0; k < n_seen_src; k++)
                        if (strcmp(seen_src[k], s) == 0) { dup = 1; break; }
                    if (!dup && n_seen_src < 8)
                        snprintf(seen_src[n_seen_src++],
                                 sizeof(seen_src[0]), "%.15s", s);
                    if (prov_val(&kb, "ProvTime", pid, tv, sizeof(tv)))
                        timed_any = 1;
                }
                if (pr) free(pr);

                for (int i = 0; i < n_find && i < MAX_FINDINGS; i++) {
                    const char *loc = findings[i].location;
                    char pid[64] = "", s[16];
                    int j = 1, k, r = -1;
                    size_t tl;
                    if (loc[0] != 'P') continue;
                    while (loc[j] >= '0' && loc[j] <= '9') j++;
                    if (j < 2) continue;    /* "P" with no digits */
                    if (!(loc[j] == ' ' || loc[j] == '(')) continue;
                    snprintf(pid, sizeof(pid), "%.*s", j, loc);
                    if (!prov_val(&kb, "ProvSrc", pid, s, sizeof(s))) continue;
                    for (k = 0; k < n_tracks; k++)
                        if (strcmp(tracks[k].claim, id) == 0 &&
                            strcmp(tracks[k].src, s) == 0) { r = k; break; }
                    if (r < 0) continue;
                    if (tracks[r].n_flag == 0) tr_sources_flagged++;
                    tracks[r].n_flag++;
                    tr_flag_total++;
                    tl = strlen(tracks[r].types);
                    if (tl && tl + 2 < TRACK_TYPES_CAP) {
                        tracks[r].types[tl++] = ';';
                        tracks[r].types[tl++] = ' ';
                        tracks[r].types[tl] = '\0';
                    }
                    if (tl < TRACK_TYPES_CAP)
                        snprintf(tracks[r].types + tl,
                                 TRACK_TYPES_CAP - tl, "%.30s",
                                 findings[i].outpoint);
                }
                /* Skill 12 tier (rubric documented in the summary):
                 * LOW — demoted verdict, Contrary Facts finding, or UNKNOWN
                 *   verdict may be unreliable.
                  * MEDIUM � Falsehood finding (system found the claim is false;
                  *   consistent with REFUTES, contradictory with SUPPORTS), or
                  *   any other evidence-integrity finding (Omitted Data, Added
                  *   Inapplicable Data, Wrong Source, Incorrectly Included Datum,
                  *   Altered Sequence, Added Time), or semantic-fallback flip.
                  *   These mean the verdict is probably OK but has caveats.
                  * HIGH � clean structural verdict, zero findings, >=2 distinct
                  *   sources, provenance dating present. Most reliable. */
                {
                    int has_falsehood = 0, has_contrary = 0, has_other = 0;
                    int i;
                    for (i = 0; i < n_find && i < MAX_FINDINGS; i++) {
                        if (strcmp(findings[i].outpoint, "Falsehood") == 0)
                            has_falsehood = 1;
                        else if (strcmp(findings[i].outpoint, "Contrary Facts") == 0)
                            has_contrary = 1;
                        else
                            has_other = 1;
                    }
                    int unknown_vacuous = (strcmp(verdict, "UNKNOWN") == 0 && n_find == 0);
                    if (demoted || has_contrary || unknown_vacuous || sem_fired)
                        tier_this = TIER_LOW;
                    else if (has_falsehood || strcmp(basis_str, "attested_support") == 0)
                        tier_this = TIER_HIGH;
                    else if (n_find > 0)
                        tier_this = TIER_MEDIUM;
                    else if (n_seen_src >= 2 && timed_any)
                        tier_this = TIER_HIGH;
                    else
                        tier_this = TIER_MEDIUM;
                }
            }
            /* ---- end E5 per-claim block -------------------------------- */

            if (binary) {
                /* Binary: gold 0=faithful (correct iff SUPPORTS), 1=hallucinated
                 * (correct iff REFUTES or UNKNOWN). */
                int vi = verdict_index(verdict); /* 0=SUP 1=REF 2=UNKNOWN */
                correct = (gold_i == 0) ? (vi == 0) : (vi != 0);
            } else {
                correct = (verdict_index(verdict) == gold_i);
            }
            st.n_total++;
            st.n_correct += correct;
            st.confusion[gold_i][verdict_index(verdict)]++;
            tier_n[tier_this]++;
            tier_correct[tier_this] += correct;
            if (gold_i >= 0 && gold_i < 3)
                tier_gold[tier_this][gold_i]++;

            /* P5: fold this claim's pluspoint scope into the corpus
             * aggregates and the per-tier density context. */
            {
                int pj[TRUTH_PLUSPOINT_COUNT], ps[TRUTH_PLUSPOINT_COUNT];
                int pv[TRUTH_PLUSPOINT_COUNT], t;
                truth_scope_totals(&g_plog, pj, ps, pv);
                for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++) {
                    plp_judged[t] += pj[t];
                    plp_sat[t] += ps[t];
                    plp_vio[t] += pv[t];
                }
                if (truth_scope_judged_count(&g_plog) > 0) {
                    double d = (double)truth_scope_density(&g_plog);
                    plp_claims++;
                    plp_density_sum += d;
                    tier_plp_density[tier_this] += d;
                    tier_plp_n[tier_this]++;
                }
                plp_dropped += g_plog.dropped;
            }

            if (dbg) { fprintf(dbg, "pre-free %s\n", id); fflush(dbg); }
            tl_kb_free(&kb);
            if (dbg) { fprintf(dbg, "freed %s\n", id); fflush(dbg); }

            /* §13 per-KB verdict provenance (honest-scope item 2): which of
             * the row's kb_path files ALONE yields the structural proposal.
             * Resolve again for the individual file list (cache hit — no
             * re-parse). Single-path rows reuse the structural proposal
             * (identical by construction: load_kb_list loaded THIS program,
             * so re-running kb_file_verdict would reproduce it) — no added
             * forward-chain cost, and incumbent receipts stay byte-identical.
             * Multi-path rows run kb_file_verdict per file (each loads and
             * forward-chains its OWN private KB — attribution only, never the
             * merged pool, never the audit). Reports the per-file STRUCTURAL
             * verdict: demotion / E2-fallback / findings-derived changes are
             * claim-vs-pool properties, not per-file ones. */
            char prov_str[1024] = "";
            size_t prov_pos = 0;
            int prov_n = 0;
            {
                char prov_buf[LINE_CAP];
                char *prov_paths[KB_LIST_MAX];
                int prov_idx[KB_LIST_MAX];
                const char *prov_why = NULL;
                if (kb_row_resolve(&kb_cache, kb_path, prov_buf,
                                   sizeof(prov_buf), prov_paths, prov_idx,
                                   &prov_n, &prov_why) == 1 && prov_n > 0) {
                    for (int p_i = 0; p_i < prov_n; p_i++) {
                        const char *fv;
                        if (prov_n == 1) {
                            fv = proposal_verdict;
                        } else {
                            const TlProgram *prog =
                                &kb_cache.v[prov_idx[p_i]].prog;
                            fv = kb_file_verdict(prog, rel_key, arg1, arg2,
                                                claim.functional, claim.negated);
                            if (!fv) fv = "UNKNOWN";
                        }
                        /* Raw path (same string as the kb list segment), so a
                         * grades consumer can zip kb.split(';') with this. */
                        int pn = (int)snprintf(prov_str + prov_pos,
                                               sizeof(prov_str) - prov_pos,
                                               "%s%s=%s",
                                               prov_pos ? ";" : "",
                                               prov_paths[p_i], fv);
                        if (pn > 0 && (size_t)pn < sizeof(prov_str) - prov_pos)
                            prov_pos += (size_t)pn;
                    }
                }
            }
            if (dbg) {
                fprintf(dbg, "kbprov %s: %s\n", id,
                        prov_str[0] ? prov_str : "-");
                fflush(dbg);
            }

            /* CSV field escaping (RFC 4180): the findings list is a quoted
             * field and outpoint names can contain quotes (demo corpus) —
             * see cesc(). Only this field can; the rest are identifiers. */
            char findings_csv[8200];
            cesc(findings_str, findings_csv, sizeof(findings_csv));
            fprintf(rf, "%s,%s,%s,%d,%d,\"%s\",%d,%.4f,%.4f,%s,%d,%s,%s\n",
                    id, gold, verdict, correct, n_find, findings_csv,
                    sem_fired, sem.sim, sem.tlq,
                    sem.matched_rel[0] ? sem.matched_rel : "-", demoted,
                    TIER_NAMES[tier_this], basis_str);
            if (dbg) { fprintf(dbg, "wrote %s\n", id); fflush(dbg); }

            /* Phase 3 delivery: the same grading as a machine-readable record.
             * Everything the CSV row + summary carry, plus what they cannot:
             * the structural proposal and its reason, the findings' content /
             * location / confidence, the fallback's score and mass, and this
             * claim's pluspoint coverage INCLUDING the not-judged names — a
             * decline is first-class output, never a silent absence. */
            if (gr) {
                int pj[TRUTH_PLUSPOINT_COUNT], ps[TRUTH_PLUSPOINT_COUNT];
                int pv[TRUTH_PLUSPOINT_COUNT], t, first;
                truth_scope_totals(&g_plog, pj, ps, pv);
                fprintf(gr, "{\"schema\":\"%s\",\"type\":\"claim\",\"claim_id\":",
                        TRUTH_GRADES_SCHEMA);
                jstr(gr, id, 0);
                fprintf(gr, ",\"kb\":");
                jstr(gr, kb_path, 0);
                /* §13 per-KB provenance: present ONLY on multi-path rows (a
                 * single-file row's attribution is trivially the kb field),
                 * so every incumbent single-path export stays byte-identical.
                 * Parallel ';' -list to kb: rawpath=STRUCTURALVERDICT pairs. */
                if (prov_n > 1) {
                    fprintf(gr, ",\"kb_provenance\":");
                    jstr(gr, prov_str, 0);
                }
                fprintf(gr, ",\"query\":{\"rel\":");
                jstr(gr, rel, 0);
                if (modifier[0]) {
                    fprintf(gr, ",\"modifier\":");
                    jstr(gr, modifier, 0);
                }
                fprintf(gr, ",\"arg1\":");
                jstr(gr, arg1, 0);
                fprintf(gr, ",\"arg2\":");
                jstr(gr, (strcmp(arg2, "-") == 0) ? "" : arg2, 1);
                fprintf(gr, ",\"arity\":%d,\"functional\":%s,\"negated\":%s}",
                        (int)n_args, claim.functional ? "true" : "false",
                        claim.negated ? "true" : "false");
                fprintf(gr, ",\"gold\":");
                jstr(gr, gold, 0);
                fprintf(gr, ",\"proposal\":{\"verdict\":");
                jstr(gr, proposal_verdict, 0);
                fprintf(gr, ",\"reason\":");
                jstr(gr, structural_reason, 0);
                fprintf(gr, "},\"verdict\":");
                jstr(gr, verdict, 0);
                fprintf(gr, ",\"basis\":");
                jstr(gr, basis_str, 0);
                fprintf(gr, ",\"derivation\":{\"findings_judged\":%d,"
                        "\"changed\":%s,\"detail\":",
                        vd.findings_judged, vd.changed ? "true" : "false");
                jstr(gr, vd.detail, 1);
                fprintf(gr, "},\"confidence\":");
                jstr(gr, TIER_NAMES[tier_this], 0);
                fprintf(gr, ",\"correct\":%s,\"findings\":[",
                        correct ? "true" : "false");
                for (int i = 0; i < n_find && i < MAX_FINDINGS; i++) {
                    fprintf(gr, "%s{\"outpoint\":", i ? "," : "");
                    jstr(gr, findings[i].outpoint, 0);
                    fprintf(gr, ",\"confidence\":%.2f,\"relation\":",
                            (double)findings[i].confidence);
                    jstr(gr, findings[i].relation, 1);
                    fprintf(gr, ",\"args\":[");
                    for (int a = 0; a < findings[i].n_args && a < 4; a++) {
                        if (a) fputc(',', gr);
                        jstr(gr, findings[i].args[a], 0);
                    }
                    fprintf(gr, "],\"time\":");
                    jstr(gr, findings[i].time, 1);
                    fprintf(gr, ",\"source\":");
                    jstr(gr, findings[i].source, 1);
                    fprintf(gr, ",\"negated\":%s,\"location\":",
                            findings[i].negated ? "true" : "false");
                    jstr(gr, findings[i].location, 0);
                    fputc('}', gr);
                }
                fprintf(gr, "],\"fallback\":{\"scored\":%s,\"fired\":%s,\"sim\":%.4f,"
                        "\"tlq\":%.4f,\"score\":%.4f,\"mass\":%.4f,"
                        "\"matched_rel\":",
                        sem_scored ? "true" : "false",
                        sem_fired ? "true" : "false", (double)sem.sim,
                        (double)sem.tlq, (double)sem.score, (double)sem.mass);
                jstr(gr, sem.matched_rel, 1);
                fprintf(gr, "},\"pluspoints\":{\"judged\":%d,\"satisfied\":%d,"
                        "\"violated\":%d,\"dropped\":%d,\"not_judged\":[",
                        truth_scope_judged_count(&g_plog),
                        truth_scope_satisfied_count(&g_plog),
                        truth_scope_judged_count(&g_plog) -
                            truth_scope_satisfied_count(&g_plog),
                        g_plog.dropped);
                first = 1;
                for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++) {
                    if (pj[t] != 0) continue;
                    if (!first) fputc(',', gr);
                    jstr(gr, truth_pluspoint_names[t], 0);
                    first = 0;
                }
                fprintf(gr, "],\"violated_names\":[");
                first = 1;
                for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++) {
                    if (pv[t] == 0) continue;
                    if (!first) fputc(',', gr);
                    jstr(gr, truth_pluspoint_names[t], 0);
                    first = 0;
                }
                fprintf(gr, "]}}\n");
            }
        }
    }
    fclose(mf);
    fclose(rf);
    if (dbg) { fprintf(dbg, "all-done n_total=%d\n", st.n_total); fflush(dbg); }

    /* ---- E5 slice 2: track-record-derived SourceRank/RelReq -------------- */
    if (source_ranks_path && n_tracks > 0) {
        FILE *sr = fopen(source_ranks_path, "w");
        if (sr) {
            typedef struct { char src[16]; int n_assert, n_flag; } SrcStat;
            SrcStat stats[256]; int n_stats = 0;
            for (int i = 0; i < n_tracks; i++) {
                int found = -1;
                for (int j = 0; j < n_stats; j++)
                    if (strcmp(stats[j].src, tracks[i].src) == 0) { found = j; break; }
                if (found < 0) { found = n_stats++;
                    snprintf(stats[found].src, sizeof(stats[found].src), "%s", tracks[i].src);
                    stats[found].n_assert = stats[found].n_flag = 0; }
                stats[found].n_assert += tracks[i].n_assert;
                stats[found].n_flag   += tracks[i].n_flag;
            }
            for (int i = 0; i < n_stats; i++) {
                char level[4];
                if (stats[i].n_assert == 0) snprintf(level, sizeof(level), "L3");
                else {
                    double rate = (double)stats[i].n_flag / stats[i].n_assert;
                    if      (rate <= 0.10) snprintf(level, sizeof(level), "L1");
                    else if (rate <= 0.25) snprintf(level, sizeof(level), "L2");
                    else if (rate <= 0.50) snprintf(level, sizeof(level), "L3");
                    else if (rate <= 0.75) snprintf(level, sizeof(level), "L4");
                    else                   snprintf(level, sizeof(level), "L5");
                }
                fprintf(sr, "SourceRank(%s, %s).\n", stats[i].src, level);
            }

            /* RelReq emission: per-relation flag rate → L1..L5. */
            typedef struct { char rel[64]; int n_assert, n_flag; } RelStat;
            RelStat rstats[256]; int n_rstats = 0;
            for (int i = 0; i < n_tracks; i++) {
                const char *rel = NULL;
                const char *types = tracks[i].types;
                if (types && types[0]) {
                    while (*types == ';' || *types == ' ') types++;
                    if (*types) {
                        char relbuf[64] = {0}; int n = 0;
                        while (*types && *types != ';' && n < 63) relbuf[n++] = *types++;
                        relbuf[n] = '\0'; rel = relbuf;
                    }
                }
                if (!rel) continue;
                int found = -1;
                for (int j = 0; j < n_rstats; j++)
                    if (strcmp(rstats[j].rel, rel) == 0) { found = j; break; }
                if (found < 0) { found = n_rstats++;
                    snprintf(rstats[found].rel, sizeof(rstats[found].rel), "%s", rel);
                    rstats[found].n_assert = rstats[found].n_flag = 0; }
                rstats[found].n_assert += tracks[i].n_assert;
                rstats[found].n_flag   += tracks[i].n_flag;
            }
            for (int i = 0; i < n_rstats; i++) {
                char level[4];
                if (rstats[i].n_assert == 0) snprintf(level, sizeof(level), "L3");
                else {
                    double rate = (double)rstats[i].n_flag / rstats[i].n_assert;
                    if      (rate <= 0.10) snprintf(level, sizeof(level), "L1");
                    else if (rate <= 0.25) snprintf(level, sizeof(level), "L2");
                    else if (rate <= 0.50) snprintf(level, sizeof(level), "L3");
                    else if (rate <= 0.75) snprintf(level, sizeof(level), "L4");
                    else                   snprintf(level, sizeof(level), "L5");
                }
                fprintf(sr, "RelReq(%s, %s).\n", rstats[i].rel, level);
            }
            fclose(sr);
            if (dbg) { fprintf(dbg, "source-ranks: %d sources, %d relations → %s\n", n_stats, n_rstats, source_ranks_path); fflush(dbg); }
        } else {
            fprintf(stderr, "WARN: cannot open source-ranks output %s\n", source_ranks_path);
        }
    }

    /* OC-049 belt: rows were countable but NONE produced a verdict (every
     * KB load failed, or every row skipped below the shared predicate) —
     * the same vacuous success. Refuse via the shared helper (results +
     * grades removed, summary never opened, exit 1). */
    if (st.n_total == 0) {
        kb_cache_free(&kb_cache);
        return refuse_run(results_path, grades_path, manifest,
                          "manifest processed 0 claims (every row skipped — see messages above)");
    }

    /* Summary */
    {
        FILE *sf = fopen(summary_path, "w");
        if (dbg) { fprintf(dbg, "summary-opened\n"); fflush(dbg); }
        FILE *out = sf ? sf : stdout;
        fprintf(out, "TruthEngine claim verification (Target D)\n");
        fprintf(out, "manifest: %s\n\n", manifest);
        fprintf(out, "claims: %d  correct: %d  accuracy: %.4f\n\n",
                st.n_total, st.n_correct,
                st.n_total ? (double)st.n_correct / st.n_total : 0.0);
        if (binary) {
            /* Binary: gold 0=faithful, 1=hallucinated. Verdict distribution
             * per gold label (SUPPORTS / REFUTES / UNKNOWN). */
            fprintf(out, "Per gold label (n, correct, accuracy, verdict distribution):\n");
            for (int g = 0; g < 2; g++) {
                int n = st.confusion[g][0] + st.confusion[g][1] + st.confusion[g][2];
                int correct_cnt = (g == 0) ? st.confusion[g][0]
                                           : st.confusion[g][1] + st.confusion[g][2];
                fprintf(out, "  %-15s n=%3d correct=%3d acc=%.4f  "
                        "[SUPPORTS=%d REFUTES=%d UNKNOWN=%d]\n",
                        g == 0 ? "faithful" : "hallucinated",
                        n, correct_cnt,
                        n ? (double)correct_cnt / n : 0.0,
                        st.confusion[g][0], st.confusion[g][1], st.confusion[g][2]);
            }
        } else {
            fprintf(out, "Per gold label (n, correct, accuracy, verdict distribution):\n");
            for (int g = 0; g < 3; g++) {
                int n = st.confusion[g][0] + st.confusion[g][1] + st.confusion[g][2];
                fprintf(out, "  %-15s n=%3d correct=%3d acc=%.4f  "
                        "[SUPPORTS=%d REFUTES=%d UNKNOWN=%d]\n",
                        GOLD_NAMES[g], n, st.confusion[g][g],
                        n ? (double)st.confusion[g][g] / n : 0.0,
                        st.confusion[g][0], st.confusion[g][1], st.confusion[g][2]);
            }
        }
        fprintf(out, "\nOutpoint findings across claim KBs:\n");
        if (n_op == 0) fprintf(out, "  (none)\n");
        for (int s = 0; s < n_op; s++)
            fprintf(out, "  %-28s findings=%d claims_with=%d\n",
                    op_names[s], op_findings[s], op_claims[s]);

        /* Findings → verdict derivation report (E3.5 scope f slice 2; v2
         * findings-first flow, design §4.7). Every verdict states its
         * basis; the split below makes the honors honest — a verdict that
         * rested on evidence geometry because the claim-side detectors
         * declined is counted as such, never as a findings-decided one. */
        fprintf(out, "\nFindings -> verdict derivation (design doc 4.7):\n");
        fprintf(out, "  verdicts decided by the findings layer: %d of %d\n",
                n_findings_driven, st.n_total);
        fprintf(out, "  verdicts resting on evidence geometry "
                "(claim-side detectors declined): %d\n",
                st.n_total - n_findings_driven);
        fprintf(out, "  basis distribution:\n");
        for (int i = 0; i < N_BASIS; i++) {
            if (basis_n[i] == 0) continue;
            fprintf(out, "    %-24s %d\n", BASIS_NAMES[i], basis_n[i]);
        }
        if (atom_rows > 0) {
            fprintf(out, "  atom matching: %d row(s), %d decline(s) "
                    "(time absent %d, time conflict %d, no sense %d)\n",
                    atom_rows, atom_declines, atom_time_absent,
                    atom_time_conflict, atom_no_sense);
        }
        fprintf(out, "  rule 1 (attested support) demotions: %d\n", n_demoted);
        for (int i = 0; i < n_demoted && i < DEMOTED_CAP; i++)
            fprintf(out, "    DEMOTED %s: SUPPORT -> UNKNOWN "
                    "(support tuple flagged Added Inapplicable Data)\n",
                    demoted_ids[i]);

        /* E2 semantic matching report (v2: bigram-Dice + semantic-synonymy). */
        fprintf(out, "\nE2 semantic fallback (v2):\n");
        fprintf(out, "  tsyn=%.4f objw=%.4f kernel=bigram-Dice+SemSynonymy "
                "TlDB3 D=%d seed=%u\n", e2_tsyn, e2_objw, TL_DIM, TL_SEED);
        if (e2_sem)
            fprintf(out, "  semantic-synonymy: %d terms\n",
                    sem_synonymy_n_terms(e2_sem));
        else
            fprintf(out, "  semantic-synonymy: disabled\n");
        fprintf(out, "  UNKNOWN claims scored: %d  fallback flips: %d\n",
                n_e2, n_e2_flips);
        if (n_e2 > 0) {
            fprintf(out, "  Flips (every flip logged with its similarity):\n");
            int any = 0;
            for (int i = 0; i < n_e2; i++) {
                if (!e2log[i].fired) continue;
                any = 1;
                fprintf(out, "    FLIP %s (gold %s): verdict=%s matched_rel=%s "
                        "sim=%.4f tlq=%.4f score=%.4f mass=%.4f\n",
                        e2log[i].id, e2log[i].gold, e2log[i].verdict,
                        e2log[i].matched_rel,
                        e2log[i].sim, e2log[i].tlq, e2log[i].score,
                        e2log[i].mass);
            }
            if (!any) fprintf(out, "    (none)\n");
            fprintf(out, "  Best candidates on non-firing UNKNOWN claims "
                    "(threshold analysis, KU3):\n");
            for (int i = 0; i < n_e2; i++) {
                if (e2log[i].fired || !e2log[i].valid) continue;
                fprintf(out, "    %s (gold %s): matched_rel=%s "
                        "sim=%.4f tlq=%.4f score=%.4f mass=%.4f\n",
                        e2log[i].id, e2log[i].gold, e2log[i].matched_rel,
                        e2log[i].sim, e2log[i].tlq, e2log[i].score,
                        e2log[i].mass);
            }
        }

        /* E5 source track records (P4): label-free, from the audit's own
         * findings attributed via ProvSrc. Skill 10 track-record factor. */
        fprintf(out, "\nE5 source track records (per claim KB, label-free):\n");
        fprintf(out, "  sources: %d  attributed assertions: %ld  "
                "flagged: %ld (%.1f%%)\n",
                tr_sources, tr_assert_total, tr_flag_total,
                tr_assert_total
                    ? 100.0 * (double)tr_flag_total / (double)tr_assert_total
                    : 0.0);
        fprintf(out, "  sources with >=1 flagged assertion: %d\n",
                tr_sources_flagged);
        {
            int shown = 0;
            fprintf(out, "  flagged (claim, source, flagged/assessed, types)"
                    " [cap 16]:\n");
            for (int i = 0; i < n_tracks && shown < 16; i++) {
                if (tracks[i].n_flag == 0) continue;
                fprintf(out, "    %s %s  %d/%d  %s\n",
                        tracks[i].claim, tracks[i].src,
                        tracks[i].n_flag, tracks[i].n_assert,
                        tracks[i].types);
                shown++;
            }
            if (shown == 0)
                fprintf(out, "    (none — every source's assertions are "
                        "finding-free)\n");
        }

        /* Calibrated confidence (P4, Skill 12): per-verdict tier with the
         * tier x gold calibration table. Gold is EVALUATION data only —
         * the tiers themselves are computed from the KB + findings. */
        fprintf(out, "\nCalibrated confidence (Skill 12):\n");
        fprintf(out, "  rubric: LOW = demoted verdict, Contrary Facts finding, or UNKNOWN\n"
                "          verdict with zero findings (vacuous), or semantic-fallback flip.\n"
                "          MEDIUM = any other evidence-integrity finding (Omitted Data,\n"
                "          Added Inapplicable Data, Wrong Source, Incorrectly Included Datum,\n"
                "          Altered Sequence, Added Time) with no concrete evidence.\n"
                "          HIGH = Falsehood finding (claim found false), attested support\n"
                "          (evidence-backed verdict), or clean structural verdict with zero\n"
                "          findings, >=2 distinct sources, provenance dating present.\n");
        fprintf(out, "  tier      n    correct  acc\n");
        for (int t = 0; t < 3; t++)
            fprintf(out, "  %-6s  %4d  %7d  %.4f\n",
                    TIER_NAMES[t], tier_n[t], tier_correct[t],
                    tier_n[t] ? (double)tier_correct[t] / tier_n[t] : 0.0);
        fprintf(out, "  tier x gold (counts):\n");
        if (binary) {
            for (int t = 0; t < 3; t++)
                fprintf(out, "    %-6s faithful=%d hallucinated=%d\n",
                        TIER_NAMES[t], tier_gold[t][0], tier_gold[t][1]);
        } else {
            for (int t = 0; t < 3; t++)
                fprintf(out, "    %-6s %s=%d %s=%d %s=%d\n",
                        TIER_NAMES[t],
                        GOLD_NAMES[0], tier_gold[t][0],
                        GOLD_NAMES[1], tier_gold[t][1],
                        GOLD_NAMES[2], tier_gold[t][2]);
        }

        /* P5 report: the pluspoint pass — the SAME detectors judged the other
         * way. A datum is judged when its detector's prerequisite structures
         * are present; the pluspoint holds on it when no violation was found.
         * Unjudged data yield NO pluspoint (absence of findings is not a
         * pluspoint), and a pluspoint counts as present only with >= 1 judged
         * datum and ZERO violations. */
        {
            int total_j = 0, total_s = 0, total_v = 0, present = 0;
            int notjudged = 0, t;
            fprintf(out, "\nPluspoints (P5 dual-of-decline):\n");
            for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++) {
                total_j += plp_judged[t];
                total_s += plp_sat[t];
                total_v += plp_vio[t];
                if (plp_judged[t] >= 1 && plp_vio[t] == 0) present++;
                if (plp_judged[t] == 0) notjudged++;
            }
            fprintf(out, "  judged marks: %d over %d claim(s)  satisfied: %d  "
                    "violated: %d  mean per-claim density: %.4f  (dropped: %ld)\n",
                    total_j, plp_claims, total_s, total_v,
                    plp_claims ? plp_density_sum / plp_claims : 0.0,
                    plp_dropped);
            fprintf(out, "  pluspoints present: %d of %d   (judged >= 1 datum, "
                    "0 violations, corpus-level)\n", present,
                    TRUTH_PLUSPOINT_COUNT);
            fprintf(out, "  n  pluspoint                         judged   sat"
                    "   vio  present\n");
            for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++) {
                if (plp_judged[t] == 0) continue;
                fprintf(out, "  %2d %-32s %6d %5d %5d  %s\n", t + 1,
                        truth_pluspoint_names[t], plp_judged[t], plp_sat[t],
                        plp_vio[t], (plp_vio[t] == 0) ? "yes" : "no");
            }
            if (notjudged > 0) {
                fprintf(out, "  not judged (%d) — prerequisite structure absent "
                        "from this corpus, so NO pluspoint is claimed:\n",
                        notjudged);
                for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++)
                    if (plp_judged[t] == 0)
                        fprintf(out, "    - %s\n", truth_pluspoint_names[t]);
            }
            fprintf(out, "  pluspoint density by confidence tier (calibration "
                    "context; the tiers above are UNCHANGED by P5):\n");
            for (t = 0; t < 3; t++)
                fprintf(out, "    %-6s claims=%d  mean density=%.4f\n",
                        TIER_NAMES[t], tier_plp_n[t],
                        tier_plp_n[t] ? tier_plp_density[t] / tier_plp_n[t]
                                      : 0.0);

            /* Phase 3: the corpus aggregates as a machine-readable record —
             * the same numbers the text summary reports, so no consumer has
             * to parse prose (tools/truth_grade_check.py recomputes them from
             * the claim lines and fails if they disagree). */
            if (gr) {
                int g, s2, bb, i2;
                fprintf(gr, "{\"schema\":\"%s\",\"type\":\"summary\","
                        "\"manifest\":", TRUTH_GRADES_SCHEMA);
                jstr(gr, manifest, 0);
                fprintf(gr, ",\"mode\":\"%s\",\"claims\":%d,\"correct\":%d,"
                        "\"accuracy\":%.4f", binary ? "binary" : "three_way",
                        st.n_total, st.n_correct,
                        st.n_total ? (double)st.n_correct / st.n_total : 0.0);
                fprintf(gr, ",\"gold_labels\":[");
                if (binary) {
                    fputs("\"faithful\",\"hallucinated\"", gr);
                } else {
                    for (g = 0; g < 3; g++) {
                        if (g) fputc(',', gr);
                        jstr(gr, GOLD_NAMES[g], 0);
                    }
                }
                fprintf(gr, "],\"per_gold\":[");
                for (g = 0; g < (binary ? 2 : 3); g++) {
                    int gn = st.confusion[g][0] + st.confusion[g][1] +
                             st.confusion[g][2];
                    int gc = binary
                               ? (g == 0 ? st.confusion[g][0]
                                         : st.confusion[g][1] +
                                           st.confusion[g][2])
                               : st.confusion[g][g];
                    if (g) fputc(',', gr);
                    fprintf(gr, "{\"label\":");
                    jstr(gr, binary ? (g == 0 ? "faithful" : "hallucinated")
                                    : GOLD_NAMES[g], 0);
                    fprintf(gr, ",\"n\":%d,\"correct\":%d,\"accuracy\":%.4f,"
                            "\"supports\":%d,\"refutes\":%d,\"unknown\":%d}",
                            gn, gc, gn ? (double)gc / gn : 0.0,
                            st.confusion[g][0], st.confusion[g][1],
                            st.confusion[g][2]);
                }
                fprintf(gr, "],\"outpoints\":[");
                for (s2 = 0; s2 < n_op; s2++) {
                    if (s2) fputc(',', gr);
                    fprintf(gr, "{\"outpoint\":");
                    jstr(gr, op_names[s2], 0);
                    fprintf(gr, ",\"findings\":%d,\"claims_with\":%d}",
                            op_findings[s2], op_claims[s2]);
                }
                fprintf(gr, "],\"derivation\":{\"findings_decided\":%d,"
                        "\"geometry_carried\":%d,\"basis\":{",
                        n_findings_driven, st.n_total - n_findings_driven);
                bb = 0;
                for (i2 = 0; i2 < N_BASIS; i2++) {
                    if (!basis_n[i2]) continue;
                    if (bb++) fputc(',', gr);
                    jstr(gr, BASIS_NAMES[i2], 0);
                    fprintf(gr, ":%d", basis_n[i2]);
                }
                fprintf(gr, "},\"demotions\":[");
                for (i2 = 0; i2 < n_demoted && i2 < DEMOTED_CAP; i2++) {
                    if (i2) fputc(',', gr);
                    jstr(gr, demoted_ids[i2], 0);
                }
                fprintf(gr, "],\"demotion_count\":%d}", n_demoted);
                fprintf(gr, ",\"fallback\":{\"scored\":%d,\"flips\":%d}",
                        n_e2, n_e2_flips);
                fprintf(gr, ",\"tiers\":[");
                for (i2 = 0; i2 < 3; i2++) {
                    if (i2) fputc(',', gr);
                    fprintf(gr, "{\"tier\":");
                    jstr(gr, TIER_NAMES[i2], 0);
                    /* Gold slots follow gold_labels: 2 in binary mode
                     * (faithful/hallucinated), else the 3 FEVER labels —
                     * the text summary prints them the same way. */
                    if (binary)
                        fprintf(gr, ",\"n\":%d,\"correct\":%d,"
                                "\"accuracy\":%.4f,\"gold\":[%d,%d]}",
                                tier_n[i2], tier_correct[i2],
                                tier_n[i2]
                                    ? (double)tier_correct[i2] / tier_n[i2]
                                    : 0.0,
                                tier_gold[i2][0], tier_gold[i2][1]);
                    else
                        fprintf(gr, ",\"n\":%d,\"correct\":%d,"
                                "\"accuracy\":%.4f,\"gold\":[%d,%d,%d]}",
                                tier_n[i2], tier_correct[i2],
                                tier_n[i2]
                                    ? (double)tier_correct[i2] / tier_n[i2]
                                    : 0.0,
                                tier_gold[i2][0], tier_gold[i2][1],
                                tier_gold[i2][2]);
                }
                fprintf(gr, "],\"pluspoints\":{\"judged\":%d,\"satisfied\":%d,"
                        "\"violated\":%d,\"present\":%d,\"not_judged_count\":%d,"
                        "\"density\":%.4f,\"dropped\":%ld,\"table\":[",
                        total_j, total_s, total_v, present, notjudged,
                        plp_claims ? plp_density_sum / plp_claims : 0.0,
                        plp_dropped);
                bb = 0;
                for (t = 0; t < TRUTH_PLUSPOINT_COUNT; t++) {
                    if (bb++) fputc(',', gr);
                    fprintf(gr, "{\"n\":%d,\"name\":", t + 1);
                    jstr(gr, truth_pluspoint_names[t], 0);
                    fprintf(gr, ",\"judged\":%d,\"satisfied\":%d,"
                            "\"violated\":%d,\"present\":%s}",
                            plp_judged[t], plp_sat[t], plp_vio[t],
                            (plp_judged[t] >= 1 && plp_vio[t] == 0)
                                ? "true" : "false");
                }
                fprintf(gr, "]},\"sources\":{\"count\":%d,\"assertions\":%ld,"
                        "\"flagged\":%ld,\"sources_flagged\":%d}}\n",
                        tr_sources, tr_assert_total, tr_flag_total,
                        tr_sources_flagged);
            }
    if (cache_path) {
        if (kb_cache_save_to_disk(&kb_cache, cache_path))
            fprintf(stderr, "kb cache saved to %s (%d entries)\n",
                    cache_path, kb_cache.n);
    }

        }
        if (sf) fclose(sf);
    }
    if (gr) { fclose(gr); gr = NULL; }

    printf("results -> %s\nsummary -> %s\n", results_path, summary_path);
    if (grades_path) printf("grades -> %s\n", grades_path);
    kb_cache_free(&kb_cache);
    if (dbg) { fprintf(dbg, "done\n"); fclose(dbg); }
    if (e2_sem) { sem_synonymy_free(e2_sem); e2_sem = NULL; }
    return 0;
}