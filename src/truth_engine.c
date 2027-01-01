/*
 * truth_engine.c — TruthEngine Layer 2 implementation.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2027-01-01 (Target 3: truth_atom_key)
 *
 * Moved from include/truth_engine.h (the TRUTH_ENGINE_IMPLEMENTATION block).
 * All outpoint detectors, claim-side detectors, provenance-chain detectors,
 * pluspoint layer, and verdict derivation functions live here.
 *
 * Build: compiled once and linked into truth_bench.exe, truth_engine_test.exe,
 * truth_verify.exe.
 *
 * Layer 2 program (design doc �2): includes ONLY tl_lang.h/truth_engine.h
 * + C stdlib. Never holovec.h, NN.h, raylib, slot_arena, holo_bam.
 */

#define TRUTH_ENGINE_IMPLEMENTATION
#include "truth_engine.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#ifdef TRUTH_ENGINE_IMPLEMENTATION

/* ------------------------------------------------------------------ */
/* Helpers                                                              */
/* ------------------------------------------------------------------ */

/* Infer entity class from name prefix: E=person(1), T=time(2), S=source(3). */
static int entity_class(const char *name) {
    if (!name || !name[0]) return 0;
    switch (name[0]) {
    case 'E': return 1;
    case 'T': return 2;
    case 'S': return 3;
    default:  return 0;
    }
}

/* Look up Prov sub-relation: rel(pid, X) -> X in out. Returns 1 if found. */
int prov_val(const TlKB *kb, const char *rel, const char *pid,
                    char *out, size_t cap) {
    size_t n = 0;
    const TlFact **f = NULL;
    if (!kb || !rel || !pid || !out || cap == 0) return 0;
    f = tl_kb_match(kb, rel, NULL, 0, &n);
    if (!f) return 0;
    for (size_t i = 0; i < n; i++) {
        if (f[i] && f[i]->n_args == 2 && f[i]->args[0] &&
            strcmp(f[i]->args[0], pid) == 0) {
            snprintf(out, cap, "%s", f[i]->args[1] ? f[i]->args[1] : "");
            free(f);
            return 1;
        }
    }
    free(f);
    out[0] = '\0';
    return 0;
}

/* Check if Prov sub-relation has a row for pid. Returns 1 if found.
 * For 2-arg sub-relations (ProvSrc/ProvRel/ProvArg1/ProvArg2/ProvTime). */
static int prov_has(const TlKB *kb, const char *rel, const char *pid) {
    char tmp[64];
    return prov_val(kb, rel, pid, tmp, sizeof(tmp));
}

/* Check ProvNeg(pid) — 1-arg fact, handled separately from prov_val. */
static int prov_is_neg(const TlKB *kb, const char *pid) {
    size_t n = 0;
    const TlFact **f = NULL;
    if (!kb || !pid) return 0;
    f = tl_kb_match(kb, "ProvNeg", NULL, 0, &n);
    if (!f) return 0;
    for (size_t i = 0; i < n; i++) {
        if (f[i] && f[i]->n_args >= 1 && f[i]->args[0] &&
            strcmp(f[i]->args[0], pid) == 0) {
            free(f);
            return 1;
        }
    }
    free(f);
    return 0;
}

/* Fetch the value paired with `key` in a binary relation row
 * rel(key, value) (e.g. SourceRank(Sk, Ln)). Returns 1 on match. */
static int pair_val(const TlKB *kb, const char *rel, const char *key,
                    char *out, size_t cap) {
    size_t n = 0;
    const TlFact **f = tl_kb_match(kb, rel, NULL, 0, &n);
    if (!f) return 0;
    for (size_t i = 0; i < n; i++) {
        if (f[i] && f[i]->n_args >= 2 && f[i]->args[0] && f[i]->args[1] &&
            strcmp(f[i]->args[0], key) == 0) {
            snprintf(out, cap, "%s", f[i]->args[1]);
            free(f);
            return 1;
        }
    }
    free(f);
    return 0;
}

/* Parse an authority-level token "L<n>" (1..9) -> n; 0 if not a level token.
 * Convention (E3.5 v2): smaller level = higher authority (L1=official). */
static int level_of(const char *tok) {
    if (!tok || tok[0] != 'L' || tok[1] < '1' || tok[1] > '9' || tok[2] != '\0')
        return 0;
    return tok[1] - '0';
}

/* Declared-schema lookup (E3.5 scope c): is `rel` declared by 1-arg
 * convention facts named `conv` ("SchemaTime" / "SchemaArg2")?
 * The extraction pipeline emits these as DECLARATIONS (natural facts, no
 * Prov rows): a declaration means the extractor demonstrated the relation's
 * full shape at least once, so a record missing that slot is an extraction
 * omission. Declared expectations take precedence over the intra-corpus
 * majority heuristic; a relation with no declaration never gains one from
 * the detector (no invented signal). Returns 1 if declared, 0 otherwise. */
static int rel_declared_1arg(const TlKB *kb, const char *conv, const char *rel) {
    size_t nd = 0;
    const TlFact **f = NULL;
    int found = 0;
    if (!kb || !conv || !rel) return 0;
    f = tl_kb_match(kb, conv, NULL, 0, &nd);
    for (size_t k = 0; f && k < nd; k++) {
        if (f[k] && f[k]->n_args == 1 && f[k]->args[0] &&
            strcmp(f[k]->args[0], rel) == 0) { found = 1; break; }
    }
    free(f);
    return found;
}

/* Declared-class lookup (E3.5 scope c): the EntityClass(id, class)
 * declaration for `id`, copied into buf. Returns 1 if declared, 0 if the
 * id is untyped (an undeclared id never gains a class from the detector —
 * no invented signal). */
static int entity_class_of(const TlKB *kb, const char *id, char *buf, size_t bufsz) {
    size_t nd = 0;
    const TlFact **f = NULL;
    int found = 0;
    if (buf && bufsz) buf[0] = '\0';
    if (!kb || !id) return 0;
    f = tl_kb_match(kb, "EntityClass", NULL, 0, &nd);
    for (size_t k = 0; f && k < nd; k++) {
        if (f[k] && f[k]->n_args == 2 && f[k]->args[0] && f[k]->args[1] &&
            strcmp(f[k]->args[0], id) == 0) {
            snprintf(buf, bufsz, "%s", f[k]->args[1]);
            found = 1;
            break;
        }
    }
    free(f);
    return found;
}

/* Check BeforeC(t1, t2) in KB. Returns 1 if t1 precedes t2. */
static int before_holds(const TlKB *kb, const char *t1, const char *t2) {
    if (!kb || !t1 || !t2) return 0;
    const char *pattern[2] = {t1, t2};
    size_t n = 0;
    const TlFact **f = tl_kb_match(kb, "BeforeC", pattern, 2, &n);
    if (f) free(f);
    return n > 0;
}

/* Add a finding to the output array. Returns new count (may exceed cap).
 *
 * Claim-into-audit-view (E3.5 scope b): the audited claim's content
 * (relation, args, n_args, time, source, negated) is stored alongside the
 * outpoint/location so the finding is self-describing. When the claim
 * content is unknown (e.g., the finding is not tied to a specific claim),
 * pass NULL/empty for relation and the content fields are left blank. */
static int add_finding(TruthFinding *out, int n, int cap,
                       const char *outpoint, const char *location,
                       float confidence,
                       const char *relation,
                       const char *args, int n_args,
                       const char *time,
                       const char *source,
                       int negated) {
    if (n < cap && out) {
        snprintf(out[n].outpoint, sizeof(out[n].outpoint), "%s", outpoint);
        snprintf(out[n].location, sizeof(out[n].location), "%s",
                 location ? location : "");
        out[n].confidence = confidence;
        if (relation)
            snprintf(out[n].relation, sizeof(out[n].relation), "%s", relation);
        else
            out[n].relation[0] = '\0';
        out[n].n_args = 0;
        if (args && n_args > 0) {
            int i;
            int max_args = (n_args < 4) ? n_args : 4;
            /* args is a flat buffer of up to 4 strings of 64 chars each */
            for (i = 0; i < max_args; i++) {
                const char *a = args + i * 64;
                snprintf(out[n].args[i], sizeof(out[n].args[i]), "%s", a);
            }
            out[n].n_args = max_args;
        }
        if (time)
            snprintf(out[n].time, sizeof(out[n].time), "%s", time);
        else
            out[n].time[0] = '\0';
        if (source)
            snprintf(out[n].source, sizeof(out[n].source), "%s", source);
        else
            out[n].source[0] = '\0';
        out[n].negated = negated ? 1 : 0;
    }
    return n + 1;
}

/* Map argument index to Prov field name. Arg0=ProvArg1, Arg1=ProvArg2,
 * Arg2+=ProvTime (temporal argument, not ProvArg3). */
static const char *prov_field_for_arg(size_t a) {
    return (a == 0) ? "ProvArg1" :
           (a == 1) ? "ProvArg2" : "ProvTime";
}

/* Claim-into-audit-view (E3.5 scope b): extract the audited claim's content
 * from its Prov row. Writes relation, args buffer (up to 4 strings of 24
 * chars each, laid out flat), time, source. Sets *n_args and *negated.
 * Returns 1 if the Prov row was found and parsed, 0 otherwise. */
static int claim_content_from_prov(const TlKB *kb, const char *pid,
                                   char *relation, size_t rel_cap,
                                   char *args, size_t args_cap,
                                   int *n_args,
                                   char *time, size_t time_cap,
                                   char *source, size_t src_cap,
                                   int *negated) {
    char a1[64] = "", a2[64] = "", at[64] = "";
    int has_a1, has_a2, has_t;

    if (!kb || !pid || !relation || !args || !n_args || !time || !source ||
        !negated)
        return 0;
    relation[0] = '\0';
    args[0] = '\0';
    *n_args = 0;
    time[0] = '\0';
    source[0] = '\0';
    *negated = 0;

    if (!prov_val(kb, "ProvRel", pid, relation, rel_cap)) return 0;

    has_a1 = prov_val(kb, "ProvArg1", pid, a1, sizeof(a1));
    has_a2 = prov_val(kb, "ProvArg2", pid, a2, sizeof(a2));
    has_t  = prov_val(kb, "ProvTime", pid, at, sizeof(at));

    /* Pack args flat: arg0 at offset 0, arg1 at 64, arg2 at 128, arg3 at 192. */
    if (has_a1 && args_cap >= 64)
        snprintf(args, 64, "%s", a1);
    if (has_a2 && args_cap >= 128)
        snprintf(args + 64, 64, "%s", a2);
    if (has_t && args_cap >= 192)
        snprintf(args + 128, 64, "%s", at);

    *n_args = (has_a1 ? 1 : 0) + (has_a2 ? 1 : 0) + (has_t ? 1 : 0);

    if (has_t) snprintf(time, time_cap, "%s", at);

    /* Source: prov_val writes the raw source id (e.g., "S1"). */
    (void)prov_val(kb, "ProvSrc", pid, source, src_cap);

    *negated = prov_is_neg(kb, pid);

    return 1;
}

/* ------------------------------------------------------------------ */
/* Pluspoint layer (P5) — scope-mark plumbing                           */
/* ------------------------------------------------------------------ */

/* The 14 pluspoint names, index = TruthPluspointId. Kept in the same order
 * as the enum so a report row's name and its id cannot drift apart. */
const char *const truth_pluspoint_names[TRUTH_PLUSPOINT_COUNT] = {
    "Related Facts Known",
    "Adequate Data",
    "Events in Correct Sequence",
    "Time Noted",
    "Data Proven Factual",
    "Correct Relative Importance",
    "Identities Are Identical",
    "Similarities Are Similar",
    "Differences Are Different",
    "Correct Target",
    "Correct Source",
    "Expected Time Period",
    "Applicable Data",
    "Data in Same Classification"
};

/* Ambient scope-mark sink (P5). Default NULL = detectors mark into nothing,
 * so every pre-P5 caller behaves exactly as before. */
static void (*truth_scope_fn)(void *, int, const char *, int) = NULL;
static void *truth_scope_ctx = NULL;

void truth_engine_set_scope_mark(void (*fn)(void *, int, const char *,
                                                   int), void *ctx) {
    truth_scope_fn = fn;
    truth_scope_ctx = ctx;
}

/* Emit one mark. Detectors call this — never the function pointer directly —
 * so the opt-in check lives in exactly one place. A NULL datum is ignored:
 * a mark that cannot name its datum cannot satisfy the per-datum gate
 * invariant ("an outpoint finding => its pluspoint absent on that datum"). */
void truth_scope_mark(int pluspoint, const char *datum, int satisfied) {
    if (!truth_scope_fn) return;
    if (pluspoint < 0 || pluspoint >= TRUTH_PLUSPOINT_COUNT) return;
    if (!datum || !datum[0]) return;
    truth_scope_fn(truth_scope_ctx, pluspoint, datum, satisfied ? 1 : 0);
}

void truth_scope_log_init(TruthScopeLog *log) {
    if (!log) return;
    log->n = 0;
    log->dropped = 0;
}

/* TruthScopeLog as the sink: append one mark. Over-cap marks are COUNTED in
 * `dropped` rather than silently lost — a truncated log would understate
 * violated marks and inflate a pluspoint, so the caller can assert 0. */
void truth_scope_log_mark(void *ctx, int pluspoint, const char *datum,
                                 int satisfied) {
    TruthScopeLog *log = (TruthScopeLog *)ctx;
    if (!log) return;
    if (log->n >= TRUTH_SCOPE_MARKS_CAP) { log->dropped++; return; }
    log->m[log->n].pluspoint = pluspoint;
    snprintf(log->m[log->n].datum, TRUTH_SCOPE_DATUM_CAP, "%s", datum);
    log->m[log->n].satisfied = satisfied ? 1 : 0;
    log->n++;
}

void truth_scope_totals(const TruthScopeLog *log, int *judged,
                               int *satisfied, int *violated) {
    int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT], i;
    for (i = 0; i < TRUTH_PLUSPOINT_COUNT; i++) { j[i] = s[i] = v[i] = 0; }
    if (log) {
        for (i = 0; i < log->n; i++) {
            int p = log->m[i].pluspoint;
            if (p < 0 || p >= TRUTH_PLUSPOINT_COUNT) continue;
            j[p]++;
            if (log->m[i].satisfied) s[p]++; else v[p]++;
        }
    }
    if (judged)    for (i = 0; i < TRUTH_PLUSPOINT_COUNT; i++) judged[i] = j[i];
    if (satisfied) for (i = 0; i < TRUTH_PLUSPOINT_COUNT; i++) satisfied[i] = s[i];
    if (violated)  for (i = 0; i < TRUTH_PLUSPOINT_COUNT; i++) violated[i] = v[i];
}

int truth_scope_judged_count(const TruthScopeLog *log) {
    return log ? log->n : 0;
}

int truth_scope_satisfied_count(const TruthScopeLog *log) {
    int i, k = 0;
    if (!log) return 0;
    for (i = 0; i < log->n; i++) if (log->m[i].satisfied) k++;
    return k;
}

float truth_scope_density(const TruthScopeLog *log) {
    int j = truth_scope_judged_count(log);
    if (j <= 0) return 0.0f;
    return (float)truth_scope_satisfied_count(log) / (float)j;
}

int truth_scope_pluspoints_present(const TruthScopeLog *log) {
    int j[TRUTH_PLUSPOINT_COUNT], v[TRUTH_PLUSPOINT_COUNT], i, k = 0;
    truth_scope_totals(log, j, NULL, v);
    for (i = 0; i < TRUTH_PLUSPOINT_COUNT; i++)
        if (j[i] >= 1 && v[i] == 0) k++;
    return k;
}

/* Is (pluspoint, datum) marked satisfied? 1 yes; 0 if violated OR unjudged
 * (the gate invariant: an outpoint finding on a datum => this returns 0).
 * Precedence: ANY unsatisfied mark on the datum wins — two detectors can
 * judge the same datum into one shared pluspoint (e.g. #4 and #11 both feed
 * "Data Proven Factual"), and a violation makes the pluspoint absent there
 * regardless of what another detector thought. */
int truth_scope_is_satisfied(const TruthScopeLog *log, int pluspoint,
                                    const char *datum) {
    int i, found = 0;
    if (!log || !datum || !datum[0]) return 0;
    for (i = 0; i < log->n; i++) {
        if (log->m[i].pluspoint != pluspoint) continue;
        if (strcmp(log->m[i].datum, datum) != 0) continue;
        if (!log->m[i].satisfied) return 0;   /* violation is decisive */
        found = 1;
    }
    return found;
}

/* ------------------------------------------------------------------ */
/* 1. Omitted Data                                                      */
/* A Prov record missing ProvArg2 where the relation's schema expects it.*/
/* E3.5 scope (c): a DECLARED SchemaArg2(rel) (extraction-pipeline       */
/* convention fact) means the relation takes two arguments — a 1-arg     */
/* record of it is an extraction omission. Declared expectations take    */
/* precedence; relations without a declaration keep the v1 intra-corpus  */
/* majority check. No declaration + no majority -> declines.             */
/* ------------------------------------------------------------------ */
int audit_omitted_data(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    size_t nprov = 0;
    const TlFact **prov = NULL;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    /* Build per-relation schema: does this relation typically have arg2? */
    typedef struct { char rel[64]; int total; int has_arg2; } RS;
    RS schemas[32];
    int nschema = 0;
    int i;

    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "";
        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        int has = prov_has(kb, "ProvArg2", pid);
        int s;
        for (s = 0; s < nschema; s++)
            if (strcmp(schemas[s].rel, rel) == 0) break;
        if (s == nschema) {
            if (nschema >= 32) continue;
            snprintf(schemas[nschema].rel, sizeof(schemas[nschema].rel), "%s", rel);
            schemas[nschema].total = 0;
            schemas[nschema].has_arg2 = 0;
            nschema++;
        }
        schemas[s].total++;
        if (has) schemas[s].has_arg2++;
    }

    /* Flag records where schema expects arg2 but record lacks it. */
    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "";
        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        int has = prov_has(kb, "ProvArg2", pid);
        int s;
        for (s = 0; s < nschema; s++)
            if (strcmp(schemas[s].rel, rel) == 0) break;
        if (s == nschema) continue;
        /* Expect arg2 if DECLARED (SchemaArg2) or, undeclared, if a
         * majority of records have it (v1 intra-corpus consistency). */
        /* P5: a record is JUDGED only when its relation has an arg2
         * expectation (a declared convention or an intra-corpus majority).
         * With no expectation the detector DECLINES for this record — not
         * judged, NO mark (the honest-decline branch yields no pluspoint). */
        int expects_arg2 = rel_declared_1arg(kb, "SchemaArg2", rel) ||
                           schemas[s].has_arg2 > schemas[s].total / 2;
        if (!expects_arg2) continue;
        if (!has) {
            char loc[128];
            char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
            int c_nargs = 0, c_neg = 0;
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time), c_src, sizeof(c_src),
                                   &c_neg);
            snprintf(loc, sizeof(loc), "%s (ProvArg2 missing)", pid);
            *n = add_finding(out, *n, cap, "Omitted Data", loc, 1.0f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            truth_scope_mark(PLP_RELATED_FACTS_KNOWN, pid, 0);
        } else {
            truth_scope_mark(PLP_RELATED_FACTS_KNOWN, pid, 1);
        }
    }

    free(prov);
    return 1;
}

/* ------------------------------------------------------------------ */
/* 3. Dropped Time                                                      */
/* A Prov record missing ProvTime where the relation's schema expects it.*/
/* E3.5 scope (c): a DECLARED SchemaTime(rel) (extraction-pipeline       */
/* convention fact) means the relation's assertions must carry a time —  */
/* a record without ProvTime is an extraction omission. Declared         */
/* expectations take precedence; relations without a declaration keep    */
/* the v1 intra-corpus majority check.                                   */
/* ------------------------------------------------------------------ */
int audit_dropped_time(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    size_t nprov = 0;
    const TlFact **prov = NULL;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    typedef struct { char rel[64]; int total; int has_time; } RS;
    RS schemas[32];
    int nschema = 0;
    int i;

    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "";
        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        int has = prov_has(kb, "ProvTime", pid);
        int s;
        for (s = 0; s < nschema; s++)
            if (strcmp(schemas[s].rel, rel) == 0) break;
        if (s == nschema) {
            if (nschema >= 32) continue;
            snprintf(schemas[nschema].rel, sizeof(schemas[nschema].rel), "%s", rel);
            schemas[nschema].total = 0;
            schemas[nschema].has_time = 0;
            nschema++;
        }
        schemas[s].total++;
        if (has) schemas[s].has_time++;
    }

    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "";
        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        int has = prov_has(kb, "ProvTime", pid);
        int s;
        for (s = 0; s < nschema; s++)
            if (strcmp(schemas[s].rel, rel) == 0) break;
        if (s == nschema) continue;
        /* Expect time if DECLARED (SchemaTime) or, undeclared, if a
         * majority of records have it (v1 intra-corpus consistency). */
        /* P5: judged only when the relation HAS a time expectation — with no
         * expectation the detector declines for this record: no mark. */
        int expects_time = rel_declared_1arg(kb, "SchemaTime", rel) ||
                           schemas[s].has_time > schemas[s].total / 2;
        if (!expects_time) continue;
        if (!has) {
            char loc[128];
            char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
            int c_nargs = 0, c_neg = 0;
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time), c_src, sizeof(c_src),
                                   &c_neg);
            snprintf(loc, sizeof(loc), "%s (ProvTime missing)", pid);
            *n = add_finding(out, *n, cap, "Dropped Time", loc, 1.0f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            truth_scope_mark(PLP_TIME_NOTED, pid, 0);
        } else {
            truth_scope_mark(PLP_TIME_NOTED, pid, 1);
        }
    }

    free(prov);
    return 1;
}

/* ------------------------------------------------------------------ */
/* 12. Added Time (P3, Sep 15, 2026; design doc §4.5)                   */
/* NOT the reverse of Dropped Time (user correction, Aug 28): Added     */
/* Time is a DURATION or FEASIBILITY violation — an event that takes    */
/* impossibly long or impossibly short, or ends before it begins. Canon */
/* (DS 29; skills/11 Procedure C): "something taking longer than it     */
/* possibly could"; also compression ("events that took weeks described */
/* as happening in days").                                              */
/*                                                                      */
/* WHAT IT MEASURES (the story — root AGENTS.md standing rule): the     */
/* corpus asserts an event window [ProvTime(Pn) = start, ProvEnd(Pn) =  */
/* end] — ProvEnd is a new OPTIONAL provenance convention row; records  */
/* without it are instant assertions the check declines on. The span is */
/* measured in TIMELINE STEPS (longest-path distance along the Before   */
/* chain — the same timeline the Altered Sequence pass 1 consumes) and  */
/* compared against a feasible window for the relation's event class:   */
/*   1. DECLARED: ExpectedWindow(rel, min, max) — convention facts      */
/*      (declarations, no Prov rows required) carrying the pipeline's   */
/*      own feasibility knowledge for that event class; bounds are      */
/*      declared as "W<n>" tokens (W1 = 1 step) because bare numerals   */
/*      are not valid fact arguments in this TL dialect;                */
/*   2. UNDECLARED: the corpus's own observed spans for the relation —  */
/*      the median with a looseness tolerance of [med/2, 2*med]         */
/*      ("about an hour": far outside the typical band = the outpoint). */
/*      Needs >= 3 observed spans for a stable median;                  */
/*   3. NONE: the record is skipped — missing feasibility knowledge is  */
/*      a corpus gap, not a signal (honest-decline contract).           */
/* A NEGATIVE span (ProvEnd before ProvTime) is structurally impossible */
/* and fires regardless of any window — no conventions needed.          */
/*                                                                      */
/* The same-moment form ("two events at the same moment involving the   */
/* same person who could not have experienced both") needs a            */
/* single-valued/exclusive-relation declaration to avoid inventing a    */
/* signal for multi-valued relations (LikesAt legitimately holds many)  */
/* — deferred to the P4 convention-emission program (eval doc P3).      */
/* ------------------------------------------------------------------ */

#define TL_TL_CAP 256   /* timeline nodes / spans cap */

typedef struct {
    char id[TL_TL_CAP][64];
    long depth[TL_TL_CAP];
    int  n;
    int  ok;   /* 1 = longest-path converged over the Before edges */
} TimeLine;

static int tl_id_index(const TimeLine *tl, const char *tid) {
    int i;
    for (i = 0; i < tl->n; i++)
        if (strcmp(tl->id[i], tid) == 0) return i;
    return -1;
}

static int tl_id_add(TimeLine *tl, const char *tid) {
    int i = tl_id_index(tl, tid);
    if (i >= 0) return i;
    if (tl->n >= TL_TL_CAP) return -1;
    snprintf(tl->id[tl->n], sizeof(tl->id[0]), "%s", tid);
    tl->depth[tl->n] = 0;
    return tl->n++;
}

/* Ordinal of a T-id = longest-path depth along the Before chain (the
 * corpus generator and the date miner both emit Before as consecutive
 * links, so depth = chain position). Unknown id -> -1 (decline). */
static long timeline_ordinal(const TimeLine *tl, const char *tid) {
    int i = tl_id_index(tl, tid);
    return (i >= 0) ? tl->depth[i] : -1L;
}

static void timeline_build(const TlKB *kb, TimeLine *tl) {
    size_t n = 0;
    const TlFact **f = NULL;
    int eu[TL_TL_CAP], ev[TL_TL_CAP];
    int ne = 0, pass, changed, limit;
    size_t i;

    tl->n = 0;
    tl->ok = 0;
    if (!kb) return;

    f = tl_kb_match(kb, "Before", NULL, 0, &n);
    if (!f) return;
    for (i = 0; i < n && ne < TL_TL_CAP; i++) {
        int u, v;
        if (!f[i] || f[i]->n_args < 2 || !f[i]->args[0] || !f[i]->args[1])
            continue;
        u = tl_id_add(tl, f[i]->args[0]);
        v = tl_id_add(tl, f[i]->args[1]);
        if (u < 0 || v < 0) continue;
        eu[ne] = u;
        ev[ne] = v;
        ne++;
    }
    free(f);

    /* Longest-path relaxation (all edges +1: no negative cycles; a cycle
     * would keep growing depth forever — capped at n+1 passes). */
    limit = tl->n + 1;
    changed = 0;
    for (pass = 0; pass < limit; pass++) {
        int e;
        changed = 0;
        for (e = 0; e < ne; e++) {
            if (tl->depth[eu[e]] + 1 > tl->depth[ev[e]]) {
                tl->depth[ev[e]] = tl->depth[eu[e]] + 1;
                changed = 1;
            }
        }
        if (!changed) break;
    }
    tl->ok = changed ? 0 : 1;
}

/* Window-bound token parse: ExpectedWindow bounds are declared as
 * identifier tokens with a trailing integer ("W1", "W2") because this TL
 * dialect parses only identifiers as fact arguments (a bare `1` is a
 * tokenizer error — found by the added_time bench scene, Sep 15, 2026).
 * Pure-digit tokens still parse for forward compatibility. */
static long tok_window_int(const char *tok, int *ok) {
    const char *p = tok;
    char *e;
    long v;
    while (*p && (*p < '0' || *p > '9')) p++;
    if (!*p) { *ok = 0; return 0; }
    v = strtol(p, &e, 10);
    *ok = (*e == '\0');
    return v;
}

int audit_added_time(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    typedef struct { char rel[64]; long span; char pid[64]; } Span;
    typedef struct { char rel[64]; int lo, hi; } Window;
    Span spans[TL_TL_CAP];
    Window wins[TL_TL_CAP];
    int nspans = 0, nwins = 0;
    size_t nprov = 0;
    const TlFact **prov = NULL;
    TimeLine tl;
    int i, j, k;

    if (!kb || !n) return 0;

    timeline_build(kb, &tl);
    if (!tl.ok) return 1;   /* cyclic timeline: ordering undefined -> decline */

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    /* Pass 1: collect spans (only records carrying BOTH start and end). */
    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "", t0[64] = "", t1[64] = "";
        long s0, s1;
        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        if (!prov_val(kb, "ProvTime", pid, t0, sizeof(t0))) continue;
        if (!prov_val(kb, "ProvEnd", pid, t1, sizeof(t1))) continue;
        s0 = timeline_ordinal(&tl, t0);
        s1 = timeline_ordinal(&tl, t1);
        if (s0 < 0 || s1 < 0) continue;   /* unorderable time ids: decline record */
        if (nspans >= TL_TL_CAP) continue;
        snprintf(spans[nspans].rel, sizeof(spans[nspans].rel), "%s", rel);
        spans[nspans].span = s1 - s0;
        snprintf(spans[nspans].pid, sizeof(spans[nspans].pid), "%s", pid);
        nspans++;
    }

    /* Pass 2: one window per relation — declared first, else corpus median. */
    for (i = 0; i < nspans; i++) {
        char mn[64] = "", mx[64] = "";
        int lo = 0, hi = 0, declared = 0, have = 0;
        for (j = 0; j < nwins; j++)
            if (strcmp(wins[j].rel, spans[i].rel) == 0) break;
        if (j < nwins) continue;   /* window already resolved for this rel */

        /* DECLARED: ExpectedWindow(rel, min, max). */
        {
            size_t ne = 0;
            const TlFact **ef = tl_kb_match(kb, "ExpectedWindow", NULL, 0, &ne);
            if (ef) {
                for (k = 0; k < (int)ne; k++) {
                    if (ef[k] && ef[k]->n_args == 3 && ef[k]->args[0] &&
                        strcmp(ef[k]->args[0], spans[i].rel) == 0 &&
                        ef[k]->args[1] && ef[k]->args[2]) {
                        snprintf(mn, sizeof(mn), "%s", ef[k]->args[1]);
                        snprintf(mx, sizeof(mx), "%s", ef[k]->args[2]);
                        declared = 1;
                        break;
                    }
                }
                free(ef);
            }
        }
        if (declared) {
            int ok1, ok2;
            long a = tok_window_int(mn, &ok1);
            long b = tok_window_int(mx, &ok2);
            if (ok1 && ok2) {
                lo = (int)a;
                hi = (int)b;
                have = 1;
            }
        }
        if (!have) {
            /* UNDECLARED: the corpus's own spans for this relation. */
            long vals[TL_TL_CAP];
            int nv = 0;
            for (k = 0; k < nspans; k++)
                if (strcmp(spans[k].rel, spans[i].rel) == 0 && spans[k].span >= 0)
                    vals[nv++] = spans[k].span;
            if (nv < 3) continue;   /* no stable median: honest decline */
            for (j = 0; j < nv - 1; j++)
                for (k = j + 1; k < nv; k++)
                    if (vals[k] < vals[j]) {
                        long tv = vals[j]; vals[j] = vals[k]; vals[k] = tv;
                    }
            {
                long med = (nv % 2) ? vals[nv / 2]
                                    : (vals[nv / 2 - 1] + vals[nv / 2]) / 2;
                if (med < 1) med = 1;
                lo = (int)(med / 2);
                hi = (int)(med * 2);
            }
            have = 1;
        }
        snprintf(wins[nwins].rel, sizeof(wins[nwins].rel), "%s", spans[i].rel);
        wins[nwins].lo = lo;
        wins[nwins].hi = hi;
        nwins++;
    }

    /* Pass 3: fire on violations. */
    for (i = 0; i < nspans; i++) {
        const Window *w = NULL;
        char loc[160];
        char c_rel[64] = "", c_args[4 * 64] = "", c_time[64] = "", c_src[64] = "";
        int c_nargs = 0, c_neg = 0;
        for (j = 0; j < nwins; j++)
            if (strcmp(wins[j].rel, spans[i].rel) == 0) { w = &wins[j]; break; }

        claim_content_from_prov(kb, spans[i].pid, c_rel, sizeof(c_rel),
                                c_args, sizeof(c_args), &c_nargs,
                                c_time, sizeof(c_time), c_src, sizeof(c_src),
                                &c_neg);

        if (spans[i].span < 0) {
            /* Structurally impossible — needs no feasibility knowledge. */
            snprintf(loc, sizeof(loc),
                     "%s (ends before it starts: span %ld steps)",
                     spans[i].pid, spans[i].span);
            *n = add_finding(out, *n, cap, "Added Time", loc, 1.0f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            truth_scope_mark(PLP_EXPECTED_TIME_PERIOD, spans[i].pid, 0);
            continue;
        }
        if (!w) continue;   /* no window: honest decline for this record */
        if (spans[i].span < w->lo || spans[i].span > w->hi) {
            snprintf(loc, sizeof(loc),
                     "%s (span %ld steps outside feasible window [%d, %d])",
                     spans[i].pid, spans[i].span, w->lo, w->hi);
            *n = add_finding(out, *n, cap, "Added Time", loc, 1.0f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            truth_scope_mark(PLP_EXPECTED_TIME_PERIOD, spans[i].pid, 0);
        } else {
            /* In scope AND within the feasible window: the pluspoint. */
            truth_scope_mark(PLP_EXPECTED_TIME_PERIOD, spans[i].pid, 1);
        }
    }

    free(prov);
    return 1;
}

/* ------------------------------------------------------------------ */
/* 2. Altered Sequence                                                  */
/* Pass 1 (synthetic bench): ParentAt chain ordering violation —        */
/* ParentAt(A,B,T1) + ParentAt(B,C,T2) requires BeforeC(T1,T2).         */
/* Pass 2 (E3.5 scope c part 2): INGESTED ordering rules vs the         */
/* evidence's own dating — a Before(a, b) between ENTITY-class ids      */
/* contradicted by every timed provenance record mentioning them.       */
/* ------------------------------------------------------------------ */
int audit_altered_sequence(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    size_t npa = 0;
    const TlFact **pa = NULL;
    if (!kb || !n) return 0;

    pa = tl_kb_match(kb, "ParentAt", NULL, 0, &npa);
    if (pa) {

    /* For each pair (p1, p2) where p1.arg1 == p2.arg0 (consecutive in chain),
     * check that p1.time precedes p2.time. */
    for (size_t i = 0; i < npa; i++) {
        if (!pa[i] || pa[i]->n_args < 3 || !pa[i]->args[1]) continue;
        for (size_t j = 0; j < npa; j++) {
            if (i == j || !pa[j] || pa[j]->n_args < 3) continue;
            if (!pa[j]->args[0]) continue;
            /* p1 = ParentAt(X, Y, T1), p2 = ParentAt(Y, Z, T2) */
            if (strcmp(pa[i]->args[1], pa[j]->args[0]) != 0) continue;
            const char *t1 = pa[i]->args[2];
            const char *t2 = pa[j]->args[2];
            if (!t1 || !t2) continue;
            if (!before_holds(kb, t1, t2)) {
                /* Find the Prov record for p2 (the one with inverted time). */
                size_t nprov = 0;
                const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
                for (size_t k = 0; prov && k < nprov; k++) {
                    if (!prov[k] || prov[k]->n_args < 1) continue;
                    char spid[64];
                    snprintf(spid, sizeof(spid), "%s", prov[k]->args[0]);
                    if (prov_is_neg(kb, spid)) continue;
                    char a1[64];
                    if (!prov_val(kb, "ProvRel", spid, a1, sizeof(a1))) continue;
                    if (strcmp(a1, "ParentAt") != 0) continue;
                    char pa1[64], pa2[64], pt[64];
                    prov_val(kb, "ProvArg1", spid, pa1, sizeof(pa1));
                    prov_val(kb, "ProvArg2", spid, pa2, sizeof(pa2));
                    prov_val(kb, "ProvTime", spid, pt, sizeof(pt));
                    if (strcmp(pa1, pa[j]->args[0]) == 0 &&
                        strcmp(pa2, pa[j]->args[1]) == 0 &&
                        strcmp(pt, t2) == 0) {
                        char loc[128];
                        char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
                        int c_nargs = 0, c_neg = 0;
                        claim_content_from_prov(kb, spid, c_rel, sizeof(c_rel),
                                               c_args, sizeof(c_args), &c_nargs,
                                               c_time, sizeof(c_time), c_src, sizeof(c_src),
                                               &c_neg);
                        snprintf(loc, sizeof(loc), "%s (time %s after %s)",
                                 spid, t2, t1);
                        *n = add_finding(out, *n, cap, "Altered Sequence",
                                         loc, 0.9f,
                                         c_rel, c_args, c_nargs, c_time, c_src, c_neg);
                        truth_scope_mark(PLP_EVENTS_IN_CORRECT_SEQUENCE,
                                         spid, 0);
                        break;
                    }
                }
                if (prov) free(prov);
            } else {
                /* P5: the chain edge's two events ARE ordered consistently —
                 * "Events in Correct Sequence" holds for this judged pair.
                 * Datum = the ordering pair itself; a record-level datum
                 * exists only when the check fails (branch above). */
                char seqd[TRUTH_SCOPE_DATUM_CAP];
                snprintf(seqd, sizeof(seqd), "%s>%s", t1, t2);
                truth_scope_mark(PLP_EVENTS_IN_CORRECT_SEQUENCE, seqd, 1);
            }
        }
    }
    free(pa);
    }

    /* Pass 2 (E3.5 scope c part 2 — audit §5.3): INGESTED ordering rules
     * vs the evidence's own dating. A Before(a, b) fact between two
     * ENTITY-class ids (extracted sequencing, e.g. from the D4 template's
     * ORDERING section) asserts a precedes b. If EVERY timed provenance
     * record mentioning a is dated AFTER every timed record mentioning b
     * (BeforeC(Tb, Ta) for all pairs), the dating contradicts the ingested
     * sequence — the story: two ordering sources (the extracted rule and
     * the evidence's dates) disagree. Declines when either side has no
     * timed records, when ANY pair's dating agrees with the rule, or when
     * a pair is unordered (unknown — not a finding). Timeline Before facts
     * (time-id pairs) are not sequencing RULES and are skipped via the
     * EntityClass check. */
    {
        size_t nbf = 0;
        const TlFact **bf = tl_kb_match(kb, "Before", NULL, 0, &nbf);
        size_t nprov = 0;
        const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
        size_t bi;
        for (bi = 0; bf && bi < nbf; bi++) {
            char ca[64], cb[64];
            const char *ea, *eb;
            char pa_id[32][64], pa_t[32][64], pb_id[32][64], pb_t[32][64];
            int na = 0, nb = 0;
            int agree = 0, contra = 0;
            int cia = -1, cib = -1;
            int ia, ib, k;
            char seqd[TRUTH_SCOPE_DATUM_CAP];
            if (!bf[bi] || bf[bi]->n_args != 2 ||
                !bf[bi]->args[0] || !bf[bi]->args[1]) continue;
            ea = bf[bi]->args[0];
            eb = bf[bi]->args[1];
            /* Skip only the TIMELINE's Before(T00, T01) facts (ids classed
             * time/source). The old `!= "entity"` test also excluded every
             * entity carrying a DECLARED class (Person/Org/Place/Document/
             * ...) — a C2-classes x C3-ordering corpus silently skipped all
             * of its rules: zero marks, pluspoint #3 unjudged (found on the
             * first real-world corpus, Sep 30, 2026). */
            if (!entity_class_of(kb, ea, ca, sizeof(ca))) continue;
            if (strcmp(ca, "time") == 0 || strcmp(ca, "source") == 0) continue;
            if (!entity_class_of(kb, eb, cb, sizeof(cb))) continue;
            if (strcmp(cb, "time") == 0 || strcmp(cb, "source") == 0) continue;
            if (!prov) break;
            for (k = 0; k < (int)nprov; k++) {
                char pid[64], t[64], a1[64], a2[64];
                if (!prov[k] || prov[k]->n_args < 1) continue;
                snprintf(pid, sizeof(pid), "%s", prov[k]->args[0]);
                if (!prov_val(kb, "ProvTime", pid, t, sizeof(t))) continue;
                if (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1))) continue;
                /* 1-arg records legitimately have no ProvArg2 — treat as
                 * empty rather than skipping the record's dating. */
                if (!prov_val(kb, "ProvArg2", pid, a2, sizeof(a2))) a2[0] = '\0';
                if (na < 32 && (strcmp(a1, ea) == 0 || strcmp(a2, ea) == 0)) {
                    snprintf(pa_id[na], sizeof(pa_id[na]), "%s", pid);
                    snprintf(pa_t[na], sizeof(pa_t[na]), "%s", t);
                    na++;
                }
                if (nb < 32 && (strcmp(a1, eb) == 0 || strcmp(a2, eb) == 0)) {
                    snprintf(pb_id[nb], sizeof(pb_id[nb]), "%s", pid);
                    snprintf(pb_t[nb], sizeof(pb_t[nb]), "%s", t);
                    nb++;
                }
            }
            if (na == 0 || nb == 0) continue; /* no derived ordering — decline */
            for (ia = 0; ia < na && !agree; ia++) {
                for (ib = 0; ib < nb; ib++) {
                    if (before_holds(kb, pa_t[ia], pb_t[ib])) {
                        agree = 1; /* consistent dating exists — not a finding */
                        break;
                    }
                    if (before_holds(kb, pb_t[ib], pa_t[ia]) && !contra) {
                        contra = 1;
                        cia = ia;
                        cib = ib;
                    }
                }
            }
            if (!agree && contra) {
                char loc[160];
                char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
                int c_nargs = 0, c_neg = 0;
                claim_content_from_prov(kb, pa_id[cia], c_rel, sizeof(c_rel),
                                        c_args, sizeof(c_args), &c_nargs,
                                        c_time, sizeof(c_time), c_src,
                                        sizeof(c_src), &c_neg);
                snprintf(loc, sizeof(loc),
                         "Before(%s, %s) vs dating: %s (time %s) after %s (time %s)",
                         ea, eb, pa_id[cia], pa_t[cia], pb_id[cib], pb_t[cib]);
                *n = add_finding(out, *n, cap, "Altered Sequence", loc, 0.9f,
                                 c_rel, c_args, c_nargs, c_time, c_src, c_neg);
                /* P5: the ingested rule is in scope and the dating contradicts
                 * it — mark the rule AND the record carrying the flag. */
                snprintf(seqd, sizeof(seqd), "Before(%s,%s)", ea, eb);
                truth_scope_mark(PLP_EVENTS_IN_CORRECT_SEQUENCE, seqd, 0);
                truth_scope_mark(PLP_EVENTS_IN_CORRECT_SEQUENCE, pa_id[cia], 0);
            } else if (agree) {
                /* At least one pair's dating agrees with the rule: the rule
                 * was judged and its sequence holds. (Neither agree nor
                 * contra = every pair unordered = unknown → no mark, per the
                 * documented decline.) */
                snprintf(seqd, sizeof(seqd), "Before(%s,%s)", ea, eb);
                truth_scope_mark(PLP_EVENTS_IN_CORRECT_SEQUENCE, seqd, 1);
            }
        }
        if (bf) free(bf);
        if (prov) free(prov);
    }

    return 1;
}

/* ------------------------------------------------------------------ */
/* 11. Contrary Facts — (P, !P) coexistence                            */
/* ------------------------------------------------------------------ */
int audit_contrary_facts(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    TlContradiction cons[64];
    size_t ncon = 0;
    if (!kb || !n) return 0;

    ncon = tl_kb_contradictions(kb, cons, 64);
    for (size_t i = 0; i < ncon; i++) {
        /* Link the contradiction to the Prov row with ProvNeg. */
        char loc[128];
        char pid[64] = "";
        /* Find the Prov record: ProvRel=rel, ProvArg match, ProvNeg present. */
        size_t nprov = 0;
        const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
        for (size_t k = 0; prov && k < nprov; k++) {
            if (!prov[k] || prov[k]->n_args < 1) continue;
            char spid[64];
            snprintf(spid, sizeof(spid), "%s", prov[k]->args[0]);
            if (!prov_is_neg(kb, spid)) continue;
            char rel[64];
            if (!prov_val(kb, "ProvRel", spid, rel, sizeof(rel))) continue;
            if (strcmp(rel, cons[i].rel) != 0) continue;
            int match = 1;
            for (size_t a = 0; a < cons[i].n_args; a++) {
                char aval[64];
                if (!prov_val(kb, prov_field_for_arg(a), spid, aval, sizeof(aval)) ||
                    strcmp(aval, cons[i].args[a]) != 0) {
                    match = 0;
                    break;
                }
            }
            if (match) { snprintf(pid, sizeof(pid), "%s", spid); break; }
        }
        if (prov) free(prov);
        /* Honest-decline gate (Sep 14, 2026, P2/OC-005): a contradiction whose
         * negated side has NO ProvNeg-recorded witness is NOT two contrary
         * STATEMENTS — the negation is rule-derived world knowledge (e.g. a
         * single-valued-attribute exclusion), not a sourced position. The
         * canon needs "two statements made on one subject"; with one side
         * derived there is nothing to set the two sides against each other,
         * so this detector DECLINES (no finding). The Falsehood detector
         * still flags the sourced positive against the derivation. */
        if (pid[0] == '\0') continue;
        snprintf(loc, sizeof(loc), "%s %s(", pid, cons[i].rel);
        size_t pos = strlen(loc);
        for (size_t a = 0; a < cons[i].n_args && pos < sizeof(loc) - 4; a++) {
            if (a > 0) pos += snprintf(loc + pos, sizeof(loc) - pos, ", ");
            pos += snprintf(loc + pos, sizeof(loc) - pos, "%s", cons[i].args[a]);
        }
        if (pos < sizeof(loc) - 2) snprintf(loc + pos, sizeof(loc) - pos, ")");
        {
            char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
            int c_nargs = 0, c_neg = 0;
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time), c_src, sizeof(c_src),
                                   &c_neg);
            *n = add_finding(out, *n, cap, "Contrary Facts", loc, 1.0f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            /* P5: the negated witness's datum is judged and violated — two
             * live statements conflict, so "Data Proven Factual" is ABSENT
             * on it (the canon pairs #11 with the same pluspoint as #4).
             * Note the converse is NOT a pluspoint here: a coexistence-free
             * corpus is not a positive datum-level judgment by THIS check,
             * so this detector only ever emits violated marks. */
            truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, pid, 0);
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* 10. Wrong Source — assertion cited from a source WITHOUT STANDING   */
/* for that datum (skills/01 #10, DS 20/29).                           */
/* ------------------------------------------------------------------ */
/* Canonical meaning: information, orders, gifts, or materiel taken from */
/* a source that has no standing for THAT datum or purpose — an         */
/* authority/qualification mismatch relative to the datum (a sergeant's  */
/* order countermanding a lieutenant's; a president citing Soviet         */
/* leaders to American voters). It is NOT "whoever said something        */
/* contradictory" — that is DS #11's prime-suspect heuristic (a weaker,  */
/* separate signal; Contrary Facts may name the suspect source there).   */
/*                                                                       */
/* v2 (Sep 2, 2026, E3.5 scope a) — standing model, replaces the v1      */
/* contradiction-participation rule (which mislabeled DS #11 as DS #10    */
/* and NEVER detected a genuine wrong source: bench recall 0.000 on its   */
/* own injection type; every finding it emitted was a (P,!P)-coexistence  */
/* byproduct, on FEVER an artifact of our own E3-mined ProvNeg rows).     */
/*                                                                       */
/* Standing is data, declared per corpus by two extraction-level          */
/* conventions (ours to emit; audit v2 §3.2, §5):                         */
/*   SourceRank(S, Ln)     — authority of source S, L1 highest.          */
/*   RelReq(rel, Lm)       — asserting rel requires a source of level <= Lm. */
/* Detection = an asserted fact (via its Prov row) cited from a source    */
/* whose authority level EXCEEDS the relation's requirement. The          */
/* CONTRADICTION plays no role: DS #10 stands alone (the president cites  */
/* the Soviets whether or not anyone else opines). When either convention */
/* is absent for the datum the detector DECLINES (no finding) — naming a   */
/* wrong source requires standing evidence, and missing conventions are   */
/* an extraction gap, not a finding (on FEVER/HalluMix today this makes   */
/* Wrong Source "not yet producible", the honest state).                  */
/* ------------------------------------------------------------------ */
/* ---- Named-tier order (design §12.3 path 2; memo §4 path 3) ------------
 * A level token is a scalar rank "L<n>" (level_of — smaller = higher
 * authority) OR a named tier. Named tiers are ordered by DECLARED
 * TierAbove(a, b) facts (a outranks b), order taken by TRANSITIVITY, with an
 * implicit scalar chain L1 > L2 > ... > L9 so a tier stacked above L1
 * dominates every scalar. This is unbounded and open-ended (the Qs frame,
 * design §12.4: "it does not say there is no higher point") — inserting
 * above the current top adds a name + one edge, never renumbers. Two scalars
 * compare numerically (byte-identical to the pre-tier engine); a pair with
 * no path either way is INCOMPARABLE and its caller declines (an undefined
 * order is a corpus gap, not a signal). */
#define TIER_LT (-1)   /* a is strictly below b (weaker authority)            */
#define TIER_EQ  0     /* a and b are the same tier                          */
#define TIER_GT  1     /* a is strictly above b (stronger authority)         */
#define TIER_NA  2     /* incomparable / malformed — caller must decline     */

/* Is token `x` strictly above token `y` in the declared tier order? BFS from
 * x over explicit TierAbove(x, *) edges plus the implicit scalar descent
 * (L<n> is above L<n+1>). Returns 1 if y is reachable, else 0. */
static int tier_above(const TlKB *kb, const char *x, const char *y) {
    if (!kb || !x || !y) return 0;
    if (strcmp(x, y) == 0) return 0;
    size_t ne = 0;
    const TlFact **edges = tl_kb_match(kb, "TierAbove", NULL, 0, &ne);
    enum { TCAP = 64 };
    char queue[TCAP][64], seen[TCAP][64];
    int qh = 0, qt = 0, ns = 0;
    snprintf(queue[qt++], sizeof(queue[0]), "%s", x);
    while (qh < qt) {
        const char *cur = queue[qh++];
        if (strcmp(cur, y) == 0) { if (edges) free(edges); return 1; }
        int seen_cur = 0;
        for (int s = 0; s < ns; s++)
            if (strcmp(seen[s], cur) == 0) { seen_cur = 1; break; }
        if (seen_cur) continue;
        if (ns < TCAP) snprintf(seen[ns++], sizeof(seen[0]), "%s", cur);
        /* explicit TierAbove(cur, nb) */
        for (size_t i = 0; i < ne; i++) {
            if (!edges[i] || edges[i]->n_args < 2) continue;
            if (strcmp(edges[i]->args[0], cur) != 0) continue;
            const char *nb = edges[i]->args[1];
            int already = 0;
            for (int s = 0; s < ns; s++)
                if (strcmp(seen[s], nb) == 0) { already = 1; break; }
            if (!already && qt < TCAP) snprintf(queue[qt++], sizeof(queue[0]), "%s", nb);
        }
        /* implicit scalar descent: cur == L<n> is above L<n+1> */
        int lv = level_of(cur);
        if (lv > 0 && lv < 9) {
            char nb[64];
            snprintf(nb, sizeof(nb), "L%d", lv + 1);
            int already = 0;
            for (int s = 0; s < ns; s++)
                if (strcmp(seen[s], nb) == 0) { already = 1; break; }
            if (!already && qt < TCAP) snprintf(queue[qt++], sizeof(queue[0]), "%s", nb);
        }
    }
    if (edges) free(edges);
    return 0;
}

/* Compare two level tokens in the declared tier order (see tier_above). Two
 * scalars compare numerically (level_of — unchanged); otherwise order is by
 * tier reachability. Returns TIER_LT / TIER_EQ / TIER_GT, or TIER_NA when the
 * pair is incomparable or either token is malformed. */
static int tier_cmp(const TlKB *kb, const char *a, const char *b) {
    if (!a || !b) return TIER_NA;
    int la = level_of(a), lb = level_of(b);
    if (la > 0 && lb > 0)                       /* both scalar: numeric */
        return (la > lb) ? TIER_LT : (la < lb) ? TIER_GT : TIER_EQ;
    if (strcmp(a, b) == 0) return TIER_EQ;
    if (tier_above(kb, a, b)) return TIER_GT;
    if (tier_above(kb, b, a)) return TIER_LT;
    return TIER_NA;
}

int audit_wrong_source(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    if (!kb || !n) return 0;

    size_t nprov = 0;
    const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);

    for (size_t i = 0; prov && i < nprov; i++) {
        if (!prov[i] || prov[i]->n_args < 1) continue;
        char pid[64];
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);

        /* Only asserted facts carry a source; conventions/meta do not. */
        char src[64], rel[64];
        if (!prov_val(kb, "ProvSrc", pid, src, sizeof(src))) continue;
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;

        char srk[32], req[32];
        int has_rank = pair_val(kb, "SourceRank", src, srk, sizeof(srk));
        int has_req  = pair_val(kb, "RelReq", rel, req, sizeof(req));
        if (!has_rank || !has_req) continue;   /* no standing evidence: decline */

        /* Tier comparison (design §12; memo §4 path 3 — RelReq expansion).
         * Two scalars compare numerically (the scalar message below is a
         * stable contract → byte-identical receipts for the all-scalar
         * corpora); a named tier resolves by reachability; an INCOMPARABLE
         * pair (no path either way — a typo'd or unordered tier name) makes
         * the detector DECLINE, never fire (an undefined order is a corpus
         * gap, not a signal). */
        int cmp = tier_cmp(kb, srk, req);
        if (cmp == TIER_NA) continue;   /* incomparable / malformed: decline */

        if (cmp == TIER_LT) {           /* source strictly BELOW requirement */
            char loc[256];
            char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
            int c_nargs = 0, c_neg = 0;
            int rank = level_of(srk), kmin = level_of(req);
            int both_scalar = (rank > 0 && kmin > 0);
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time), c_src, sizeof(c_src),
                                   &c_neg);
            if (both_scalar) {
                snprintf(loc, sizeof(loc),
                         "%s %s (source %s level L%d has no standing: "
                         "%s requires level <= L%d)",
                         pid, rel, src, rank, rel, kmin);
            } else {
                snprintf(loc, sizeof(loc),
                         "%s %s (source %s at tier %s has no standing: "
                         "%s requires tier %s or higher)",
                         pid, rel, src, srk, rel, req);
            }
            *n = add_finding(out, *n, cap, "Wrong Source", loc, 0.8f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            truth_scope_mark(PLP_CORRECT_SOURCE, pid, 0);
        } else {
            /* cmp == TIER_GT or TIER_EQ: source meets/exceeds the requirement
             * — "Correct Source" holds on the datum. (The declines above — no
             * standing evidence, or an incomparable tier — emit NO mark: the
             * source was not judged.) */
            truth_scope_mark(PLP_CORRECT_SOURCE, pid, 1);
        }
    }

    if (prov) free(prov);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Slot-class helpers (design §4.18; memo §4 path 4 scope B).           */
/*                                                                      */
/* The ontology primitive: every relation slot has a REQUIRED class     */
/* (SlotClass(rel, slot, Class)) and every id HAS a class (EntityClass  */
/* or, structurally, its minted prefix). #7 Assumed Similarities judges */
/* the arg0 slot; #14 Incorrectly Included Datum judges the non-arg0    */
/* slots (arg1, time). One uniform vocabulary — SchemaArg1(rel, Class)  */
/* is an accepted ALIAS for SlotClass(rel, Arg1, Class) so the pre-§4.18*/
/* arg0 convention keeps working unchanged.                             */
/*                                                                      */
/* slot tokens: "Arg1" (arg0/subject), "Arg2" (arg1/object), "Time".    */
/* ------------------------------------------------------------------ */

/* Resolve an id's class into buf. Precedence: a declared EntityClass    */
/* wins; else the structural minting convention (T-prefix -> time,       */
/* S-prefix -> source); else (an E-id with no EntityClass, or anything   */
/* unrecognized) the id is UNTYPED and the function returns 0 — the      */
/* caller declines rather than inventing a class from the prefix.        */
static int slot_id_class(const TlKB *kb, const char *id, char *buf, size_t bufsz) {
    if (buf && bufsz) buf[0] = '\0';
    if (!kb || !id || !id[0]) return 0;
    if (entity_class_of(kb, id, buf, bufsz)) return 1;   /* declared class */
    if (id[0] == 'T') { if (buf && bufsz) snprintf(buf, bufsz, "time");   return 1; }
    if (id[0] == 'S') { if (buf && bufsz) snprintf(buf, bufsz, "source"); return 1; }
    return 0;   /* untyped: decline */
}

/* The class a relation's slot REQUIRES, from SlotClass(rel, slot, Class).*/
/* For slot "Arg1", SchemaArg1(rel, Class) is an accepted alias. Returns  */
/* 1 and fills buf when a well-formed declaration exists, else 0 (decline)*/
static int slot_req_class(const TlKB *kb, const char *rel, const char *slot,
                          char *buf, size_t bufsz) {
    size_t nd = 0;
    const TlFact **f = NULL;
    int found = 0;
    if (buf && bufsz) buf[0] = '\0';
    if (!kb || !rel || !slot) return 0;
    f = tl_kb_match(kb, "SlotClass", NULL, 0, &nd);
    for (size_t k = 0; f && k < nd; k++) {
        if (f[k] && f[k]->n_args >= 3 && f[k]->args[0] && f[k]->args[1] && f[k]->args[2] &&
            strcmp(f[k]->args[0], rel) == 0 && strcmp(f[k]->args[1], slot) == 0) {
            if (buf && bufsz) snprintf(buf, bufsz, "%s", f[k]->args[2]);
            found = 1; break;
        }
    }
    if (f) { free(f); f = NULL; }
    if (found) return 1;
    /* Arg1 alias: SchemaArg1(rel, Class). */
    if (strcmp(slot, "Arg1") == 0) {
        f = tl_kb_match(kb, "SchemaArg1", NULL, 0, &nd);
        for (size_t k = 0; f && k < nd; k++) {
            if (f[k] && f[k]->n_args >= 2 && f[k]->args[0] && f[k]->args[1] &&
                strcmp(f[k]->args[0], rel) == 0) {
                if (buf && bufsz) snprintf(buf, bufsz, "%s", f[k]->args[1]);
                if (f) { free(f); f = NULL; }
                return 1;
            }
        }
        if (f) { free(f); f = NULL; }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 14. Incorrectly Included Datum — foreign-class id in a non-arg0 slot */
/* (design §4.18; memo §4 path 4 scope B).                              */
/*                                                                      */
/* STORY: a datum from the wrong CLASS inserted into a relation slot —  */
/* the "pig in a parlor". #7 Assumed Similarities owns the SUBJECT      */
/* (arg0) slot; #14 owns the OBJECT (arg1) and TIME slots. Judging is   */
/* DECLARATION-DRIVEN: a slot is judged only when SlotClass(rel, slot,  */
/* Class) names its required class AND the slot's id resolves to a class*/
/* (declared EntityClass, or structural T/S). An undeclared slot, or an */
/* untyped id (an E-id with no EntityClass), is NOT judged — honest     */
/* decline, no mark (the old name-PREFIX heuristic for E-ids is gone:   */
/* an E-id is never assumed "person" without a declaration).            */
/* ------------------------------------------------------------------ */
int audit_incorrectly_included_datum(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    size_t nprov = 0;
    const TlFact **prov = NULL;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    for (size_t i = 0; i < nprov; i++) {
        char pid[64] = "", rel[64] = "";
        if (!prov[i] || prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (prov_is_neg(kb, pid)) continue;
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;

        char a2[64], at[64];
        int has_a2 = prov_val(kb, "ProvArg2", pid, a2, sizeof(a2));
        int has_t  = prov_val(kb, "ProvTime", pid, at, sizeof(at));
        int judged = 0;   /* P5: any slot reached WITH a class requirement */
        int bad = 0;      /* any judged slot carrying a foreign-class id   */

        /* Object slot (arg1): required class from SlotClass(rel, Arg2, C). */
        if (has_a2) {
            char req[64], got[64];
            if (slot_req_class(kb, rel, "Arg2", req, sizeof(req)) &&
                slot_id_class(kb, a2, got, sizeof(got))) {
                judged = 1;
                if (strcmp(got, req) != 0) {
                    char loc[160];
                    char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
                    int c_nargs = 0, c_neg = 0;
                    claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                           c_args, sizeof(c_args), &c_nargs,
                                           c_time, sizeof(c_time), c_src, sizeof(c_src),
                                           &c_neg);
                    snprintf(loc, sizeof(loc),
                             "%s (%s: %s has class '%s' but object slot requires '%s')",
                             pid, rel, a2, got, req);
                    *n = add_finding(out, *n, cap, "Incorrectly Included Datum", loc, 0.9f,
                                     c_rel, c_args, c_nargs, c_time, c_src, c_neg);
                    bad = 1;
                }
            }
        }
        /* Time slot: required class from SlotClass(rel, Time, C). */
        if (has_t) {
            char req[64], got[64];
            if (slot_req_class(kb, rel, "Time", req, sizeof(req)) &&
                slot_id_class(kb, at, got, sizeof(got))) {
                judged = 1;
                if (strcmp(got, req) != 0) {
                    char loc[160];
                    char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
                    int c_nargs = 0, c_neg = 0;
                    claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                           c_args, sizeof(c_args), &c_nargs,
                                           c_time, sizeof(c_time), c_src, sizeof(c_src),
                                           &c_neg);
                    snprintf(loc, sizeof(loc),
                             "%s (%s: %s has class '%s' but time slot requires '%s')",
                             pid, rel, at, got, req);
                    *n = add_finding(out, *n, cap, "Incorrectly Included Datum", loc, 0.9f,
                                     c_rel, c_args, c_nargs, c_time, c_src, c_neg);
                    bad = 1;
                }
            }
        }
        /* P5: the record is JUDGED only if at least one slot reached a class
         * requirement with a resolvable id — "Data in Same Classification"
         * holds when no judged slot carried a foreign-class id. A record
         * whose relation declares no SlotClass (or whose ids are untyped)
         * is not judged: no mark. */
        if (judged)
            truth_scope_mark(PLP_DATA_IN_SAME_CLASSIFICATION, pid, bad ? 0 : 1);
    }

    free(prov);
    return 1;
}

/* ------------------------------------------------------------------ */
/* 4. Falsehood — claim contradicted by explicit negation               */
/* A positive fact that has a negated counterpart is false.             */
/* ------------------------------------------------------------------ */
int audit_falsehood(const TlKB *kb, TruthFinding *out, int cap, int *n) {
    TlContradiction cons[64];
    size_t ncon = 0;
    if (!kb || !n) return 0;

    ncon = tl_kb_contradictions(kb, cons, 64);
    for (size_t i = 0; i < ncon; i++) {
        /* Find the POSITIVE Prov record (no ProvNeg) for this fact. */
        size_t nprov = 0;
        const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
        for (size_t k = 0; prov && k < nprov; k++) {
            if (!prov[k] || prov[k]->n_args < 1) continue;
            char pid[64];
            snprintf(pid, sizeof(pid), "%s", prov[k]->args[0]);
            if (prov_is_neg(kb, pid)) continue;  /* skip the negated one */
            char rel[64];
            if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
            if (strcmp(rel, cons[i].rel) != 0) continue;
            int match = 1;
            for (size_t a = 0; a < cons[i].n_args; a++) {
                char aval[64];
                if (!prov_val(kb, prov_field_for_arg(a), pid, aval, sizeof(aval)) ||
                    strcmp(aval, cons[i].args[a]) != 0) {
                    match = 0;
                    break;
                }
            }
            if (match) {
                char loc[128];
                snprintf(loc, sizeof(loc), "%s %s(", pid, cons[i].rel);
                size_t pos = strlen(loc);
                for (size_t a = 0; a < cons[i].n_args && pos < sizeof(loc) - 4; a++) {
                    if (a > 0) pos += snprintf(loc + pos, sizeof(loc) - pos, ", ");
                    pos += snprintf(loc + pos, sizeof(loc) - pos, "%s", cons[i].args[a]);
                }
                if (pos < sizeof(loc) - 2) snprintf(loc + pos, sizeof(loc) - pos, ")");
                {
                    char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
                    int c_nargs = 0, c_neg = 0;
                    claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                           c_args, sizeof(c_args), &c_nargs,
                                           c_time, sizeof(c_time), c_src, sizeof(c_src),
                                           &c_neg);
                    *n = add_finding(out, *n, cap, "Falsehood", loc, 0.8f,
                                     c_rel, c_args, c_nargs, c_time, c_src, c_neg);
                    /* P5: the positive record is judged and violated — it is
                     * contradicted by a live negation, so "Data Proven
                     * Factual" is ABSENT on it. The satisfied side of this
                     * pluspoint comes from the grounding detector (#13:
                     * content attested by the corpus text) — see the P5 note
                     * on audit_ungrounded_assertion. */
                    truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, pid, 0);
                }
                break;
            }
        }
        if (prov) free(prov);
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Claim-side Contrary Facts (E3.5 scope d)                              */
/* The claim asserts a value for a single-valued attribute of a subject;  */
/* the evidence asserts a different value for the same attribute of the  */
/* same subject. Canon #11: unresolved coexistence is the signal.        */
/* ------------------------------------------------------------------ */
int audit_claim_contrary_facts(const TlKB *kb, const TruthClaim *claim,
                                      TruthFinding *out, int cap, int *n) {
    size_t cnt = 0;
    const TlFact **f = NULL;
    char qa2[64] = "";
    char cargs[4*64];   /* flat claim args for add_finding */
    int i;
    int nf, j;

    if (!kb || !claim || !n) return 0;
    /* Gate (a): a functional/single-valued claim relation is required. If
     * the relation is multi-valued (e.g. LikesAt), A can hold both B and C
     * — no contradiction. */
    if (!claim->functional) return 0;
    /* Claim must assert a positive value on a different-object relation. */
    if (claim->negated) return 0;
    if (claim->n_args < 2 || !claim->args[0][0] || !claim->args[1][0]) return 0;

    memset(cargs, 0, sizeof(cargs));
    nf = (claim->n_args < 4) ? claim->n_args : 4;
    for (j = 0; j < nf; j++)
        snprintf(cargs + j*64, 64, "%s", claim->args[j]);

    /* Claim's own value (arg2). */
    snprintf(qa2, sizeof(qa2), "%s", claim->args[1]);

    /* Evidence: same relation, same subject (arg1), want_neg=0 (positive),
     * pattern {arg1, NULL} n_args=2 — NULL wildcard over value. */
    {
        const char *pat[2] = { claim->args[0], NULL };
        f = tl_kb_match_neg(kb, claim->relation, pat, 2, 0, &cnt);
    }
    if (!f) return 0;

    for (i = 0; i < (int)cnt; i++) {
        const TlFact *ev;
        char ev_a2[64] = "";
        char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
        int c_nargs = 0, c_neg = 0;
        char loc[160];

        ev = f[i];
        if (!ev || ev->n_args < 2 || !ev->args[0] || !ev->args[1]) continue;
        if (strcmp(ev->args[0], claim->args[0]) != 0) continue; /* paranoia */
        snprintf(ev_a2, sizeof(ev_a2), "%s", ev->args[1]);
        if (strcmp(ev_a2, qa2) == 0) continue;          /* same value = no */
        /* Same time-context: no time on either, or equal time. Temporal
         * variation (different time) is NOT contrary (nuance doc #11: "John
         * was in Paris" Mon / "in London" Tue). */
        if (claim->time[0] && ev->n_args >= 3 && ev->args[2] &&
            strcmp(ev->args[2], claim->time[0] ? claim->time : "T") != 0)
            continue;
        /* Provide the evidence Prov record for traceability. */
        {
            size_t nprov = 0;
            const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
            char pid[64] = "";
            int k;
            for (k = 0; prov && k < (int)nprov; k++) {
                char rel[64], a1[64], a2[64];
                if (!prov[k] || prov[k]->n_args < 1) continue;
                snprintf(pid, sizeof(pid), "%s", prov[k]->args[0]);
                if (prov_is_neg(kb, pid)) continue;
                if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
                if (strcmp(rel, claim->relation) != 0) continue;
                if (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1))) continue;
                if (!prov_val(kb, "ProvArg2", pid, a2, sizeof(a2))) continue;
                if (strcmp(a1, claim->args[0]) == 0 && strcmp(a2, ev_a2) == 0) {
                    claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                           c_args, sizeof(c_args), &c_nargs,
                                           c_time, sizeof(c_time), c_src,
                                           sizeof(c_src), &c_neg);
                    break;
                }
            }
            if (prov) free(prov);
        }
        snprintf(loc, sizeof(loc), "claim %s: %s(%s) vs evidence %s(%s,%s) "
                 "(different value; no side validated)",
                 claim->id, claim->relation, qa2,
                 c_rel[0] ? c_rel : claim->relation, claim->args[0], ev_a2);
        *n = add_finding(out, *n, cap, "Contrary Facts", loc, 0.9f,
                         claim->relation, cargs, claim->n_args,
                         claim->time, "the claim", claim->negated);
        /* P5: the claim is a judged datum (the check compared it against
         * every evidence record of the same subject) and it is violated —
         * two live values coexist, so "Data Proven Factual" is ABSENT on it.
         * No satisfied mark from this detector: an unresolved coexistence is
         * not a consistency judgment (same rule as corpus-side #11). */
        truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, claim->id, 0);
        break;  /* one finding per claim is enough */
    }
    free(f);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Value-exclusivity detector (design §4.22). ValueExclusive(rel, slot)
 * declares each key of relation `rel` on `slot` has exactly one value.
 * If the claim asserts rel(arg1, arg2) and the KB already has
 * rel(other_arg1, arg2) [slot=Arg2] or rel(arg1, other_arg2) [slot=Arg1],
 * the claim is refuted — two different keys can't share the same exclusive
 * value (or two different values can't belong to the same exclusive key).
 * Declines when no ValueExclusive declaration matches, or no conflict exists. */
/* ------------------------------------------------------------------ */
int audit_value_exclusive(const TlKB *kb, const TruthClaim *claim,
                                 TruthFinding *out, int cap, int *n) {
    if (!kb || !claim || !n) return 0;
    if (claim->negated) return 0;
    if (claim->n_args < 2 || !claim->args[0][0] || !claim->args[1][0]) return 0;

    size_t ndc = 0;
    const TlFact **decls = tl_kb_match(kb, "ValueExclusive", NULL, 0, &ndc);
    if (!decls) return 0;

    int found = 0;
    char cargs[4*64];
    memset(cargs, 0, sizeof(cargs));
    int nf = (claim->n_args < 4) ? claim->n_args : 4;
    for (int j = 0; j < nf; j++)
        snprintf(cargs + j*64, 64, "%s", claim->args[j]);

    for (size_t di = 0; di < ndc && !found; di++) {
        const TlFact *d = decls[di];
        if (!d || d->n_args < 2 || !d->args[0] || !d->args[1]) continue;
        char drel[64], dslot[64];
        snprintf(drel, sizeof(drel), "%s", d->args[0]);
        snprintf(dslot, sizeof(dslot), "%s", d->args[1]);
        if (strcmp(drel, claim->relation) != 0) continue;

        if (strcmp(dslot, "Arg2") == 0) {
            /* Each Arg2 value has exactly one Arg1 key.
             * Claim: rel(arg1, arg2). Conflict: KB has rel(other_arg1, arg2). */
            const char *pat[2] = { NULL, claim->args[1] };
            size_t cnt = 0;
            const TlFact **f = tl_kb_match_neg(kb, claim->relation, pat, 2, 0, &cnt);
            if (f) {
                for (size_t i = 0; i < cnt && !found; i++) {
                    const TlFact *ev = f[i];
                    if (!ev || ev->n_args < 2 || !ev->args[0] || !ev->args[1]) continue;
                    if (strcmp(ev->args[0], claim->args[0]) == 0) continue;
                    char loc[160];
                    snprintf(loc, sizeof(loc),
                             "claim %s: %s(%s) vs evidence %s(%s,%s) "
                             "(value-exclusive slot Arg2 — different key, same value)",
                             claim->id, claim->relation, claim->args[1],
                             claim->relation, ev->args[0], ev->args[1]);
                    *n = add_finding(out, *n, cap, "Contrary Facts", loc, 0.9f,
                                     claim->relation, cargs, claim->n_args,
                                     claim->time, "the claim", claim->negated);
                    truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, claim->id, 0);
                    found = 1;
                }
                free(f);
            }
        } else if (strcmp(dslot, "Arg1") == 0) {
            /* Each Arg1 key has exactly one Arg2 value.
             * Claim: rel(arg1, arg2). Conflict: KB has rel(arg1, other_arg2). */
            const char *pat[2] = { claim->args[0], NULL };
            size_t cnt = 0;
            const TlFact **f = tl_kb_match_neg(kb, claim->relation, pat, 2, 0, &cnt);
            if (f) {
                for (size_t i = 0; i < cnt && !found; i++) {
                    const TlFact *ev = f[i];
                    if (!ev || ev->n_args < 2 || !ev->args[0] || !ev->args[1]) continue;
                    if (strcmp(ev->args[1], claim->args[1]) == 0) continue;
                    char loc[160];
                    snprintf(loc, sizeof(loc),
                             "claim %s: %s(%s) vs evidence %s(%s,%s) "
                             "(value-exclusive slot Arg1 — same key, different value)",
                             claim->id, claim->relation, claim->args[1],
                             claim->relation, ev->args[0], ev->args[1]);
                    *n = add_finding(out, *n, cap, "Contrary Facts", loc, 0.9f,
                                     claim->relation, cargs, claim->n_args,
                                     claim->time, "the claim", claim->negated);
                    truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, claim->id, 0);
                    found = 1;
                }
                free(f);
            }
        }
    }
    if (decls) free(decls);
    return found ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* Claim-side Falsehood (E3.5 scope d)                                   */
/* The claim is contradicted by an EXPLICITLY NEGATED fact of the same     */
/* (rel,args) [claim asserts P, evidence asserts !P], or (for a functional */
/* value-mismatch) the evidence side is validated as true (multi-source    */
/* corroboration). Attribution requires a validated reference (user:       */
/* "falsehoods have to be figured out against items that have been         */
/* validated as true"). Without one, unresolved coexistence stays          */
/* Contrary Facts — this detector DECLINES.                                */
/* ------------------------------------------------------------------ */
int audit_claim_falsehood(const TlKB *kb, const TruthClaim *claim,
                                 TruthFinding *out, int cap, int *n) {
    size_t cnt = 0;
    const TlFact **f = NULL;
    char qa1[64], qa2[64];
    char cargs[4*64];   /* flat claim args for add_finding */
    int i, n_src = 0, want_neg;
    char srcs[8][64];
    int negated_witness = 0;
    char loc[160];
    int nf, j;

    if (!kb || !claim || !n) return 0;
    snprintf(qa1, sizeof(qa1), "%s", claim->args[0][0] ? claim->args[0] : "");
    snprintf(qa2, sizeof(qa2), "%s", ((claim->n_args >= 2 && claim->args[1][0])
                                     ? claim->args[1] : ""));
    memset(cargs, 0, sizeof(cargs));
    nf = (claim->n_args < 4) ? claim->n_args : 4;
    for (j = 0; j < nf; j++)
        snprintf(cargs + j*64, 64, "%s", claim->args[j]);

    /* Contradiction-witness POLARITY: the evidence must assert the OPPOSITE
     * of what the claim asserts. A positive claim is contradicted by an
     * explicit !P fact; a NEGATED claim (asserting !P) is contradicted by a
     * positive P fact. (Sep 20, 2026 fix: the witness probe was hard-wired to
     * `want_neg=1`, so a negated claim whose negation the evidence CONFIRMS
     * would have been reported as contradicted — inverted polarity, latent
     * because no corpus exercised the scene; captured as OC-036.) */
    want_neg = claim->negated ? 0 : 1;
    if (qa1[0] && qa2[0]) {
        const char *pat[2] = { qa1, qa2 };
        f = tl_kb_match_neg(kb, claim->relation, pat, 2, want_neg, &cnt);
        negated_witness = (cnt > 0);
        if (f) free(f);
    } else if (qa1[0]) {
        const char *pat[1] = { qa1 };
        f = tl_kb_match_neg(kb, claim->relation, pat, 1, want_neg, &cnt);
        negated_witness = (cnt > 0);
        if (f) free(f);
    }
    if (negated_witness) {
        snprintf(loc, sizeof(loc),
                 "claim %s: %s(%s) contradicted by explicit %s%s in evidence",
                 claim->id, claim->relation, qa1,
                 claim->negated ? "" : "!", claim->relation);
        *n = add_finding(out, *n, cap, "Falsehood", loc, 0.9f,
                         claim->relation, cargs, claim->n_args,
                         claim->time, "the claim", claim->negated);
        /* P5: the claim is judged and violated — an opposite-polarity fact
         * contradicts it, so "Data Proven Factual" is ABSENT on the claim. */
        truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, claim->id, 0);
        return 1;
    }

    /* No explicit negation. For a functional value-mismatch, attribution
     * requires the evidence side to be VALIDATED AS TRUE: 2+ independent
     * sources assert the same conflicting value (corroboration). (Also gate
     * on same time-context.) Without it, DECLINE — the coexistence is
     * untreated Contrary Facts. */
    if (!claim->functional || claim->negated || claim->n_args < 2) return 0;
    {
        const char *pat[2] = { claim->args[0], NULL };
        f = tl_kb_match_neg(kb, claim->relation, pat, 2, 0, &cnt);
        if (!f) return 0;
        n_src = 0;
        for (i = 0; i < (int)cnt && n_src < 8; i++) {
            const TlFact *ev = f[i];
            char ev_a2[64] = "";
            char pid[64] = "";
            char src[64] = "";
            size_t nprov = 0;
            const TlFact **prov;
            int k, found = 0;
            if (!ev || ev->n_args < 2 || !ev->args[0] || !ev->args[1]) continue;
            if (strcmp(ev->args[0], claim->args[0]) != 0) continue;
            if (strcmp(ev->args[1], qa2) == 0) continue;  /* same as claim */
            snprintf(ev_a2, sizeof(ev_a2), "%s", ev->args[1]);
            /* Require same time-context as the claim. */
            if (claim->time[0] && ev->n_args >= 3 && ev->args[2] &&
                strcmp(ev->args[2], claim->time) != 0) continue;
            /* Find the source stating this value. */
            prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
            for (k = 0; prov && k < (int)nprov; k++) {
                char rel[64], a1[64], a2[64], s[64];
                if (!prov[k] || prov[k]->n_args < 1) continue;
                snprintf(pid, sizeof(pid), "%s", prov[k]->args[0]);
                if (prov_is_neg(kb, pid)) continue;
                if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
                if (strcmp(rel, claim->relation) != 0) continue;
                if (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1))) continue;
                if (!prov_val(kb, "ProvArg2", pid, a2, sizeof(a2))) continue;
                if (strcmp(a1, claim->args[0]) == 0 && strcmp(a2, ev_a2) == 0) {
                    if (prov_val(kb, "ProvSrc", pid, s, sizeof(s)))
                        snprintf(src, sizeof(src), "%s", s);
                    found = 1;
                    break;
                }
            }
            if (prov) free(prov);
            if (found && src[0]) {
                int already = 0;
                for (k = 0; k < n_src; k++)
                    if (strcmp(srcs[k], src) == 0) { already = 1; break; }
                if (!already) snprintf(srcs[n_src++], sizeof(srcs[0]), "%s", src);
            }
        }
        free(f);
    }

    if (n_src >= 2) {
        snprintf(loc, sizeof(loc),
                 "claim %s: %s(%s) vs %s = %s via %d sources (validated)",
                 claim->id, claim->relation, claim->args[0], qa2, srcs[0],
                 n_src);
        *n = add_finding(out, *n, cap, "Falsehood", loc, 0.8f,
                         claim->relation, cargs, claim->n_args,
                         claim->time, "the claim", claim->negated);
        /* P5: violated — a corroborated (validated) witness contradicts the
         * claim, so "Data Proven Factual" is ABSENT on the claim. */
        truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, claim->id, 0);
        return 1;
    }

    return 1;  /* honest DECLINE — unresolved coexistence is Contrary Facts */
}

/* ------------------------------------------------------------------ */
/* Claim-side Omitted Data (E3.5 scope e)                                */
/* NEI made constructive: characterize the MISSING DATUM for a claim the */
/* evidence does not decide. This measures the COVERAGE of the evidence  */
/* pool for the claim tuple — a deterministic set-membership count over  */
/* the KB — which is exactly why a verdict comes out UNKNOWN, made       */
/* inspectable (canon #1: name the omitted datum). It does NOT change    */
/* verdicts and does not claim the corpus SHOULD contain the datum; it   */
/* states what the corpus does not contain.                              */
/* ------------------------------------------------------------------ */
int audit_claim_omitted_data(const TlKB *kb, const TruthClaim *claim,
                                    TruthFinding *out, int cap, int *n) {
    size_t cnt = 0;
    const TlFact **f = NULL;
    const char *pat2[2];
    char cargs[4*64];
    char loc[256];
    int i, j, nf, bearing = 0;

    if (!kb || !claim || !n) return 0;
    if (!claim->relation[0] || !claim->args[0][0]) return 0;
    /* Honest scope: 1- and 2-arg claims (the extraction pipeline's shapes). */
    if (claim->n_args < 1 || claim->n_args > 2) return 0;
    if (claim->n_args == 2 && !claim->args[1][0]) return 0;

    /* Decline when a claim-side Contrary Facts / Falsehood already fired:
     * the deciding datum EXISTS in evidence (it contradicts or the claim
     * is negated by a validated reference) — nothing is omitted. */
    for (i = 0; i < *n && i < cap; i++) {
        if (strcmp(out[i].source, "the claim") == 0 &&
            (strcmp(out[i].outpoint, "Contrary Facts") == 0 ||
             strcmp(out[i].outpoint, "Falsehood") == 0)) {
            /* P5: the deciding datum EXISTS (it contradicts the claim), so
             * nothing is omitted and the evidence pool is adequate — the
             * "Adequate Data" pluspoint holds on this claim. */
            truth_scope_mark(PLP_ADEQUATE_DATA, claim->id, 1);
            return 1;
        }
    }

    nf = (claim->n_args < 4) ? claim->n_args : 4;
    memset(cargs, 0, sizeof(cargs));
    for (j = 0; j < nf; j++)
        snprintf(cargs + j*64, 64, "%s", claim->args[j]);

    pat2[0] = claim->args[0];
    pat2[1] = (claim->n_args == 2) ? claim->args[1] : NULL;

    /* Exact positive match: the tuple is addressed (SUPPORTS territory). */
    f = tl_kb_match_neg(kb, claim->relation, pat2, (size_t)claim->n_args,
                        0, &cnt);
    if (f) free(f);
    if (cnt > 0) {
        /* P5: the claim's tuple IS addressed by the evidence — enough data
         * exists to decide it ("Adequate Data"). */
        truth_scope_mark(PLP_ADEQUATE_DATA, claim->id, 1);
        return 1;
    }

    /* Exact negation witness: the tuple is addressed (contradiction). */
    f = tl_kb_match_neg(kb, claim->relation, pat2, (size_t)claim->n_args,
                        1, &cnt);
    if (f) free(f);
    if (cnt > 0) {
        /* P5: addressed by a negation witness — the deciding datum exists. */
        truth_scope_mark(PLP_ADEQUATE_DATA, claim->id, 1);
        return 1;
    }

    /* Bearing: any record on the same subject (value wildcard, NULL relaxes
     * ARGUMENTS not arity — the tl_kb_match_neg arity lesson). Both
     * polarities count as coverage of the subject-relation pair. */
    if (claim->n_args == 2) {
        pat2[1] = NULL;
        f = tl_kb_match_neg(kb, claim->relation, pat2, 2, 0, &cnt);
        if (f) { bearing = (int)cnt; free(f); }
        f = tl_kb_match_neg(kb, claim->relation, pat2, 2, 1, &cnt);
        if (f) { bearing += (int)cnt; free(f); }
    }

    if (bearing > 0) {
        /* Tier 2: partial coverage — the evidence discusses Rel(arg1) but
         * no record addresses the claimed value/witness. */
        snprintf(loc, sizeof(loc),
                 "claim %s: %d record(s) bear on %s(%s) but none addresses "
                 "the claimed tuple — missing datum: %s(%s, %s)",
                 claim->id, bearing, claim->relation, claim->args[0],
                 claim->relation, claim->args[0], claim->args[1]);
    } else {
        /* Tier 1: no bearing — the subject-relation pair is entirely
         * absent from the evidence pool. */
        snprintf(loc, sizeof(loc),
                 "claim %s: no evidence record bears on %s(%s) — missing "
                 "datum: %s(%s, %s)",
                 claim->id, claim->relation, claim->args[0],
                 claim->relation, claim->args[0],
                 (claim->n_args == 2) ? claim->args[1] : "-");
    }
    *n = add_finding(out, *n, cap, "Omitted Data", loc, 1.0f,
                     claim->relation, cargs, claim->n_args,
                     claim->time, "the claim", claim->negated);
    /* P5: the claim was judged and the evidence pool cannot decide it — the
     * deciding datum is missing, so "Adequate Data" is ABSENT on the claim
     * (the pluspoint is the constructive dual of this finding). */
    truth_scope_mark(PLP_ADEQUATE_DATA, claim->id, 0);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Text-layer helpers (E3.5 scope f) — corpus-text grounding            */
/* ------------------------------------------------------------------ */

/* Optional token-level semantic attestation (E3.5 scope f slice 6). The
 * grounding detector (#13) consults this hook when a content token has no
 * surface match in DocText: the token counts as attested when some doc
 * token scores >= the threshold. Layer rule: truth_engine.h stays Layer 2
 * standalone (C stdlib + tl_lang.h ONLY) — the signal is passed IN, never
 * included. Callers owning a similarity service (e.g. truth_verify.c owns
 * the SemSynonymy model) register a plain function pointer; default NULL
 * preserves surface-only behavior exactly. Per-TOKEN similarity only —
 * whole-name equivalence (Holding~Using) does not apply here (naive
 * word-compositionality rejected, design doc §4.12). */
typedef float (*TruthTokSim)(const char *tok_a, const char *tok_b, void *ctx);
static TruthTokSim truth_tok_sim_fn = NULL;
static void *truth_tok_sim_ctx = NULL;
static float truth_tok_sim_thr = 0.50f;
void truth_engine_set_tok_sim(TruthTokSim fn, void *ctx, float threshold) {
    truth_tok_sim_fn = fn;
    truth_tok_sim_ctx = ctx;
    truth_tok_sim_thr = threshold;
}

/* Cap sized by MEASUREMENT, not habit (the session-start KU: verify the
 * number on every scene): the first real-world corpus (evals/truth/time,
 * 103 doc chunks) carries 1844 unique doc tokens
 * (archive/scratch_20260930/_ground_tokens.py) — at 128 the bag silently
 * dropped everything past the first screenful and 57 attested assertions
 * fired Added Inapplicable Data (Sep 30, 2026). 4096 = ~2.2x measured
 * headroom; a bag that still overflows now DECLINES via the dropped flag
 * instead of computing coverage on incomplete evidence. */
#define GROUND_TOK_CAP  4096
#define GROUND_THRESH   0.50f   /* min coverage for a grounded assertion */


static int bag_has(const TokBag *b, const char *t) {
    if (!b || !t) return 0;
    for (int i = 0; i < b->n; i++)
        if (strcmp(b->tok[i], t) == 0) return 1;
    return 0;
}

void bag_add(TokBag *b, const char *t) {
    if (!b || !t || !t[0]) return;
    if (b->n >= GROUND_TOK_CAP) { b->dropped = 1; return; }
    if (!bag_has(b, t)) snprintf(b->tok[b->n++], 24, "%s", t);
}

/* Does the bag contain a token t' that MATCHES tok under morphological
 * tolerance? Exact match, or 3+ chars with one a prefix of the other
 * ("music" ~ "musicians", "appealing" ~ "appeal"). Tolerance is
 * directional-lenient but bounded — 3-char minimum keeps "man"/"mannequin"
 * collisions out of the common case (documented KU). */
static int bag_covers(const TokBag *b, const char *t) {
    if (!b || !t) return 0;
    if (bag_has(b, t)) return 1;
    if (strlen(t) < 3) return 0;
    for (int i = 0; i < b->n; i++) {
        if (strlen(b->tok[i]) < 3) continue;
        int n = (int)strlen(t) < (int)strlen(b->tok[i])
                    ? (int)strlen(t) : (int)strlen(b->tok[i]);
        if (strncmp(t, b->tok[i], (size_t)n) == 0) return 1;
    }
    return 0;
}

/* A content token is attested when the doc bag holds a surface match, or
 * (slice 6) when the registered semantic hook scores some doc token >=
 * threshold. */
int bag_covers_sem(const TokBag *b, const char *t) {
    if (!b || !t) return 0;
    if (bag_covers(b, t)) return 1;
    if (truth_tok_sim_fn) {
        int i;
        for (i = 0; i < b->n; i++)
            if (truth_tok_sim_fn(t, b->tok[i], truth_tok_sim_ctx) >= truth_tok_sim_thr)
                return 1;
    }
    return 0;
}

/* Tokenize an identifier/mangled atom into lowercase word tokens:
 * - '_' (and runs of other non-alphanumerics) separate tokens;
 * - camelCase boundaries also split ("BestTraveled" -> best, traveled);
 * - letters are lowercased.
 * Writes at most cap tokens; returns the count. */
static int text_tokens(const char *in, char toks[][24], int cap) {
    if (!in || cap <= 0) return 0;
    int n = 0;
    char cur[24];
    int len = 0;
    for (size_t i = 0; in[i]; i++) {
        char c = in[i];
        char pc = '\0';
        for (size_t j = i; j > 0; j--) { pc = in[j-1]; break; }
        int boundary = !(isalnum((unsigned char)c));
        int camel = (c >= 'A' && c <= 'Z') && len > 0 &&
                    (pc >= 'a' && pc <= 'z');
        if (boundary || camel) {
            if (len > 0 && n < cap) {
                snprintf(toks[n], 24, "%.*s", len, cur);
                n++;
                len = 0;
            }
            if (boundary) continue;
            if (len < 24) cur[len++] = (char)tolower((unsigned char)c);
            continue;
        }
        if (len < 24) cur[len++] = (char)tolower((unsigned char)c);
    }
    if (len > 0 && n < cap) { snprintf(toks[n], 24, "%.*s", len, cur); n++; }
    return n;
}
/* Shared mention-surface similarity kernel (E3.5 scope f slice 3): character-
 * bigram Dice coefficient over the lowercased strings, presence sets (each
 * bigram counted once). This is THE similarity service the mention-similarity
 * family shares — truth_verify.c's relation kernel delegates here (one
 * implementation, not two). Works on any identifier/mangled surface; short
 * strings (< 2 chars) have no bigrams and score 0. */
float mention_sim_dice(const char *a, const char *b) {
    char la[64], lb[64];
    char ba[64][2], bb[64][2];
    int na_b = 0, nb_b = 0, common = 0;
    size_t i;
    int k, m;
    if (!a || !b) return 0.0f;
    for (i = 0; a[i] && i < sizeof(la) - 1; i++)
        la[i] = (char)tolower((unsigned char)a[i]);
    la[i] = '\0';
    for (i = 0; b[i] && i < sizeof(lb) - 1; i++)
        lb[i] = (char)tolower((unsigned char)b[i]);
    lb[i] = '\0';
    size_t na = strlen(la), nb = strlen(lb);
    if (na < 2 || nb < 2) return 0.0f;
    for (i = 0; i + 1 < na; i++) {
        int dup = 0;
        for (k = 0; k < na_b; k++)
            if (ba[k][0] == la[i] && ba[k][1] == la[i + 1]) { dup = 1; break; }
        if (!dup && na_b < 64) { ba[na_b][0] = la[i]; ba[na_b][1] = la[i + 1]; na_b++; }
    }
    for (i = 0; i + 1 < nb; i++) {
        int dup = 0;
        for (k = 0; k < nb_b; k++)
            if (bb[k][0] == lb[i] && bb[k][1] == lb[i + 1]) { dup = 1; break; }
        if (!dup && nb_b < 64) { bb[nb_b][0] = lb[i]; bb[nb_b][1] = lb[i + 1]; nb_b++; }
    }
    for (k = 0; k < na_b; k++)
        for (m = 0; m < nb_b; m++)
            if (ba[k][0] == bb[m][0] && ba[k][1] == bb[m][1]) { common++; break; }
    return (na_b + nb_b) ? 2.0f * common / (float)(na_b + nb_b) : 0.0f;
}



/* ------------------------------------------------------------------ */
/* 13. Added Inapplicable Data — corpus-text grounding (E3.5 scope f)   */
/* ------------------------------------------------------------------ */
int audit_ungrounded_assertion(const TlKB *kb, TruthFinding *out,
                                      int cap, int *n) {
    size_t ndoc = 0, nprov = 0, nsurf = 0;
    const TlFact **docs = NULL, **prov = NULL, **ms = NULL;
    TokBag docbag, content;
    double cov;
    int both;
    if (!kb || !n) return 0;

    /* The attested scene: every DocText declaration's tokens. */
    memset(&docbag, 0, sizeof(docbag));
    docs = tl_kb_match(kb, "DocText", NULL, 0, &ndoc);
    for (size_t i = 0; docs && i < ndoc; i++) {
        if (!docs[i] || docs[i]->n_args < 2 || !docs[i]->args[1]) continue;
        char toks[GROUND_TOK_CAP][24];
        int nt = text_tokens(docs[i]->args[1], toks, GROUND_TOK_CAP);
        for (int k = 0; k < nt; k++) bag_add(&docbag, toks[k]);
    }
    if (docs) { free(docs); docs = NULL; }
    if (docbag.n == 0) return 1;   /* no corpus text: decline */
    if (docbag.dropped) return 1;  /* bag overflowed GROUND_TOK_CAP:
                                    * coverage computed on incomplete
                                    * evidence is not a signal — decline
                                    * honestly (Sep 30, 2026). */

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    for (size_t i = 0; prov && i < nprov; i++) {
        char pid[64], rel[64], arg[64], surf[64];
        char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
        char loc[176];
        int c_nargs = 0, c_neg = 0;
        if (!prov[i] || prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (prov_is_neg(kb, pid)) continue;                 /* derived data */
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        if (strcmp(rel, "Mention") == 0) continue;  /* bookkeeping, not scene */

        memset(&content, 0, sizeof(content));
        {
            char rt[GROUND_TOK_CAP][24];
            int nt = text_tokens(rel, rt, GROUND_TOK_CAP);
            for (int k = 0; k < nt; k++) bag_add(&content, rt[k]);
        }
/* Argument surfaces (MentionText). Args without a surface contribute
         * nothing (their content is unknowable — not a firing signal). */
        for (int ai = 0; ai < 2; ai++) {
            const char *pf = (ai == 0) ? "ProvArg1" : "ProvArg2";
            if (!prov_val(kb, pf, pid, arg, sizeof(arg))) continue;
            ms = tl_kb_match(kb, "MentionText", NULL, 0, &nsurf);
            for (size_t k = 0; ms && k < nsurf; k++) {
                if (!ms[k] || ms[k]->n_args < 2) continue;
                if (strcmp(ms[k]->args[0], arg) != 0) continue;
                snprintf(surf, sizeof(surf), "%s", ms[k]->args[1]);
                char st[GROUND_TOK_CAP][24];
                int nt = text_tokens(surf, st, GROUND_TOK_CAP);
                for (int t = 0; t < nt; t++) bag_add(&content, st[t]);
            }
            if (ms) { free(ms); ms = NULL; }
        }

        if (content.n == 0) continue;   /* nothing checkable: decline */

        both = 0;
        for (int k = 0; k < content.n; k++)
            if (bag_covers_sem(&docbag, content.tok[k])) both++;
        cov = (double)both / (double)content.n;
        if (cov >= (double)GROUND_THRESH) {
            /* P5: the assertion's content IS attested by the corpus text —
             * "Applicable Data" holds on it, and it is also the satisfied
             * side of "Data Proven Factual" (grounded + not contradicted,
             * the canon's pairing for #4/#11; those detectors supply the
             * violated side, and a violation is decisive per datum in
             * truth_scope_is_satisfied). */
            truth_scope_mark(PLP_APPLICABLE_DATA, pid, 1);
            truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, pid, 1);
            continue;
        }

        claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                c_args, sizeof(c_args), &c_nargs,
                                c_time, sizeof(c_time), c_src, sizeof(c_src),
                                &c_neg);
        snprintf(loc, sizeof(loc),
                 "%s %s: content coverage %.2f vs corpus text (%d/%d tokens "
                 "attested) — assertion content not attested",
                 pid, rel, cov, both, content.n);
        *n = add_finding(out, *n, cap, "Added Inapplicable Data", loc,
                         (float)(1.0 - cov),
                         c_rel, c_args, c_nargs, c_time, c_src, c_neg);
        /* P5: the assertion was judged and failed attestation — the data is
         * NOT applicable to the scene (and not proven factual). */
        truth_scope_mark(PLP_APPLICABLE_DATA, pid, 0);
        truth_scope_mark(PLP_DATA_PROVEN_FACTUAL, pid, 0);
    }
    if (prov) { free(prov); prov = NULL; }
    return 1;
}

/* ------------------------------------------------------------------ */
/* 8. Assumed Differences Not Different — duplicate/near-duplicate       */
/*    mention surfaces minted as distinct entities (E3.5 scope f slice 3)*/
/* ------------------------------------------------------------------ */
#define ASSUME_DIFF_THRESH 0.85f   /* near-duplicate surface boundary */

static int audit_assumed_difference(const TlKB *kb, TruthFinding *out,
                                    int cap, int *n) {
    size_t nms = 0;
    const TlFact **ms = NULL;
    int ni = 0;
    char eid[64][64], surf[64][64];
    if (!kb || !n) return 0;

    /* Collect the KB's mention bookkeeping (MentionText declarations, no
     * Prov rows): entity id + its raw surface(s). */
    ms = tl_kb_match(kb, "MentionText", NULL, 0, &nms);
    for (size_t i = 0; ms && i < nms; i++) {
        if (!ms[i] || ms[i]->n_args < 2 || !ms[i]->args[0] ||
            !ms[i]->args[1]) continue;
        if (ni >= 64) break;
        snprintf(eid[ni], sizeof(eid[0]), "%s", ms[i]->args[0]);
        snprintf(surf[ni], sizeof(surf[0]), "%s", ms[i]->args[1]);
        ni++;
    }
    if (ms) { free(ms); ms = NULL; }
    if (ni < 2) return 1;   /* no pair to compare: decline */

    for (int i = 0; i < ni; i++) {
        for (int j = i + 1; j < ni; j++) {
            if (strcmp(eid[i], eid[j]) == 0) continue;  /* same id = legal multi-surface */
            float sim = mention_sim_dice(surf[i], surf[j]);
            /* P5: this entity pair IS the judged unit — mark it either way
             * (datum = the pair, matching the finding's own arg content). */
            char pd[TRUTH_SCOPE_DATUM_CAP];
            snprintf(pd, sizeof(pd), "%s~%s", eid[i], eid[j]);
            if (sim < ASSUME_DIFF_THRESH) {
                /* Surfaces genuinely differ: "Differences Are Different". */
                truth_scope_mark(PLP_DIFFERENCES_ARE_DIFFERENT, pd, 1);
                continue;
            }
            char loc[256];
            char args[4 * 64];
            snprintf(loc, sizeof(loc),
                     "%s ('%s') ~ %s ('%s'): mention-surface similarity %.2f "
                     ">= %.2f — the same thing minted as two different entities",
                     eid[i], surf[i], eid[j], surf[j], sim, ASSUME_DIFF_THRESH);
            memset(args, 0, sizeof(args));
            snprintf(args, 64, "%s", eid[i]);
            snprintf(args + 64, 64, "%s", eid[j]);
            *n = add_finding(out, *n, cap, "Assumed Differences Not Different",
                             loc, sim, "MentionText", args, 2, "", "", 0);
            truth_scope_mark(PLP_DIFFERENCES_ARE_DIFFERENT, pd, 0);
        }
    }
    return 1;
}
/* ------------------------------------------------------------------ */
/* 6. Assumed "Identities" Not Identical — entity-equivalence collapse   */
/*    (E3.5 scope f slice 4).                                            */
/* ------------------------------------------------------------------ */
/* 7. Assumed "Similarities" Not Similar — class-membership violation   */
/*    (E3.5 scope f slice 4; arg0 authority per design §4.18).          */
/*                                                                       */
/* Signal: an entity is used in a relation's SUBJECT (arg0) slot whose   */
/* schema requires a class it does not belong to (e.g., a Location in a  */
/* Person slot). #7 owns arg0 exclusively; #14 owns arg1/time (see       */
/* audit_incorrectly_included_datum) so one physical defect fires ONE    */
/* outpoint.                                                             */
/*                                                                       */
/* Honest decline: needs a required class for arg0 (SlotClass(rel,Arg1,  */
/* C) — SchemaArg1(rel, C) is the accepted alias) AND a resolvable class */
/* for the subject id. Without either the detector declines (no mark).   */
/*                                                                       */
/* GUARD RELAXED (design §4.18, Oct 2026): the old code only judged      */
/* E-prefixed subjects (entity_class==1). Now ANY subject with a         */
/* resolvable class is judged — so a T-id or S-id in a subject slot also */
/* fires (its structural class time/source ≠ the required class). This   */
/* makes #7 the COMPLETE arg0 authority: it now catches gross subject    */
/* errors it used to decline on, and #14 no longer needs a coarse arg0   */
/* prefix check. An E-id with no EntityClass is still untyped → decline. */
/* ------------------------------------------------------------------ */
static int audit_assumed_similarities(const TlKB *kb, TruthFinding *out,
                                      int cap, int *n) {
    if (!kb || !n) return 0;

    /* One row per relation that declares an arg0 required class. Built from
     * SlotClass(rel, Arg1, C) and its alias SchemaArg1(rel, C). */
    struct { char rel[64]; char rclass[64]; } reqs[64];
    int nreq = 0;
    {
        size_t nd = 0;
        const TlFact **f = tl_kb_match(kb, "SlotClass", NULL, 0, &nd);
        for (size_t k = 0; f && k < nd && nreq < 64; k++) {
            if (f[k] && f[k]->n_args >= 3 && f[k]->args[0] && f[k]->args[1] && f[k]->args[2] &&
                strcmp(f[k]->args[1], "Arg1") == 0) {
                snprintf(reqs[nreq].rel, sizeof(reqs[nreq].rel), "%s", f[k]->args[0]);
                snprintf(reqs[nreq].rclass, sizeof(reqs[nreq].rclass), "%s", f[k]->args[2]);
                nreq++;
            }
        }
        if (f) { free(f); f = NULL; }
        f = tl_kb_match(kb, "SchemaArg1", NULL, 0, &nd);
        for (size_t k = 0; f && k < nd && nreq < 64; k++) {
            if (f[k] && f[k]->n_args >= 2 && f[k]->args[0] && f[k]->args[1]) {
                snprintf(reqs[nreq].rel, sizeof(reqs[nreq].rel), "%s", f[k]->args[0]);
                snprintf(reqs[nreq].rclass, sizeof(reqs[nreq].rclass), "%s", f[k]->args[1]);
                nreq++;
            }
        }
        if (f) { free(f); f = NULL; }
    }
    if (nreq < 1) return 1;   /* no arg0 class constraints: decline */

    for (int s = 0; s < nreq; s++) {
        const char *rel = reqs[s].rel, *rclass = reqs[s].rclass;
        size_t nf = 0;
        const TlFact **facts = tl_kb_match(kb, rel, NULL, 0, &nf);
        if (!facts) continue;

        for (size_t i = 0; i < nf; i++) {
            const TlFact *fact = facts[i];
            char eclass[64] = "";
            char loc[256];
            char args[4 * 64];
            char pd[56];

            if (!fact || fact->n_args < 2 || !fact->args[0]) continue;
            /* GUARD RELAXED: judge any subject whose class resolves (declared
             * EntityClass, or structural T/S). An untyped id (E-id with no
             * EntityClass) is not judged: no mark. */
            if (!slot_id_class(kb, fact->args[0], eclass, sizeof(eclass))) continue;

            /* Datum: the (relation, entity) pair being judged. */
            snprintf(pd, sizeof(pd), "%s~%s", rel, fact->args[0]);

            if (strcmp(eclass, rclass) == 0) {
                /* P5: the class matches the slot's constraint — "Similarities
                 * Are Similar" holds on this datum. */
                truth_scope_mark(PLP_SIMILARITIES_ARE_SIMILAR, pd, 1);
                continue;  /* matches: no finding */
            }

            snprintf(loc, sizeof(loc),
                     "%s %s: subject %s has class '%s' but relation requires '%s' — class mismatch",
                     rel, fact->args[0], fact->args[0], eclass, rclass);
            memset(args, 0, sizeof(args));
            snprintf(args, 64, "%s", fact->args[0]);
            snprintf(args + 64, 64, "%s", rel);
            *n = add_finding(out, *n, cap, "Assumed \"Similarities\" Not Similar",
                             loc, 0.85f, rel, args, 2, "", "", 0);
            /* P5: the pair WAS judged and failed — the pluspoint is violated
             * on this datum (decisive). */
            truth_scope_mark(PLP_SIMILARITIES_ARE_SIMILAR, pd, 0);
        }
        if (facts) { free(facts); facts = NULL; }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* 9. Wrong Target — the objective a record is directed at (DS 15)      */
/*    (E3.5 scope f slice 4 stub; judging logic added Sep 18, 2026.)    */
/*                                                                      */
/* Full contract (convention, judged cover, decline rule, receipts):    */
/* docs/TruthEngine_Design.md 4.11; pluspoint map 4.15.                 */
/* ------------------------------------------------------------------ */
/* STORY (skill 01 #9 canonical / standing rule — what is measured and why
 * the signal means that). Canonical: "An incorrect selection of an objective
 * to attempt or attack. Mistaken identity, mistaken purposes or goals. ...
 * Contains the element of injustice." (A window breaks; mother spanks Josie
 * Ann; but Oscar threw the ball.) The corpus declares, per relation, the
 * entity that relation's records are DIRECTED AT — the objective being
 * attempted or attacked — via `Target(rel, entity)` (the target-attribution
 * convention; several declarations for one relation are that relation's
 * objective SET). A judged record whose subject entity (its arg0, the entity
 * the assertion is predicated of) is not one of those objectives was laid at
 * the wrong door: the act or property is attributed to an entity the
 * objective does not name, which is exactly the injustice #9 names. Every
 * other detector follows the same contract, so the convention is ours to
 * emit and the outpoint is the world's. The convention form the earlier
 * draft also sketched — 3-arg `Attribution(source, target, relation)` — is
 * NOT accepted: the source dimension is not needed to judge directedness,
 * and an un-exercised branch would break the every-branch-testable rule
 * (OC-007). Path to real-data firing: extraction emits `Target(rel, entity)`
 * for goal-directed relations (an order, an investigation, a blame) when the
 * source text names the intended objective. */
static int audit_wrong_target(const TlKB *kb, TruthFinding *out,
                              int cap, int *n) {
    size_t nt = 0, nprov = 0, nd = 0;
    const TlFact **t = NULL, **prov = NULL;
    if (!kb || !n) return 0;

    /* Collect the target-attribution convention. A declaration with fewer
     * than two arguments is malformed and skipped; if NONE is well-formed
     * there is no objective to judge against: decline (0 findings, and no
     * scope mark — the record was never judged). */
    t = tl_kb_match(kb, "Target", NULL, 0, &nt);
    for (size_t i = 0; t && i < nt; i++)
        if (t[i] && t[i]->n_args >= 2 && t[i]->args[0] && t[i]->args[1]) nd++;
    if (nd < 1) { if (t) free(t); return 1; }

    /* Judge every asserted record whose relation carries a declaration.
     * Records of UNDECLARED relations are not judged (no mark): the
     * objective of that relation was never stated, so nothing is claimed
     * about its directedness. */
    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    for (size_t i = 0; prov && i < nprov; i++) {
        char pid[64] = "", rel[64] = "", a1[64] = "", expect[40] = "";
        int covered = 0, matched = 0;

        if (!prov[i] || prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;

        for (size_t k = 0; k < nt; k++)
            if (t[k] && t[k]->n_args >= 2 && t[k]->args[0] &&
                strcmp(t[k]->args[0], rel) == 0) { covered = 1; break; }
        if (!covered) continue;

        if (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1))) continue;

        /* Compare the record's subject against the relation's objective set.
         * `expect` collects the declared objectives for the finding text. */
        for (size_t k = 0; k < nt; k++) {
            if (!t[k] || t[k]->n_args < 2 || !t[k]->args[0] || !t[k]->args[1])
                continue;
            if (strcmp(t[k]->args[0], rel) != 0) continue;
            if (strcmp(t[k]->args[1], a1) == 0) matched = 1;
            if (expect[0])
                strncat(expect, "|", sizeof(expect) - strlen(expect) - 1);
            strncat(expect, t[k]->args[1],
                    sizeof(expect) - strlen(expect) - 1);
        }

        /* A subject that is not an entity id (T/S) and that no declaration
         * names is outside this check's cover: not judged, no mark (v1 judges
         * entity-valued subjects plus any subject a declaration names). */
        if (entity_class(a1) != 1 && !matched) continue;

        if (!matched) {
            char loc[160];
            char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "";
            char c_src[64] = "";
            int c_nargs = 0, c_neg = 0;
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                    c_args, sizeof(c_args), &c_nargs,
                                    c_time, sizeof(c_time), c_src,
                                    sizeof(c_src), &c_neg);
            snprintf(loc, sizeof(loc),
                     "%s %s: subject %s but declared objective is %s",
                     pid, rel, a1, expect);
            *n = add_finding(out, *n, cap, "Wrong Target", loc, 0.8f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
        }
        /* P5: a declared relation's record that reached here WAS judged —
         * "Correct Target" holds exactly when the record is directed at a
         * declared objective, and is decisive per datum. */
        truth_scope_mark(PLP_CORRECT_TARGET, pid, matched ? 1 : 0);
    }

    if (prov) free(prov);
    if (t) free(t);
    return 1;
}

/* ------------------------------------------------------------------ */
/* 6. Assumed "Identities" Not Identical — entity-equivalence collapse   */
/*    (E3.5 scope f slice 4).                                            */
/*                                                                       */
/* Signal: the KB declares two entity ids equivalent (via a SameAs fact  */
/* or an Identity convention) but also uses them as distinct — e.g.     */
/* rel(e1, x) and rel(e2, y) where e1 and e2 are the same entity.       */
/*                                                                       */
/* Honest decline: needs an identity convention (SameAs facts or an      */
/* Identity(id, canonical) declaration). Without one, the detector has   */
/* no basis to assert two ids are "the same thing" — it returns 0.      */
/* Path to detectability: extraction emits SameAs(e1, e2) facts or an    */
/* Identity convention when the source text equates two mentions.        */
/* ------------------------------------------------------------------ */
static int audit_assumed_identities(const TlKB *kb, TruthFinding *out,
                                    int cap, int *n) {
    size_t nia = 0;
    const TlFact **ia = NULL;
    char id_a[32][64], id_b[32][64];
    int ni = 0;
    int i;
    if (!kb || !n) return 0;

    /* Collect identity-equivalence pairs: SameAs(a, b) declares a and b
     * the same entity. */
    ia = tl_kb_match(kb, "SameAs", NULL, 0, &nia);
    for (i = 0; ia && i < (int)nia; i++) {
        if (!ia[i] || ia[i]->n_args < 2 || !ia[i]->args[0] ||
            !ia[i]->args[1]) continue;
        if (ni >= 32) break;
        snprintf(id_a[ni], sizeof(id_a[0]), "%s", ia[i]->args[0]);
        snprintf(id_b[ni], sizeof(id_b[0]), "%s", ia[i]->args[1]);
        ni++;
    }
    if (ia) { free(ia); ia = NULL; }
    if (ni < 1) return 1;   /* no identity convention: decline */

    /* For each declared-equivalent pair, check whether the KB also uses
     * them as distinct (both appear as arg0 of some domain relation).
     * We iterate the KB's relations directly — tl_kb_match requires a
     * relation name (NULL rel returns nothing). */
    for (i = 0; i < ni; i++) {
        size_t ca = 0, cb = 0;
        char loc[512];
        char args[4 * 64];
        char pd[TRUTH_SCOPE_DATUM_CAP];   /* P5: the judged identity pair */

        for (size_t r = 0; r < kb->n_rels; r++) {
            const TlRelation *rel = &kb->rels[r];
            /* Skip convention/declarative relations — only count domain facts.
             * Namespace (§13, Oct 13 2026) is a per-corpus identity-prefix
             * declaration; its arg (the namespace token) is not an entity. */
            if (strcmp(rel->name, "SameAs") == 0 ||
                strcmp(rel->name, "MentionText") == 0 ||
                strcmp(rel->name, "Mention") == 0 ||
                strcmp(rel->name, "DocText") == 0 ||
                strcmp(rel->name, "EntityClass") == 0 ||
                strcmp(rel->name, "SchemaArg1") == 0 ||
                strcmp(rel->name, "SlotClass") == 0 ||
                strcmp(rel->name, "SchemaArg2") == 0 ||
                strcmp(rel->name, "SchemaTime") == 0 ||
                strcmp(rel->name, "SourceRank") == 0 ||
                strcmp(rel->name, "SourceTime") == 0 ||
                strcmp(rel->name, "RelReq") == 0 ||
                strcmp(rel->name, "TierAbove") == 0 ||
                strcmp(rel->name, "Importance") == 0 ||
                strcmp(rel->name, "ExpectedWindow") == 0 ||
                strcmp(rel->name, "Target") == 0 ||
                strcmp(rel->name, "Before") == 0 ||
                strcmp(rel->name, "BeforeC") == 0 ||
                strcmp(rel->name, "RelationEq") == 0 ||
                strcmp(rel->name, "ValueExclusive") == 0 ||
                strcmp(rel->name, "Namespace") == 0 ||
                strcmp(rel->name, "Prov") == 0 ||
                strcmp(rel->name, "ProvSrc") == 0 ||
                strcmp(rel->name, "ProvRel") == 0 ||
                strcmp(rel->name, "ProvArg1") == 0 ||
                strcmp(rel->name, "ProvArg2") == 0 ||
                strcmp(rel->name, "ProvTime") == 0 ||
                strcmp(rel->name, "ProvNeg") == 0 ||
                strcmp(rel->name, "ProvEnd") == 0)
                continue;
            for (size_t j = 0; j < rel->n_facts; j++) {
                const TlFact *f = &rel->facts[j];
                if (f->n_args < 1 || !f->args[0]) continue;
                if (strcmp(f->args[0], id_a[i]) == 0) ca++;
                if (strcmp(f->args[0], id_b[i]) == 0) cb++;
            }
        }
        if (ca == 0 || cb == 0) {
            /* P5: the pair IS judged (a SameAs declaration exists and both
             * ids were counted across the KB's domain relations) and neither
             * is used as a distinct subject — the declared identity is
             * respected, so "Identities Are Identical" holds. */
            snprintf(pd, sizeof(pd), "%s~%s", id_a[i], id_b[i]);
            truth_scope_mark(PLP_IDENTITIES_ARE_IDENTICAL, pd, 1);
            continue;   /* not used as distinct */
        }

        snprintf(loc, sizeof(loc),
                 "%s ~ %s: declared equivalent but both used as distinct "
                 "(%d vs %d arg0 occurrences) — the same entity minted twice",
                 id_a[i], id_b[i], (int)ca, (int)cb);
        memset(args, 0, sizeof(args));
        snprintf(args, 64, "%s", id_a[i]);
        snprintf(args + 64, 64, "%s", id_b[i]);
        *n = add_finding(out, *n, cap, "Assumed \"Identities\" Not Identical",
                         loc, 0.9f, "SameAs", args, 2, "", "", 0);
        snprintf(pd, sizeof(pd), "%s~%s", id_a[i], id_b[i]);
        truth_scope_mark(PLP_IDENTITIES_ARE_IDENTICAL, pd, 0);
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* 5. Altered Importance — prominence vs actual significance           */
/*    (E3.5 scope g, Sep 9, 2026).                                     */
/* Canonical (skills/01 #5): "an importance shifted from its actual    */
/* relative importance, up or down; a number of things of different    */
/* importances assigned a monotone of importance." Audit §6 sketch:    */
/* "weighted above/below its corpus-typical importance; monotone       */
/* weighting of unlike things; structural proxies (evidence            */
/* position/coverage)."                                                */
/* v1 is STRUCTURAL and label-free (the KB's own content).             */
/*   Channel R (repetition): # of Prov rows citing the EXACT same      */
/*     (rel, arg1, arg2) tuple FROM THE SAME SOURCE. A source          */
/*     repeating its own assertion = the report giving the datum       */
/*     prominence. Cross-source repetition is CORROBORATION (a         */
/*     Desirable signal), never prominence.                            */
/*   Channel C (coverage): how much of the corpus's own text (DocText) */
/*     attests the datum's content tokens — the same machinery as      */
/*     grounding (#13), used RELATIVELY (vs the datum's siblings)      */
/*     instead of against an absolute threshold.                       */
/*   Path U (up-shift / hype): p(t) >= 3 AND p(t) >= 3 * T(rel),       */
/*     T(rel) = the relation's median same-source repetition (>= 1).   */
/*   Path D (down-shift / buried): DocText present AND (declared       */
/*     Importance MAJOR OR >= 2 covered siblings) AND                  */
/*     coverage(t) < 0.5 AND <= 0.5 * cov_typ AND cov_typ >= 0.5.      */
/*     "declared MAJOR" resolves the tier in the declared order        */
/*     (imp_is_major, memo §4 path 5): scalar L1..L2 unchanged, a      */
/*     named tier at/above L1; below L1 or incomparable declines.      */
/*   Path M (monotone flattening): declared Importance on >= 2         */
/*     relations whose median same-source repetition is                */
/*     indistinguishable (|dT| <= 1) and >= 3 within the pair, AND     */
/*     whose importances are CLEARLY DIFFERENT. Scalars: level span    */
/*     >= 2 (byte-identical to the pre-tier engine). Named tiers:      */
/*     strictly ordered in the tier graph (tier_cmp LT/GT); EQUAL or   */
/*     INCOMPARABLE declines. Fires ONE finding per flattened pair.    */
/* Honest declines: no source-attributed asserted facts; no DocText    */
/* (Path D); no baseline (single-tuple relation, no declared           */
/* Importance AND no covered siblings); an Importance token that is    */
/* neither a scalar nor an orderable named tier. A missing             */
/* prerequisite is a corpus gap, not a signal (standing rule); the     */
/* path that would make it fire on more corpora is the upstream        */
/* `Importance(rel, L)` convention (same family as SourceRank/RelReq). */
/* Confidence 0.6 floor (canon: Medium — weighting is subjective),     */
/* rising with the repetition ratio on Path U.                         */
/* ------------------------------------------------------------------ */
#define IMP_TUP_CAP 512
#define IMP_U_MIN     3.0f  /* same-source repetitions needed to call it hype */
#define IMP_RATIO     3.0f  /* prominence multiplier vs the relation's median */
#define IMP_COV_TYP   0.5f  /* sibling coverage must be real for a "burial"   */
#define IMP_COV_FLR   0.5f  /* buried datum's own coverage is below this      */
#define IMP_LEVEL_MAJOR 2   /* Importance L1..L2 are "major" (L1 highest)     */

typedef struct {
    char rel[64], a1[64], a2[64];
    char srcs[8][64];
    int  cnt[8];
    int  ns;
    double cov;              /* Channel C coverage of this tuple (-1 = n/a) */
    int  n_content;          /* content tokens the coverage was computed on  */
} ImpTuple;

static ImpTuple *imp_find_or_add(ImpTuple *ts, int *nt, const char *rel,
                                 const char *a1, const char *a2) {
    int i;
    for (i = 0; i < *nt; i++)
        if (strcmp(ts[i].rel, rel) == 0 && strcmp(ts[i].a1, a1) == 0 &&
            strcmp(ts[i].a2, a2) == 0)
            return &ts[i];
    if (*nt >= IMP_TUP_CAP) return NULL;
    ImpTuple *t = &ts[(*nt)++];
    memset(t, 0, sizeof(*t));
    snprintf(t->rel, sizeof(t->rel), "%s", rel);
    snprintf(t->a1, sizeof(t->a1), "%s", a1);
    if (a2[0]) snprintf(t->a2, sizeof(t->a2), "%s", a2);
    t->cov = -1.0;
    return t;
}

static void imp_count_src(ImpTuple *t, const char *src) {
    int i;
    for (i = 0; i < t->ns; i++)
        if (strcmp(t->srcs[i], src) == 0) { t->cnt[i]++; return; }
    if (t->ns < 8) {
        snprintf(t->srcs[t->ns], sizeof(t->srcs[0]), "%s", src);
        t->cnt[t->ns] = 1;
        t->ns++;
    }
}

static int imp_is_meta(const char *rel) {
    return strncmp(rel, "Prov", 4) == 0 ||
           strcmp(rel, "Mention") == 0 ||
           strcmp(rel, "Before") == 0 ||
           strcmp(rel, "BeforeC") == 0;
}

static int imp_tuple_max(const ImpTuple *t) {
    int m = 0;
    for (int i = 0; i < t->ns; i++)
        if (t->cnt[i] > m) m = t->cnt[i];
    return m;
}

/* Per-relation typical prominence: median same-source repetition. */
static int imp_relation_median(const ImpTuple *ts, int nt, const char *rel) {
    int vals[IMP_TUP_CAP], nv = 0, i, k;
    for (i = 0; i < nt; i++) {
        if (strcmp(ts[i].rel, rel) != 0) continue;
        if (nv >= IMP_TUP_CAP) break;
        vals[nv++] = imp_tuple_max(&ts[i]);
    }
    if (nv == 0) return 1;
    for (i = 1; i < nv; i++) {           /* insertion sort (tiny n) */
        int v = vals[i];
        for (k = i - 1; k >= 0 && vals[k] > v; k--) vals[k + 1] = vals[k];
        vals[k + 1] = v;
    }
    return vals[nv / 2];                 /* upper median for even n */
}

/* Fill the finding claim-content fields for a tuple (first enclosing Prov
 * row's content). Returns 1 if found; the caller falls back to rel-only. */
static int imp_claim_content(const TlKB *kb, const ImpTuple *t,
                             char *rel, size_t rel_cap,
                             char *args, size_t args_cap, int *n_args,
                             char *time, size_t time_cap,
                             char *src, size_t src_cap, int *neg) {
    size_t npp = 0;
    int found = 0;
    const TlFact **pp = tl_kb_match(kb, "Prov", NULL, 0, &npp);
    for (size_t k = 0; pp && k < npp; k++) {
        char pid[64], rrel[64], a1[64], a2[64];
        if (!pp[k] || pp[k]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", pp[k]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rrel, sizeof(rrel))) continue;
        if (strcmp(rrel, t->rel) != 0) continue;
        if (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1))) continue;
        if (strcmp(a1, t->a1) != 0) continue;
        a2[0] = '\0';
        (void)prov_val(kb, "ProvArg2", pid, a2, sizeof(a2));
        if (strcmp(a2, t->a2) != 0) continue;
        found = claim_content_from_prov(kb, pid, rel, rel_cap, args, args_cap,
                                        n_args, time, time_cap, src, src_cap,
                                        neg);
        break;
    }
    if (pp) { free(pp); pp = NULL; }
    return found;
}

/* Is a relation's declared Importance tier "major" — the Path D attribution
 * gate (OC-008 discipline)? Resolves the tier in the declared tier order
 * (memo §4 path 5):
 *   - scalar L<n>: L1..L2 (IMP_LEVEL_MAJOR) — the top two bands of the fixed
 *     5-band scale. BYTE-IDENTICAL to the pre-tier engine.
 *   - named tier: "major" iff it stands AT OR ABOVE the top scalar band L1
 *     in the declared order (tier_cmp GT/EQ). A named tier above the highest
 *     standard level is unambiguously among the most important; one BELOW L1,
 *     or INCOMPARABLE with it (no declared path — a typo'd or unordered tier),
 *     is NOT asserted major. This is the honest reading: an open-ended named
 *     order has no fixed "top 2 bands" to threshold against, so we anchor to
 *     the one absolute reference the scale defines (L1) rather than invent a
 *     band count. A corpus that wants a different major-threshold declares the
 *     TierAbove edges that place its tiers relative to L1. */
static int imp_is_major(const TlKB *kb, const char *lv) {
    int L = level_of(lv);
    if (L > 0) return L <= IMP_LEVEL_MAJOR;         /* scalar: top two bands */
    int cmp = tier_cmp(kb, lv, "L1");               /* named: above top scalar */
    return (cmp == TIER_GT || cmp == TIER_EQ);
}

/* Is a declared Importance value Path-M-eligible — a scalar level (L<n>) or a
 * named-tier identifier (letter/underscore-led, the intake's token domain)?
 * Anything else (a bare numeral, a digit/symbol-led token) is malformed and
 * skipped — a corpus gap, not a signal. This preserves the pre-tier engine's
 * "level_of(lv) <= 0 ⇒ skip" for malformed values while ADDING named tiers;
 * an all-scalar corpus passes exactly the same relations as before (every
 * value is a scalar, so the named branch never triggers) — byte-identical. */
static int imp_tier_valid(const char *lv) {
    if (!lv || !lv[0]) return 0;
    if (level_of(lv) > 0) return 1;
    char c = lv[0];
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static int audit_altered_importance(const TlKB *kb, TruthFinding *out,
                                    int cap, int *n) {
    ImpTuple ts[IMP_TUP_CAP];
    int nt = 0, i, j;
    size_t nprov = 0;
    const TlFact **prov = NULL;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov || nprov == 0) { if (prov) free(prov); return 1; }

    /* Channel R — group asserted facts by exact tuple and source. Rows
     * without a source are conventions/declarations (not report data)
     * and cannot distinguish repetition from corroboration: excluded. */
    for (size_t k = 0; prov && k < nprov; k++) {
        char pid[64], rel[64], src[64], a1[64], a2[64];
        if (!prov[k] || prov[k]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[k]->args[0]);
        if (prov_is_neg(kb, pid)) continue;
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;
        if (imp_is_meta(rel)) continue;
        if (!prov_val(kb, "ProvSrc", pid, src, sizeof(src))) continue;
        if (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1))) continue;
        a2[0] = '\0';
        (void)prov_val(kb, "ProvArg2", pid, a2, sizeof(a2));
        ImpTuple *t = imp_find_or_add(ts, &nt, rel, a1, a2);
        if (!t) break;
        imp_count_src(t, src);
    }
    if (prov) { free(prov); prov = NULL; }
    if (nt == 0) return 1;   /* nothing asserted with a source: decline */

    /* Channel C — per-tuple DocText coverage (relative prominence). */
    {
        TokBag docbag, content;
        memset(&docbag, 0, sizeof(docbag));
        size_t ndoc = 0;
        const TlFact **docs = tl_kb_match(kb, "DocText", NULL, 0, &ndoc);
        for (size_t k = 0; docs && k < ndoc; k++) {
            if (!docs[k] || docs[k]->n_args < 2 || !docs[k]->args[1]) continue;
            char toks[GROUND_TOK_CAP][24];
            int tn = text_tokens(docs[k]->args[1], toks, GROUND_TOK_CAP);
            for (int q = 0; q < tn; q++) bag_add(&docbag, toks[q]);
        }
        if (docs) { free(docs); docs = NULL; }
        if (docbag.n > 0) {
            for (i = 0; i < nt; i++) {
                memset(&content, 0, sizeof(content));
                {
                    char rt[GROUND_TOK_CAP][24];
                    int tn = text_tokens(ts[i].rel, rt, GROUND_TOK_CAP);
                    for (int q = 0; q < tn; q++) bag_add(&content, rt[q]);
                }
                for (int ai = 0; ai < 2; ai++) {
                    const char *arg = (ai == 0) ? ts[i].a1 : ts[i].a2;
                    if (!arg[0]) continue;
                    size_t nsurf = 0;
                    const TlFact **ms =
                        tl_kb_match(kb, "MentionText", NULL, 0, &nsurf);
                    for (size_t k = 0; ms && k < nsurf; k++) {
                        if (!ms[k] || ms[k]->n_args < 2) continue;
                        if (strcmp(ms[k]->args[0], arg) != 0) continue;
                        char st[GROUND_TOK_CAP][24];
                        int sn = text_tokens(ms[k]->args[1], st, GROUND_TOK_CAP);
                        for (int q = 0; q < sn; q++) bag_add(&content, st[q]);
                    }
                    if (ms) { free(ms); ms = NULL; }
                }
                int both = 0;
                for (int q = 0; q < content.n; q++)
                    if (bag_covers_sem(&docbag, content.tok[q])) both++;
                if (content.n > 0) {
                    ts[i].cov = (double)both / (double)content.n;
                    ts[i].n_content = content.n;
                }
            }
        }
    }

    /* ---- Path U — up-shift (hyper-prominence) ---- */
    for (i = 0; i < nt; i++) {
        int p = imp_tuple_max(&ts[i]);
        int T = imp_relation_median(ts, nt, ts[i].rel);
        char impd[TRUTH_SCOPE_DATUM_CAP];   /* P5: judged tuple key */
        snprintf(impd, sizeof(impd), "%s(%s,%s)", ts[i].rel, ts[i].a1, ts[i].a2);
        if (p < (int)IMP_U_MIN) continue;   /* not prominent: not judged */
        if ((float)p < IMP_RATIO * (float)T) {
            /* Prominent, but within the relation's own norm: its prominence
             * matches its importance — the pluspoint holds on this tuple. */
            truth_scope_mark(PLP_CORRECT_RELATIVE_IMPORTANCE, impd, 1);
            continue;
        }
        {
            char loc[192];
            char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
            int c_nargs = 0, c_neg = 0;
            if (!imp_claim_content(kb, &ts[i], c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time),
                                   c_src, sizeof(c_src), &c_neg))
                snprintf(c_rel, sizeof(c_rel), "%s", ts[i].rel);
            snprintf(loc, sizeof(loc),
                     "up-shift: %s(%s, %s) cited %d times by one source vs "
                     "relation-typical %d — hyper-prominence",
                     ts[i].rel, ts[i].a1, ts[i].a2, p, T);
            float conf = 0.6f + 0.4f * (1.0f - IMP_U_MIN / (float)p);
            if (conf > 0.95f) conf = 0.95f;
            *n = add_finding(out, *n, cap, "Altered Importance", loc, conf,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            truth_scope_mark(PLP_CORRECT_RELATIVE_IMPORTANCE, impd, 0);
        }
    }

    /* ---- Path D — down-shift (buried datum) ---- */
    {
        int has_doc = 0;
        for (i = 0; i < nt; i++)
            if (ts[i].cov >= 0.0) { has_doc = 1; break; }
        if (has_doc) {
            for (i = 0; i < nt; i++) {
                if (ts[i].cov < 0.0) continue;
                if (ts[i].cov >= IMP_COV_FLR) continue;   /* already covered */
                /* Sibling coverage context: median over the relation's
                 * OTHER tuples that HAVE coverage. */
                double sibs[IMP_TUP_CAP];
                int nsib = 0, k;
                for (j = 0; j < nt; j++) {
                    if (j == i) continue;
                    if (strcmp(ts[j].rel, ts[i].rel) != 0) continue;
                    if (ts[j].cov < 0.0) continue;
                    if (nsib < IMP_TUP_CAP) sibs[nsib++] = ts[j].cov;
                }
                if (nsib == 0) continue;   /* no siblings: no baseline */
                for (k = 1; k < nsib; k++) {   /* insertion sort */
                    double v = sibs[k];
                    int m;
                    for (m = k - 1; m >= 0 && sibs[m] > v; m--) sibs[m + 1] = sibs[m];
                    sibs[m + 1] = v;
                }
                double typ = (nsib % 2) ? sibs[nsib / 2]
                                        : (sibs[nsib / 2 - 1] + sibs[nsib / 2]) / 2.0;
                if (typ < IMP_COV_TYP) continue;   /* text covers nothing: #13, not D */
                if (ts[i].cov > 0.5 * typ) continue;
                /* Attribution gate (OC-008 discipline): declared-major OR
                 * >= 2 well-covered siblings makes "buried" specific.
                 * "declared major" resolves the Importance tier in the tier
                 * order (imp_is_major — memo §4 path 5): scalar L1..L2
                 * unchanged, a named tier at/above L1, else declines. */
                char lv[8];
                int declared_major = 0;
                if (pair_val(kb, "Importance", ts[i].rel, lv, sizeof(lv))) {
                    declared_major = imp_is_major(kb, lv);
                }
                int two_covered = 0;
                for (k = 0; k < nsib; k++)
                    if (sibs[k] >= IMP_COV_TYP) two_covered++;
                if (!declared_major && two_covered < 2) continue;
                {
                    char loc[192];
                    char c_rel[64] = "", c_args[4*64] = "", c_time[64] = "", c_src[64] = "";
                    int c_nargs = 0, c_neg = 0;
                    if (!imp_claim_content(kb, &ts[i], c_rel, sizeof(c_rel),
                                           c_args, sizeof(c_args), &c_nargs,
                                           c_time, sizeof(c_time),
                                           c_src, sizeof(c_src), &c_neg))
                        snprintf(c_rel, sizeof(c_rel), "%s", ts[i].rel);
                    snprintf(loc, sizeof(loc),
                             "down-shift: %s(%s, %s) text coverage %.2f vs "
                             "relation-typical %.2f (%s%s) — buried datum",
                             ts[i].rel, ts[i].a1, ts[i].a2, ts[i].cov, typ,
                             declared_major ? "declared major; " : "",
                             two_covered >= 2 ? "siblings covered" : "");
                    *n = add_finding(out, *n, cap, "Altered Importance", loc,
                                     0.6f, c_rel, c_args, c_nargs, c_time,
                                     c_src, c_neg);
                }
            }
        }
    }

    /* ---- Path M — monotone flattening ---- */
    {
        char mrel[2][64], mlv[2][32];
        int  mn = 0, mT[2];
        for (i = 0; i < nt && mn < 2; i++) {
            char lv[32];
            if (!pair_val(kb, "Importance", ts[i].rel, lv, sizeof(lv))) continue;
            if (!imp_tier_valid(lv)) continue;   /* scalar OR named tier */
            int seen = 0;
            for (j = 0; j < mn; j++)
                if (strcmp(mrel[j], ts[i].rel) == 0) { seen = 1; break; }
            if (seen) continue;
            snprintf(mrel[mn], sizeof(mrel[0]), "%s", ts[i].rel);
            snprintf(mlv[mn], 32, "%s", lv);
            mT[mn] = imp_relation_median(ts, nt, ts[i].rel);
            mn++;
        }
        for (i = 0; i < mn; i++) {
            for (j = i + 1; j < mn; j++) {
                int dT = (mT[i] > mT[j]) ? mT[i] - mT[j] : mT[j] - mT[i];
                if (dT > 1 || mT[i] < (int)IMP_U_MIN) continue;
                int Li = level_of(mlv[i]), Lj = level_of(mlv[j]);
                char loc[256];
                if (Li > 0 && Lj > 0) {
                    /* Both scalar: numeric span (byte-identical to the
                     * pre-tier engine — same gate, same message). */
                    int span = (Li > Lj) ? Li - Lj : Lj - Li;
                    if (span < 2) continue;
                    snprintf(loc, sizeof(loc),
                             "monotone: %s(L%d) and %s(L%d) both at median "
                             "repetition %d despite declared levels — different "
                             "importances weighed equally (flattening)",
                             mrel[i], Li, mrel[j], Lj, mT[i]);
                } else {
                    /* At least one named tier: order by the declared tier
                     * graph (tier_cmp — memo §4 path 5). "Clearly different
                     * importance" = strictly ordered (comparable, not equal).
                     * EQUAL tiers are not different; an INCOMPARABLE pair
                     * (no declared path — a typo'd or unordered tier) DECLINES
                     * — an undefined order is a corpus gap, not a signal. */
                    int cmp = tier_cmp(kb, mlv[i], mlv[j]);
                    if (cmp != TIER_LT && cmp != TIER_GT) continue;
                    snprintf(loc, sizeof(loc),
                             "monotone: %s(%s) and %s(%s) both at median "
                             "repetition %d despite declared importances — "
                             "different importances weighed equally (flattening)",
                             mrel[i], mlv[i], mrel[j], mlv[j], mT[i]);
                }
                *n = add_finding(out, *n, cap, "Altered Importance", loc,
                                 0.6f, "", "", 0, "", "", 0);
                return 1;
            }
        }
    }

    return 1;
}

/* ------------------------------------------------------------------ */
/* Provenance-chain audit family (§4.1a backlog) — implementations    */
/* Data layer (SourceTime + floor rows) shipped Oct 6, 2026.          */
/* ------------------------------------------------------------------ */

/* (D) Per-claim "when did it happen?" — chain-aware timing with
 * per-layer basis annotation. For each Prov record, traces fact →
 * ProvSrc → SourceTime → timeline ordinal. Flags claims with no time
 * information at any provenance layer. */
int audit_provenance_chain(const TlKB *kb, TruthFinding *out,
                                  int cap, int *n) {
    size_t nprov = 0;
    const TlFact **prov = NULL;
    TimeLine tl;
    int i;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    timeline_build(kb, &tl);
    if (!tl.ok) { free(prov); return 1; } /* cyclic timeline: decline */

    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "", source[64] = "";
        char t_fact[64] = "", t_source[64] = "";
        char loc[256];
        char c_rel[64] = "", c_args[4 * 64] = "", c_time[64] = "", c_src[64] = "";
        int c_nargs = 0, c_neg = 0;
        int has_fact_time = 0, has_source_time = 0;

        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;

        /* Claim content for the finding */
        claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                               c_args, sizeof(c_args), &c_nargs,
                               c_time, sizeof(c_time), c_src, sizeof(c_src),
                               &c_neg);

        /* Layer 1: fact time (ProvTime on the record) */
        has_fact_time = prov_val(kb, "ProvTime", pid, t_fact, sizeof(t_fact));

        /* Layer 2: source time (SourceTime(source, T) via ProvSrc) */
        has_source_time = prov_val(kb, "ProvSrc", pid, source, sizeof(source));
        if (has_source_time) {
            has_source_time = pair_val(kb, "SourceTime", source, t_source,
                                       sizeof(t_source));
        }

        /* No time information at any layer: the claim's time is unknown. */
        if (!has_fact_time && !has_source_time) {
            snprintf(loc, sizeof(loc),
                     "%s: when did it happen? — no time at any provenance "
                     "layer (no ProvTime on fact, no SourceTime on source %s)",
                     pid, source);
            *n = add_finding(out, *n, cap, "Provenance Chain", loc, 0.8f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
            continue;
        }

        /* Fact time present but unorderable in the Before chain. */
        if (has_fact_time && timeline_ordinal(&tl, t_fact) < 0) {
            snprintf(loc, sizeof(loc),
                     "%s: fact time %s not orderable in Before chain",
                     pid, t_fact);
            *n = add_finding(out, *n, cap, "Provenance Chain", loc, 0.8f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
        }
    }

    free(prov);
    return 1;
}

/* (D2) Fact-time audit — datable fact with unorderable time.
 * For each SchemaTime-declared relation record whose ProvTime exists but
 * is not orderable in the Before chain. Distinct from Dropped Time (#3):
 * #3 checks MISSING ProvTime (with majority heuristic); D2 requires an
 * explicit SchemaTime declaration and checks ORDERABILITY of present
 * ProvTime values. */
int audit_fact_time(const TlKB *kb, TruthFinding *out,
                           int cap, int *n) {
    size_t nprov = 0;
    const TlFact **prov = NULL;
    TimeLine tl;
    int i;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    timeline_build(kb, &tl);
    if (!tl.ok) { free(prov); return 1; }

    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "", t_fact[64] = "";
        char loc[256];
        char c_rel[64] = "", c_args[4 * 64] = "", c_time[64] = "", c_src[64] = "";
        int c_nargs = 0, c_neg = 0;
        long ord;

        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;

        /* Require explicit SchemaTime declaration (no majority heuristic). */
        if (!rel_declared_1arg(kb, "SchemaTime", rel)) continue;

        /* Record must HAVE ProvTime (missing ProvTime is Dropped Time's
         * domain; D2 checks ORDERABILITY of present values). */
        if (!prov_val(kb, "ProvTime", pid, t_fact, sizeof(t_fact))) continue;

        ord = timeline_ordinal(&tl, t_fact);
        if (ord < 0) {
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time), c_src, sizeof(c_src),
                                   &c_neg);
            snprintf(loc, sizeof(loc),
                     "%s: datable fact %s(%s) has unorderable time %s",
                     pid, rel, c_args, t_fact);
            *n = add_finding(out, *n, cap, "Fact Time", loc, 0.9f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
        }
    }

    free(prov);
    return 1;
}

/* (D3) Nested provenance — per-layer times on one record.
 * For each Prov record carrying both ProvTime and a source, checks
 * consistency: the fact's time should not precede the source's active
 * time (SourceTime). Declines when either time is absent. */
int audit_nested_provenance(const TlKB *kb, TruthFinding *out,
                                   int cap, int *n) {
    size_t nprov = 0;
    const TlFact **prov = NULL;
    TimeLine tl;
    int i;
    if (!kb || !n) return 0;

    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    if (!prov) return 0;

    timeline_build(kb, &tl);
    if (!tl.ok) { free(prov); return 1; }

    for (i = 0; i < (int)nprov; i++) {
        char pid[64] = "", rel[64] = "", source[64] = "";
        char t_fact[64] = "", t_source[64] = "";
        char loc[256];
        char c_rel[64] = "", c_args[4 * 64] = "", c_time[64] = "", c_src[64] = "";
        int c_nargs = 0, c_neg = 0;
        long ord_fact, ord_source;
        int has_fact_time, has_source, has_source_time;

        if (prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (!prov_val(kb, "ProvRel", pid, rel, sizeof(rel))) continue;

        /* Layer 1: fact time */
        has_fact_time = prov_val(kb, "ProvTime", pid, t_fact, sizeof(t_fact));
        /* Layer 2: source */
        has_source = prov_val(kb, "ProvSrc", pid, source, sizeof(source));
        /* Layer 3: source active time */
        has_source_time = has_source &&
                          pair_val(kb, "SourceTime", source, t_source,
                                   sizeof(t_source));

        /* Need both fact time and source time to compare layers. */
        if (!has_fact_time || !has_source_time) continue;

        ord_fact = timeline_ordinal(&tl, t_fact);
        ord_source = timeline_ordinal(&tl, t_source);
        if (ord_fact < 0 || ord_source < 0) continue; /* unorderable: decline */

        /* Fact time precedes source's active time: nested provenance conflict. */
        if (ord_fact < ord_source) {
            claim_content_from_prov(kb, pid, c_rel, sizeof(c_rel),
                                   c_args, sizeof(c_args), &c_nargs,
                                   c_time, sizeof(c_time), c_src, sizeof(c_src),
                                   &c_neg);
            snprintf(loc, sizeof(loc),
                     "%s: nested provenance conflict — fact at %s precedes "
                     "source %s's active time %s",
                     pid, t_fact, source, t_source);
            *n = add_finding(out, *n, cap, "Nested Provenance", loc, 0.85f,
                             c_rel, c_args, c_nargs, c_time, c_src, c_neg);
        }
    }

    free(prov);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Target 11 — leave-one-out detector mask (evaluation only)             */
/* Disabling a name turns off every detector call that emits findings    */
/* with that outpoint name; default state is all detectors enabled.      */
/* ------------------------------------------------------------------ */
#define TRUTH_DET_OFF_CAP 32
static char g_det_off[TRUTH_DET_OFF_CAP][40];
static int g_det_off_n = 0;

void truth_engine_clear_disabled_detectors(void) { g_det_off_n = 0; }

void truth_engine_disable_detector(const char *name) {
    if (!name || !name[0] || g_det_off_n >= TRUTH_DET_OFF_CAP) return;
    for (int i = 0; i < g_det_off_n; i++)
        if (strcmp(g_det_off[i], name) == 0) return;
    snprintf(g_det_off[g_det_off_n], sizeof(g_det_off[0]), "%.39s", name);
    g_det_off_n++;
}

static int det_on(const char *name) {
    for (int i = 0; i < g_det_off_n; i++)
        if (strcmp(g_det_off[i], name) == 0) return 0;
    return 1;
}

int truth_engine_audit(const TlKB *kb, TruthFinding *out, int cap, int *n_out) {
    int n = 0;
    if (!kb || !n_out) return 0;
    *n_out = 0;

    /* Run each outpoint check. Truncate if we exceed cap (findings beyond
     * cap are silently dropped; n_out reflects what was written). */
    if (det_on("Omitted Data")) audit_omitted_data(kb, out, cap, &n);
    if (det_on("Dropped Time")) audit_dropped_time(kb, out, cap, &n);
    if (det_on("Added Time")) audit_added_time(kb, out, cap, &n);
    if (det_on("Altered Sequence")) audit_altered_sequence(kb, out, cap, &n);
    if (det_on("Contrary Facts")) audit_contrary_facts(kb, out, cap, &n);
    if (det_on("Wrong Source")) audit_wrong_source(kb, out, cap, &n);
    if (det_on("Incorrectly Included Datum")) audit_incorrectly_included_datum(kb, out, cap, &n);
    if (det_on("Added Inapplicable Data")) audit_ungrounded_assertion(kb, out, cap, &n);
    if (det_on("Assumed Differences Not Different")) audit_assumed_difference(kb, out, cap, &n);
    if (det_on("Assumed \"Identities\" Not Identical")) audit_assumed_identities(kb, out, cap, &n);
    if (det_on("Assumed \"Similarities\" Not Similar")) audit_assumed_similarities(kb, out, cap, &n);
    if (det_on("Wrong Target")) audit_wrong_target(kb, out, cap, &n);
    if (det_on("Altered Importance")) audit_altered_importance(kb, out, cap, &n);
    if (det_on("Provenance Chain")) audit_provenance_chain(kb, out, cap, &n);
    if (det_on("Fact Time")) audit_fact_time(kb, out, cap, &n);
    if (det_on("Nested Provenance")) audit_nested_provenance(kb, out, cap, &n);
    if (det_on("Falsehood")) audit_falsehood(kb, out, cap, &n);

    *n_out = (n < cap) ? n : cap;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Claim-aware audit entry point (E3.5 scope d)                          */
/* Runs the evidence-side detectors OVER THE EVIDENCE KB ONLY (the     */
/* claim is NOT injected as a fact, so evidence-side detectors never     */
/* see it), then runs the 2 claim-side detectors over the claim.         */
/* ------------------------------------------------------------------ */
int truth_engine_audit_claim(const TlKB *kb, const TruthClaim *claim,
                             TruthFinding *out, int cap, int *n_out) {
    int n = 0;
    if (!kb || !claim || !n_out) return 0;
    *n_out = 0;

    /* Evidence-side pass (identical to truth_engine_audit). */
    if (det_on("Omitted Data")) audit_omitted_data(kb, out, cap, &n);
    if (det_on("Dropped Time")) audit_dropped_time(kb, out, cap, &n);
    if (det_on("Added Time")) audit_added_time(kb, out, cap, &n);
    if (det_on("Altered Sequence")) audit_altered_sequence(kb, out, cap, &n);
    if (det_on("Wrong Source")) audit_wrong_source(kb, out, cap, &n);
    if (det_on("Incorrectly Included Datum")) audit_incorrectly_included_datum(kb, out, cap, &n);
    if (det_on("Added Inapplicable Data")) audit_ungrounded_assertion(kb, out, cap, &n);
    if (det_on("Assumed Differences Not Different")) audit_assumed_difference(kb, out, cap, &n);
    if (det_on("Assumed \"Identities\" Not Identical")) audit_assumed_identities(kb, out, cap, &n);
    if (det_on("Assumed \"Similarities\" Not Similar")) audit_assumed_similarities(kb, out, cap, &n);
    if (det_on("Wrong Target")) audit_wrong_target(kb, out, cap, &n);
    if (det_on("Altered Importance")) audit_altered_importance(kb, out, cap, &n);
    if (det_on("Provenance Chain")) audit_provenance_chain(kb, out, cap, &n);
    if (det_on("Fact Time")) audit_fact_time(kb, out, cap, &n);
    if (det_on("Nested Provenance")) audit_nested_provenance(kb, out, cap, &n);

    /* Claim-side pass: the claim enters the audit view as a distinct
     * participant (source "the claim"). Contrary Facts (unresolved
     * coexistence) and Falsehood (attribution against a validated
     * reference) fire when the evidence ADDRESSES the claim; Omitted Data
     * (scope e) fires constructively when the evidence DOES NOT — it
     * characterizes the missing datum, changes no verdicts, and must run
     * AFTER the other two (it declines when they fired). */
    if (det_on("Contrary Facts")) audit_claim_contrary_facts(kb, claim, out, cap, &n);
    if (det_on("Contrary Facts")) audit_value_exclusive(kb, claim, out, cap, &n);
    if (det_on("Falsehood")) audit_claim_falsehood(kb, claim, out, cap, &n);
    if (det_on("Omitted Data")) audit_claim_omitted_data(kb, claim, out, cap, &n);
    if (det_on("Contrary Facts")) audit_contrary_facts(kb, out, cap, &n);
    if (det_on("Falsehood")) audit_falsehood(kb, out, cap, &n);

    *n_out = (n < cap) ? n : cap;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Findings → verdict derivation (E3.5 scope f slice 2, design §4.7)    */
/* ------------------------------------------------------------------ */

/* Does the finding list flag the exact (rel, args) tuple as ungrounded
 * ("Added Inapplicable Data")? The finding's claim-content fields carry
 * the flagged assertion's relation/args (claim_content_from_prov). */
static int tuple_flagged_ungrounded(const TruthFinding *fs, int nfs,
                                    const char *rel, const char *a1,
                                    const char *a2, int two_arg) {
    if (!fs) return 0;
    for (int i = 0; i < nfs; i++) {
        if (strcmp(fs[i].outpoint, "Added Inapplicable Data") != 0) continue;
        if (strcmp(fs[i].relation, rel) != 0) continue;
        if (fs[i].n_args != (two_arg ? 2 : 1)) continue;
        if (strcmp(fs[i].args[0], a1) != 0) continue;
        if (two_arg && strcmp(fs[i].args[1], a2) != 0) continue;
        return 1;
    }
    return 0;
}

/* Rule-1 evidence, shared by the v1 amendment and the v2 derivation:
 * count the provenance rows backing the exact claim tuple (non-negated
 * rows) and how many of those the finding list flags as ungrounded. */
static void tuple_prov_attestation(const TlKB *kb, const TruthClaim *claim,
                                   const TruthFinding *findings, int n_findings,
                                   int *n_rows, int *n_flagged) {
    int two_arg = (claim->n_args >= 2 && claim->args[1][0]);
    size_t nprov = 0;
    const TlFact **prov;
    *n_rows = 0;
    *n_flagged = 0;
    prov = tl_kb_match(kb, "Prov", NULL, 0, &nprov);
    for (size_t i = 0; prov && i < nprov; i++) {
        char pid[64], rrel[64], ra1[64], ra2[64];
        if (!prov[i] || prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (prov_is_neg(kb, pid)) continue;  /* negated rows: exempt */
        if (!prov_val(kb, "ProvRel", pid, rrel, sizeof(rrel))) continue;
        if (strcmp(rrel, claim->relation) != 0) continue;
        if (!prov_val(kb, "ProvArg1", pid, ra1, sizeof(ra1))) continue;
        if (strcmp(ra1, claim->args[0]) != 0) continue;
        if (two_arg) {
            if (!prov_val(kb, "ProvArg2", pid, ra2, sizeof(ra2))) continue;
            if (strcmp(ra2, claim->args[1]) != 0) continue;
        } else {
            /* 1-arg claim: a 2-arg Prov row is a different tuple shape. */
            if (prov_val(kb, "ProvArg2", pid, ra2, sizeof(ra2))) continue;
        }
        (*n_rows)++;
        if (tuple_flagged_ungrounded(findings, n_findings, claim->relation,
                                     claim->args[0],
                                     two_arg ? claim->args[1] : NULL, two_arg))
            (*n_flagged)++;
    }
    if (prov) free(prov);
}

/* Does the KB carry a corpus-text layer (grounding's prerequisite)? */
static int kb_has_doctext(const TlKB *kb) {
    size_t n = 0;
    const TlFact **f = tl_kb_match(kb, "DocText", NULL, 0, &n);
    if (f) free(f);
    return n > 0;
}


int truth_engine_derive_verdict(const TlKB *kb, const TruthClaim *claim,
                                const char *structural_verdict,
                                const TruthFinding *findings, int n_findings,
                                char *out_verdict, int out_cap) {
    int n_rows = 0, n_flagged = 0;
    if (!kb || !claim || !structural_verdict || !out_verdict || out_cap <= 0)
        return 0;
    snprintf(out_verdict, out_cap, "%s", structural_verdict);

    /* Rule 1 amends SUPPORT only. */
    if (strcmp(structural_verdict, "SUPPORTS") != 0) return 0;

    tuple_prov_attestation(kb, claim, findings, n_findings, &n_rows, &n_flagged);

    if (n_rows > 0 && n_flagged == n_rows) {
        /* Rule 1 — attested support: every provenance row backing the exact
         * claim tuple is flagged ungrounded. Trusting it would let the
         * extraction's echo confirm itself (OC-010): demote to UNKNOWN.
         * Absence of attestation is not contradiction — never REFUTES. */
        snprintf(out_verdict, out_cap, "UNKNOWN");
        return 1;
    }
    return 0;
}

/* Findings -> verdict derivation v2: the outpoint-first direction
 * (design §4.7). Pass 1 lets the claim-side findings DECIDE — the
 * high-resolution classification is the basis; pass 2 records that the
 * detectors declined and which evidence geometry carried the verdict.
 * See the API contract for the full basis-code table.
 *
 * PASS 1 (confidence-weighted): among ALL claim-side findings matching ANY
 * rule, pick the one with the highest confidence. Rule precedence
 * (Falsehood > Contrary Facts > Omitted Data) is the tiebreaker only.
 * This replaces the previous first-match-by-rule-order behavior which
 * ignored finding.confidence and let a low-confidence Falsehood (0.8) beat
 * a high-confidence Omitted Data (1.0).
 */
int truth_engine_derive_verdict_ex(const TlKB *kb, const TruthClaim *claim,
                                   const char *structural_verdict,
                                   const char *structural_reason,
                                   const TruthFinding *findings, int n_findings,
                                   TruthVerdictDerivation *out) {
    int i;
    const char *reason = (structural_reason && structural_reason[0])
                         ? structural_reason : "claim-side detectors declined";
    if (!kb || !claim || !structural_verdict || !out) return 0;
    memset(out, 0, sizeof(*out));
    snprintf(out->verdict, sizeof(out->verdict), "%s", structural_verdict);

    /* Pass 1 — a claim-side finding decides. Confidence-weighted selection:
     * iterate all findings matching any rule; highest confidence wins.
     * Rule precedence (Falsehood > Contrary Facts > Omitted Data) breaks ties.
     */
    typedef struct { const char *op; const char *basis; const char *verdict; } Rule;
    static const Rule rules[] = {
        { "Falsehood",      "claim_falsehood",      "REFUTES" },
        { "Contrary Facts", "claim_contrary_facts", "REFUTES" },
        { "Omitted Data",   "no_record_decides",    "UNKNOWN" },
    };
    int best_rule = -1, best_finding = -1;
    float best_conf = -1.0f;

    if (findings && n_findings > 0) {
        for (size_t r = 0; r < sizeof(rules) / sizeof(rules[0]); r++) {
            for (i = 0; i < n_findings; i++) {
                if (strcmp(findings[i].source, "the claim") != 0) continue;
                if (strcmp(findings[i].outpoint, rules[r].op) != 0) continue;
                if (findings[i].confidence > best_conf) {
                    best_conf = findings[i].confidence;
                    best_rule = (int)r;
                    best_finding = i;
                }
            }
        }
    }

    if (best_rule >= 0) {
        const Rule *sel = &rules[best_rule];
        snprintf(out->verdict, sizeof(out->verdict), "%s", sel->verdict);
        snprintf(out->basis, sizeof(out->basis), "%s", sel->basis);
        snprintf(out->detail, sizeof(out->detail), "%.170s",
                 findings[best_finding].location);
        out->findings_judged = 1;
        goto done;
    }

    /* Pass 2 — the claim-side detectors declined: the verdict rests on the
     * evidence geometry the caller measured, and the basis NAMES that. */
    if (strcmp(structural_verdict, "SUPPORTS") == 0) {
        int n_rows = 0, n_flagged = 0;
        tuple_prov_attestation(kb, claim, findings, n_findings, &n_rows, &n_flagged);
        if (n_rows > 0 && n_flagged == n_rows) {
            /* Rule 1 (OC-010): circular support — the extraction echoed the
             * claim into its own evidence. Never REFUTES. */
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->basis, sizeof(out->basis), "attestation_gap_support");
            snprintf(out->detail, sizeof(out->detail),
                     "rule 1 (OC-010): all %d provenance row(s) for the exact "
                     "tuple are flagged ungrounded", n_rows);
            out->findings_judged = 1;
        } else if (n_rows == 0) {
            snprintf(out->basis, sizeof(out->basis), "rule_derived_support");
            snprintf(out->detail, sizeof(out->detail),
                     "no provenance row backs the exact tuple (rule-derived "
                     "support is not attestability-checkable)");
        } else if (kb_has_doctext(kb)) {
            snprintf(out->basis, sizeof(out->basis), "attested_support");
            snprintf(out->detail, sizeof(out->detail),
                     "%d of %d provenance row(s) unflagged; corpus text present",
                     n_rows - n_flagged, n_rows);
            out->findings_judged = 1;
        } else {
            snprintf(out->basis, sizeof(out->basis), "structural_support");
            snprintf(out->detail, sizeof(out->detail),
                     "grounding not judged (no corpus text): %d provenance "
                     "row(s)", n_rows);
        }
    } else if (strcmp(structural_verdict, "REFUTES") == 0) {
        snprintf(out->basis, sizeof(out->basis), "structural_refutes");
        snprintf(out->detail, sizeof(out->detail), "%.170s", reason);
    } else {
        snprintf(out->basis, sizeof(out->basis), "structural_absent");
        snprintf(out->detail, sizeof(out->detail), "%.170s", reason);
    }

done:
    out->changed = (strcmp(out->verdict, structural_verdict) != 0);
    return 1;
}

/* ======================================================================== */
/* Cross-vocabulary claim bridging (design §10, open edge)                  */
/* ------------------------------------------------------------------ */
/* A claim may be written in natural-language surfaces (e.g.              */
/* `WonState(Donald Trump, Michigan)`) while the KB stores minted ids     */
/* (e.g. `WonState(time_E02, time_E45)` with `MentionText(time_E02,       */
/* "Donald Trump")`). Without bridging, the structural engine can never    */
/* match the claim to the KB fact — every such claim returns UNKNOWN.     */
/*                                                                          */
/* This layer resolves claim argument surfaces to KB entity ids via       */
/* `MentionText(e, surface)` declarations, using the shared               */
/* `mention_sim_dice` bigram-Dice kernel (threshold 0.85, same as the     */
/* #8 Assumed Differences detector). A surface that is already a KB id    */
/* (shape `E\d+`/`T\d+`/`S\d+`/`P\d+`/`D\d+`) is NOT bridged — it is      */
/* already resolved.                                                      */
/*                                                                          */
/* Honest-decline contract: bridging returns 0 (no match) when:           */
/*   - no `MentionText` declarations exist in the KB,                     */
/*   - no surface scores >= threshold,                                    */
/*   - the top score is tied between two+ entities (ambiguous — do not    */
/*      guess).                                                           */
/* Bridging never mutates the claim; it produces a resolved mapping that  */
/* callers (e.g. truth_verify.c) use to re-check the structural verdict.  */
/* ======================================================================== */

/* Returns 1 if `s` has the shape of a bare minted id (one capital letter
 * E/T/S/P/D followed by one+ digits, whole token). Such strings are already
 * KB ids and must not be bridged. Mirrors truth_verify.c's
 * token_is_bare_minted_id / prog_find_bare_id discipline. */
static int cv_is_bare_minted_id(const char *s) {
    if (!s || s[0] == '\0') return 0;
    if (s[0] < 'A' || s[0] > 'Z') return 0;          /* first char must be a letter */
    if (s[0] != 'E' && s[0] != 'T' && s[0] != 'S' &&
        s[0] != 'P' && s[0] != 'D') return 0;         /* only id namespaces */
    const char *p = s + 1;
    if (*p == '\0') return 0;                         /* need at least one digit */
    while (*p) {
        if (*p < '0' || *p > '9') return 0;           /* rest must be digits */
        p++;
    }
    return 1;
}

/* Resolve ONE claim argument surface to KB entity ids via MentionText.
 * Scans all `MentionText(e, surface)` declarations, scores each surface
 * against `claim_surface` with mention_sim_dice, and writes matches with
 * sim >= threshold. Returns the number of matches written (0 = decline).
 * Declines (returns 0) when the top score is tied between two+ entities —
 * bridging must be precise, never guess. Cap bounds matches[] writes. */
static int cv_resolve_surface(const TlKB *kb, const char *claim_surface,
                              TruthEntityMatch *matches, int cap,
                              float threshold) {
    size_t nsurf = 0;
    const TlFact **ms = NULL;
    int n_match = 0;
    float best_sim = 0.0f;
    int best_count = 0;

    if (!kb || !claim_surface || !matches || cap <= 0) return 0;
    if (cv_is_bare_minted_id(claim_surface)) return 0; /* already a KB id */

    ms = tl_kb_match(kb, "MentionText", NULL, 0, &nsurf);
    if (!ms || nsurf == 0) { if (ms) free(ms); return 0; } /* no declarations: decline */

    for (size_t k = 0; ms && k < nsurf; k++) {
        if (!ms[k] || ms[k]->n_args < 2 || !ms[k]->args[0] || !ms[k]->args[1])
            continue;
        if (ms[k]->args[1][0] == '\0') continue;
        float sim = mention_sim_dice(claim_surface, ms[k]->args[1]);
        if (sim < threshold) continue;
        if (n_match < cap) {
            snprintf(matches[n_match].surface, sizeof(matches[n_match].surface),
                     "%s", claim_surface);
            snprintf(matches[n_match].entity_id, sizeof(matches[n_match].entity_id),
                     "%s", ms[k]->args[0]);
            matches[n_match].sim = sim;
            n_match++;
        }
        if (sim > best_sim + 1e-6f) {
            best_sim = sim;
            best_count = 1;
        } else if (sim >= best_sim - 1e-6f && sim <= best_sim + 1e-6f) {
            best_count++;
        }
    }
    if (ms) { free(ms); ms = NULL; }

    if (n_match == 0) return 0;
    if (best_count > 1) return 0;                    /* ambiguous top score: decline */
    return n_match;
}

/* Resolve ALL claim argument surfaces that are not already KB ids.
 * Writes one TruthEntityMatch per arg surface that resolves (one match per
 * surface — the top-scoring entity). Returns the number of surfaces that
 * resolved. Args that are bare minted ids are skipped (already resolved).
 * Threshold 0.85 default. Callers use the returned matches to build a
 * bridged claim (entity ids substituted for natural-language surfaces). */
int truth_claim_bridge(const TlKB *kb, const TruthClaim *claim,
                       TruthEntityMatch *matches, int cap,
                       float threshold) {
    int n_resolved = 0;
    int i;

    if (!kb || !claim || !matches || cap <= 0) return 0;
    if (threshold <= 0.0f) threshold = 0.85f;        /* default: match #8's bar */
    if (threshold > 1.0f) threshold = 1.0f;

    for (i = 0; i < claim->n_args && i < 4; i++) {
        const char *arg = claim->args[i];
        if (arg[0] == '\0') continue;                /* empty arg: nothing to bridge */
        if (cv_is_bare_minted_id(arg)) continue;     /* already a KB id */

        TruthEntityMatch local[8];
        int n = cv_resolve_surface(kb, arg, local, 8, threshold);
        if (n > 0) {
            /* Take the single best match (cv_resolve_surface guarantees
             * no tie at top score when it returns > 0). */
            snprintf(matches[n_resolved].surface, sizeof(matches[n_resolved].surface),
                     "%s", local[0].surface);
            snprintf(matches[n_resolved].entity_id, sizeof(matches[n_resolved].entity_id),
                     "%s", local[0].entity_id);
            matches[n_resolved].sim = local[0].sim;
            n_resolved++;
            if (n_resolved >= cap) break;
        }
    }
    return n_resolved;
}

/* ------------------------------------------------------------------ */
/* Word-level lexicon (program Target 2)                                */
/* ------------------------------------------------------------------ */

/* Claim atom canonical key (program Target 3, 2027-01-01). Predicate plus
 * "__" plus the first named slot label that is not a core slot
 * (subject/object/time). Same atomizer as Python truth_ingest.atom_key().
 * No non-core slot -> the predicate alone (Target 13 pair key Born__in =
 * atom Born with slot in). */
void truth_atom_key(const char *pred, const char *const *slot_labels,
                    int n_slots, char *out, size_t cap) {
    char atom[64];
    size_t n = 0;
    int prev_us = 1;
    const char *label = NULL;
    if (!out || cap == 0) return;
    if (!pred) pred = "";
    for (int i = 0; i < n_slots; i++) {
        const char *s = slot_labels ? slot_labels[i] : NULL;
        if (!s || !s[0]) continue;
        if (strcmp(s, "subject") == 0 || strcmp(s, "object") == 0 ||
            strcmp(s, "time") == 0) continue;
        label = s;
        break;
    }
    if (!label) { snprintf(out, cap, "%s", pred); return; }
    for (const char *p = label; *p && n < sizeof(atom) - 1; p++) {
        unsigned char c = (unsigned char)*p;
        if (isalnum(c)) { atom[n++] = (char)tolower(c); prev_us = 0; }
        else if (!prev_us) { atom[n++] = '_'; prev_us = 1; }
    }
    while (n > 0 && atom[n - 1] == '_') n--;
    atom[n] = '\0';
    if (n == 0) snprintf(out, cap, "%s", pred);
    else snprintf(out, cap, "%s__%s", pred, atom);
}

static void lex_upper(const char *in, char *out, size_t cap) {
    size_t i = 0;
    if (cap == 0) return;
    if (!in) in = "";
    for (; in[i] && i + 1 < cap; i++)
        out[i] = (char)toupper((unsigned char)in[i]);
    out[i] = '\0';
}

/* Parse an N-token such as A3 or P2 into its integer value. Returns 0 on a
 * malformed token. */
static int lex_ntoken(const char *s) {
    return (s && s[0]) ? atoi(s + 1) : 0;
}

int truth_lexicon_load(const char *path, TlKB *lex, char *err, size_t err_cap) {
    char *src;
    TlProgram prog;

    if (err && err_cap) err[0] = '\0';
    if (!path || !lex) {
        if (err && err_cap) snprintf(err, err_cap, "lexicon: null path or KB");
        return 0;
    }
    src = tl_file_read_all(path);
    if (!src) {
        if (err && err_cap)
            snprintf(err, err_cap, "lexicon: cannot read %s", path);
        return 0;
    }
    prog = tl_parse(src);
    free(src);
    if (!tl_program_ok(&prog)) {
        if (err && err_cap)
            snprintf(err, err_cap, "lexicon parse error line %zu: %s",
                     tl_program_error_line(&prog), tl_program_error(&prog));
        tl_program_free(&prog);
        return 0;
    }
    tl_kb_init(lex);
    tl_kb_load(lex, &prog);
    tl_program_free(&prog);
    if (!lex->ok) {
        if (err && err_cap)
            snprintf(err, err_cap, "lexicon load error: %s", lex->err);
        tl_kb_free(lex);
        return 0;
    }
    return 1;
}

int truth_lexicon_lookup(const TlKB *lex, const char *word, TruthLexEntry *out) {
    char upper[64];
    const char *pat[3];
    const TlFact **f;
    size_t n = 0;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!lex || !word || !word[0]) return 0;
    lex_upper(word, upper, sizeof(upper));

    /* Word form -> lemma and class. tl_kb_match needs the full arity
     * pattern with NULL wildcards. */
    pat[0] = upper; pat[1] = NULL; pat[2] = NULL;
    f = tl_kb_match(lex, "LexWord", pat, 3, &n);
    if (!f || n == 0 || f[0]->n_args < 3) { free(f); return 0; }
    snprintf(out->lemma, sizeof(out->lemma), "%.31s", f[0]->args[1]);
    snprintf(out->word_class, sizeof(out->word_class), "%.15s", f[0]->args[2]);
    free(f);

    /* Lemma -> predicate frame (predicate symbol is the uppercase lemma). */
    pat[0] = out->lemma; pat[1] = NULL; pat[2] = NULL;
    f = tl_kb_match(lex, "LexFrame", pat, 3, &n);
    if (f && n > 0 && f[0]->n_args >= 3) {
        snprintf(out->pred, sizeof(out->pred), "%.31s", f[0]->args[0]);
        out->arity = lex_ntoken(f[0]->args[1]);
        out->has_time = strcmp(f[0]->args[2], "TIME") == 0;
    }
    free(f);

    /* Frame slots, placed at their 1-based positions. */
    if (out->pred[0]) {
        pat[0] = out->pred; pat[1] = NULL; pat[2] = NULL;
        f = tl_kb_match(lex, "LexSlot", pat, 3, &n);
        for (size_t i = 0; f && i < n; i++) {
            int pos;
            if (f[i]->n_args < 3) continue;
            pos = lex_ntoken(f[i]->args[1]);
            if (pos < 1 || pos > TRUTH_LEX_SLOT_MAX) continue;
            snprintf(out->slots[pos - 1], sizeof(out->slots[pos - 1]),
                     "%.*s", TRUTH_LEX_SLOT_LABEL_CAP - 1, f[i]->args[2]);
            if (pos > out->n_slots) out->n_slots = pos;
        }
        free(f);
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Word-level atom matching (program Target 5, 2027-01-01)              */
/* ------------------------------------------------------------------ */

static int atom_ci_eq(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int atom_is_fused(const char *s) {
    int humps = 0;
    if (!s || !s[0] || strchr(s, '_')) return 0;
    for (const char *p = s; *p; ) {
        unsigned char c = (unsigned char)*p;
        if (isupper(c)) {
            humps++;
            while (isupper((unsigned char)*p)) p++;
            while (islower((unsigned char)*p)) p++;
        } else if (islower(c)) {
            humps++;
            while (islower((unsigned char)*p)) p++;
        } else if (isdigit(c)) {
            while (isdigit((unsigned char)*p)) p++;
        } else {
            return 0;
        }
    }
    return humps > 1;
}

static int atom_ident_ok(const char *s) {
    if (!s || !s[0]) return 0;
    if (!(isalpha((unsigned char)s[0]) || s[0] == '_')) return 0;
    for (const char *p = s; *p; p++)
        if (!(isalnum((unsigned char)*p) || *p == '_')) return 0;
    return 1;
}

static int atom_const_ok(const char *s) {
    if (!s || !s[0] || atom_is_fused(s)) return 0;
    for (const char *p = s; *p; p++)
        if (!(isalnum((unsigned char)*p) || *p == '_')) return 0;
    return 1;
}

static char *atom_trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n-1])) s[--n] = '\0';
    return s;
}

static int atom_parse_slots(TruthAtom *out, const char *raw, char *err, size_t cap) {
    char buf[512];
    char *p;
    if (!raw || !raw[0] || strcmp(raw, "-") == 0) return 1;
    snprintf(buf, sizeof(buf), "%s", raw);
    p = buf;
    while (p && *p) {
        char *semi = strchr(p, ';');
        char *eq, *lab, *val;
        if (semi) *semi = '\0';
        p = atom_trim(p);
        if (*p) {
            eq = strchr(p, '=');
            if (!eq) { if (err) snprintf(err, cap, "slot %s is not label=value", p); return 0; }
            *eq = '\0';
            lab = atom_trim(p); val = atom_trim(eq + 1);
            if (!atom_ident_ok(lab)) { if (err) snprintf(err, cap, "bad slot label %s", lab); return 0; }
            if (strcmp(val, "-") != 0 && !atom_const_ok(val)) {
                if (err) snprintf(err, cap, atom_is_fused(val) ? "fused name rejected" : "bad slot value %s", val);
                return 0;
            }
            if (out->n_slots >= TRUTH_ATOM_MAX_SLOTS) { if (err) snprintf(err, cap, "too many slots"); return 0; }
            snprintf(out->slots[out->n_slots].label, TRUTH_ATOM_LABEL_CAP, "%s", lab);
            snprintf(out->slots[out->n_slots].value, TRUTH_ATOM_VALUE_CAP, "%s", val);
            out->n_slots++;
        }
        p = semi ? semi + 1 : NULL;
    }
    return 1;
}

static int atom_parse_mods(TruthAtom *out, const char *raw, char *err, size_t cap) {
    char buf[512];
    char *p;
    if (!raw || !raw[0] || strcmp(raw, "-") == 0) return 1;
    snprintf(buf, sizeof(buf), "%s", raw);
    p = buf;
    while (p && *p) {
        char *semi = strchr(p, ';');
        char *at, *eq, *pred, *slot, *val;
        if (semi) *semi = '\0';
        p = atom_trim(p);
        if (*p) {
            at = strchr(p, '@'); eq = strchr(p, '=');
            if (!at || !eq || at > eq) { if (err) snprintf(err, cap, "modifier %s is not PRED@slot=value", p); return 0; }
            *at = '\0'; *eq = '\0';
            pred = atom_trim(p); slot = atom_trim(at + 1); val = atom_trim(eq + 1);
            if (!atom_ident_ok(pred) || atom_is_fused(pred)) { if (err) snprintf(err, cap, "fused name rejected"); return 0; }
            if (!atom_ident_ok(slot)) { if (err) snprintf(err, cap, "bad modifier slot %s", slot); return 0; }
            if (strcmp(val, "-") != 0 && !atom_const_ok(val)) {
                if (err) snprintf(err, cap, atom_is_fused(val) ? "fused name rejected" : "bad modifier value %s", val);
                return 0;
            }
            if (out->n_mods >= TRUTH_ATOM_MAX_MODS) { if (err) snprintf(err, cap, "too many modifiers"); return 0; }
            snprintf(out->mods[out->n_mods].pred, sizeof(out->mods[out->n_mods].pred), "%s", pred);
            snprintf(out->mods[out->n_mods].slot, TRUTH_ATOM_LABEL_CAP, "%s", slot);
            snprintf(out->mods[out->n_mods].value, TRUTH_ATOM_VALUE_CAP, "%s", val);
            out->n_mods++;
        }
        p = semi ? semi + 1 : NULL;
    }
    return 1;
}

int truth_atom_parse_fields(TruthAtom *out, const char *pred, const char *arity,
                            const char *slots, const char *time,
                            const char *mods, const char *sense,
                            char *err, size_t err_cap) {
    int a;
    if (err && err_cap) err[0] = '\0';
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!pred || !pred[0]) { if (err) snprintf(err, err_cap, "predicate absent"); return 0; }
    if (atom_is_fused(pred)) { if (err) snprintf(err, err_cap, "fused name rejected"); return 0; }
    if (!atom_ident_ok(pred)) { if (err) snprintf(err, err_cap, "unknown word"); return 0; }
    if (!arity || !arity[0]) { if (err) snprintf(err, err_cap, "no frame fit"); return 0; }
    a = atoi(arity);
    if (a < 1) { if (err) snprintf(err, err_cap, "no frame fit"); return 0; }
    snprintf(out->pred, sizeof(out->pred), "%s", pred);
    out->arity = a;
    if (!atom_parse_slots(out, slots, err, err_cap)) return 0;
    if (!atom_parse_mods(out, mods, err, err_cap)) return 0;
    if (time && time[0] && strcmp(time, "-") != 0) {
        if (!atom_const_ok(time)) { if (err) snprintf(err, err_cap, atom_is_fused(time) ? "fused name rejected" : "bad time value"); return 0; }
        snprintf(out->time, sizeof(out->time), "%s", time);
    }
    if (sense && sense[0] && strcmp(sense, "-") != 0) {
        if (!atom_ident_ok(sense)) { if (err) snprintf(err, err_cap, "no sense"); return 0; }
        snprintf(out->sense, sizeof(out->sense), "%s", sense);
    }
    return 1;
}

static int atom_value_matches(const TlKB *kb, const char *claim, const char *factarg) {
    size_t n = 0;
    const TlFact **f;
    const char *pat[2];
    if (!claim || !factarg) return 0;
    if (strcmp(claim, factarg) == 0 || atom_ci_eq(claim, factarg)) return 1;
    if (!kb) return 0;
    pat[0] = (char *)claim; pat[1] = (char *)factarg;
    f = tl_kb_match(kb, "SameAs", pat, 2, &n);
    if (n > 0) { free(f); return 1; }
    if (f) free(f);
    pat[0] = (char *)factarg; pat[1] = (char *)claim;
    f = tl_kb_match(kb, "SameAs", pat, 2, &n);
    if (n > 0) { free(f); return 1; }
    if (f) free(f);
    pat[0] = (char *)factarg; pat[1] = NULL;
    f = tl_kb_match(kb, "MentionText", pat, 2, &n);
    for (size_t i = 0; f && i < n; i++) {
        if (f[i] && f[i]->n_args >= 2 && f[i]->args[1] &&
            (atom_ci_eq(claim, f[i]->args[1]) ||
             mention_sim_dice(claim, f[i]->args[1]) >= 0.85f)) {
            free(f); return 1;
        }
    }
    if (f) free(f);
    return 0;
}

static int atom_lex_sense_count(const TlKB *lex, const char *lemma, const char *sense) {
    const char *pat[3];
    size_t n = 0;
    const TlFact **f;
    if (!lex) return -1;
    pat[0] = sense ? sense : NULL;
    pat[1] = lemma;
    pat[2] = NULL;
    f = tl_kb_match(lex, "LexSense", pat, 3, &n);
    if (f) free(f);
    return (int)n;
}

static void atom_key_candidates(const TruthAtom *atom, const TruthLexEntry *le,
                                char keys[3][96], int *nkeys) {
    char labels[TRUTH_ATOM_MAX_SLOTS][TRUTH_ATOM_LABEL_CAP];
    const char *labs[TRUTH_ATOM_MAX_SLOTS];
    int nl = 0, i;
    char canon[32];
    *nkeys = 0;
    for (i = 0; i < atom->n_slots && nl < TRUTH_ATOM_MAX_SLOTS; i++) {
        snprintf(labels[nl], TRUTH_ATOM_LABEL_CAP, "%s", atom->slots[i].label);
        labs[nl] = labels[nl];
        nl++;
    }
    truth_atom_key(atom->pred, labs, nl, keys[(*nkeys)++], 96);
    if (le && le->pred[0]) {
        size_t k;
        for (k = 0; le->pred[k] && k + 1 < sizeof(canon); k++)
            canon[k] = (k == 0) ? (char)toupper((unsigned char)le->pred[k])
                                : (char)tolower((unsigned char)le->pred[k]);
        canon[k] = '\0';
        if (*nkeys < 3) {
            char k2[96];
            truth_atom_key(canon, labs, nl, k2, sizeof(k2));
            if (strcmp(k2, keys[0]) != 0 && *nkeys < 3) snprintf(keys[(*nkeys)++], 96, "%s", k2);
            if (*nkeys < 3) {
                char k3[96];
                truth_atom_key(le->pred, labs, nl, k3, sizeof(k3));
                if (strcmp(k3, keys[0]) != 0 &&
                    (*nkeys < 2 || strcmp(k3, keys[1]) != 0)) snprintf(keys[(*nkeys)++], 96, "%s", k3);
            }
        }
    }
}

static int atom_relation_exists(const TlKB *kb, const char *key) {
    size_t n = 0;
    const TlFact **f;
    if (!kb || !key || !key[0]) return 0;
    f = tl_kb_match(kb, key, NULL, 0, &n);
    if (f) free(f);
    if (n > 0) return 1;
    n = 0;
    f = tl_kb_match_neg(kb, key, NULL, 0, 1, &n);
    if (f) free(f);
    return n > 0;
}

static int atom_find_record_time(const TlKB *kb, const char *relkey,
                                 const TlFact *fact, char *out, size_t cap) {
    size_t n = 0, i;
    const TlFact **prov = tl_kb_match(kb, "Prov", NULL, 0, &n);
    int found = 0;
    for (i = 0; prov && i < n; i++) {
        char pid[64], pr[64], a1[64], a2[64], tv[64];
        if (!prov[i] || prov[i]->n_args < 1) continue;
        snprintf(pid, sizeof(pid), "%s", prov[i]->args[0]);
        if (prov_is_neg(kb, pid)) continue;
        if (!prov_val(kb, "ProvRel", pid, pr, sizeof(pr))) continue;
        if (strcmp(pr, relkey) != 0) continue;
        if (fact->n_args >= 1 && (!prov_val(kb, "ProvArg1", pid, a1, sizeof(a1)) ||
            !atom_value_matches(kb, fact->args[0], a1))) continue;
        if (fact->n_args >= 2 && (!prov_val(kb, "ProvArg2", pid, a2, sizeof(a2)) ||
            !atom_value_matches(kb, fact->args[1], a2))) continue;
        if (prov_val(kb, "ProvTime", pid, tv, sizeof(tv))) {
            snprintf(out, cap, "%s", tv);
            found = 1;
            break;
        }
    }
    if (prov) free(prov);
    return found;
}

static int atom_time_compatible(const TlKB *kb, const TruthAtom *atom,
                                const char *relkey, const char *record_time,
                                char *reason, size_t rcap) {
    const char *t = atom->time;
    TimeLine tl;
    long lo = 0, hi = 0;
    int declared = 0, o1, o2;
    if (!record_time || !record_time[0]) { snprintf(reason, rcap, "time absent"); return 0; }
    if (!t || !t[0] || strcmp(t, "-") == 0) { snprintf(reason, rcap, "time absent"); return 0; }
    if (atom_ci_eq(t, record_time)) return 1;
    if (atom_ci_eq(t, "past") || atom_ci_eq(t, "present") ||
        atom_ci_eq(t, "present_perfect") || atom_ci_eq(t, "future")) return 1;
    if (atom_value_matches(kb, t, record_time)) return 1;
    timeline_build(kb, &tl);
    {
        size_t ne = 0, k;
        const TlFact **ef = tl_kb_match(kb, "ExpectedWindow", NULL, 0, &ne);
        for (k = 0; ef && k < ne; k++) {
            if (ef[k] && ef[k]->n_args == 3 && ef[k]->args[0] &&
                strcmp(ef[k]->args[0], relkey) == 0) {
                int ok1, ok2;
                long a = tok_window_int(ef[k]->args[1], &ok1);
                long b = tok_window_int(ef[k]->args[2], &ok2);
                if (ok1 && ok2) { lo = a; hi = b; declared = 1; break; }
            }
        }
        if (ef) free(ef);
    }
    o1 = (int)timeline_ordinal(&tl, t);
    o2 = (int)timeline_ordinal(&tl, record_time);
    if (declared && o1 >= 0 && o2 >= 0) {
        long span = o1 > o2 ? o1 - o2 : o2 - o1;
        if (span >= lo && span <= hi) return 1;
    }
    snprintf(reason, rcap, "time conflict");
    return 0;
}

static int atom_modifier_present(const TlKB *kb, const TruthAtomMod *mod) {
    const char *keys[2];
    char k2[96];
    int nk = 0, ki;
    if (!kb || !mod || !mod->pred[0]) return 0;
    if (strcmp(mod->value, "-") == 0) return 1;
    if (strcmp(mod->slot, "time") == 0) return 1;
    keys[nk++] = mod->pred;
    snprintf(k2, sizeof(k2), "%s__%s", mod->pred, mod->slot);
    keys[nk++] = k2;
    for (ki = 0; ki < nk; ki++) {
        size_t n = 0, i;
        const TlFact **f = tl_kb_match_neg(kb, keys[ki], NULL, 0, 0, &n);
        for (i = 0; f && i < n; i++) {
            if (f[i] && f[i]->n_args >= 1 && f[i]->args[0] &&
                atom_value_matches(kb, mod->value, f[i]->args[0])) {
                free(f); return 1;
            }
        }
        if (f) free(f);
    }
    return 0;
}

int truth_atom_match(const TlKB *kb, const TlKB *lex, const TruthAtom *atom,
                     int functional, int negated, TruthAtomResult *out) {
    TruthLexEntry le;
    int has_lex = 0, non_time = 0, has_time = 0;
    char frame_lab[TRUTH_ATOM_MAX_SLOTS][TRUTH_ATOM_LABEL_CAP];
    const char *frame_val[TRUTH_ATOM_MAX_SLOTS];
    char keys[3][96];
    int nkeys = 0, ki, ai;
    int saw_rel = 0, saw_tuple = 0, time_absent = 0, time_conflict = 0;
    int has_pos = 0, has_neg = 0, has_conflict = 0;
    char why[128] = "slot absent";
    if (!kb || !atom || !out) return 0;
    memset(out, 0, sizeof(*out));
    memset(&le, 0, sizeof(le));
    if (lex) {
        if (!truth_lexicon_lookup(lex, atom->pred, &le)) {
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->reason, sizeof(out->reason), "unknown word");
            out->declined = 1; return 1;
        }
        if (!le.pred[0]) {
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->reason, sizeof(out->reason), "predicate absent");
            out->declined = 1; return 1;
        }
        has_lex = 1;
        if (le.arity != atom->arity) {
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->reason, sizeof(out->reason), "no frame fit");
            out->declined = 1; return 1;
        }
    }
    has_time = atom->time[0] ? 1 : 0;
    if (has_lex) {
        int senses = atom_lex_sense_count(lex, le.lemma, NULL);
        if (atom->sense[0]) {
            if (atom_lex_sense_count(lex, le.lemma, atom->sense) < 1) {
                snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
                snprintf(out->reason, sizeof(out->reason), "no sense");
                out->declined = 1; return 1;
            }
        } else if (senses > 1) {
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->reason, sizeof(out->reason), "no sense");
            out->declined = 1; return 1;
        }
        has_time = has_time || le.has_time;
        for (int i = 0; i < le.n_slots && non_time < TRUTH_ATOM_MAX_SLOTS; i++) {
            if (strcmp(le.slots[i], "time") == 0) continue;
            snprintf(frame_lab[non_time], TRUTH_ATOM_LABEL_CAP, "%s", le.slots[i]);
            non_time++;
        }
    } else {
        for (int i = 0; i < atom->n_slots && non_time < TRUTH_ATOM_MAX_SLOTS; i++) {
            snprintf(frame_lab[non_time], TRUTH_ATOM_LABEL_CAP, "%s", atom->slots[i].label);
            non_time++;
        }
    }
    if (non_time == 0) {
        snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
        snprintf(out->reason, sizeof(out->reason), "slot absent");
        out->declined = 1; return 1;
    }
    for (int i = 0; i < non_time; i++) {
        int label_present = 0;
        frame_val[i] = NULL;
        for (int j = 0; j < atom->n_slots; j++) {
            if (strcmp(atom->slots[j].label, frame_lab[i]) == 0) {
                label_present = 1;
                if (strcmp(atom->slots[j].value, "-") != 0) {
                    frame_val[i] = atom->slots[j].value;
                    break;
                }
            }
        }
        /* A slot label with value "-" is UNCONSTRAINED (wildcard): the
         * claim does not fix that frame slot. A frame slot the claim does
         * not name at all is still absent. */
        if (!label_present) {
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->reason, sizeof(out->reason), "slot absent");
            out->declined = 1; return 1;
        }
    }
    for (int i = 0; i < atom->n_slots; i++) {
        int known = 0;
        for (int j = 0; j < non_time; j++)
            if (strcmp(atom->slots[i].label, frame_lab[j]) == 0) known = 1;
        if (!known) {
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            snprintf(out->reason, sizeof(out->reason), "no frame fit");
            out->declined = 1; return 1;
        }
    }
    atom_key_candidates(atom, has_lex ? &le : NULL, keys, &nkeys);
    for (ki = 0; ki < nkeys; ki++) {
        int arities[2], n_ar = 0;
        arities[n_ar++] = non_time;
        if (has_time && non_time + 1 <= TRUTH_ATOM_MAX_SLOTS) arities[n_ar++] = non_time + 1;
        if (atom_relation_exists(kb, keys[ki])) saw_rel = 1;
        for (ai = 0; ai < n_ar; ai++) {
            int want_neg;
            for (want_neg = 0; want_neg <= 1; want_neg++) {
                const char *pat[TRUTH_ATOM_MAX_SLOTS + 1];
                const TlFact **f;
                size_t n = 0, fi;
                int fa = arities[ai];
                if (fa <= 0 || fa > TRUTH_ATOM_MAX_SLOTS + 1) continue;
                for (int q = 0; q < fa; q++) pat[q] = NULL;
                f = tl_kb_match_neg(kb, keys[ki], pat, (size_t)fa, want_neg, &n);
                for (fi = 0; f && fi < n; fi++) {
                    const TlFact *fact = f[fi];
                    int ok = 1;
                    char rt[64], why_t[64];
                    if (!fact || (int)fact->n_args < non_time) continue;
                    for (int s = 0; s < non_time; s++) {
                        const char *farg = fact->args[s];
                        if (!frame_val[s]) continue;  /* unconstrained slot */
                        if (!farg || !atom_value_matches(kb, frame_val[s], farg)) { ok = 0; break; }
                    }
                    if (!ok) continue;
                    saw_tuple = 1;
                    if (has_time) {
                        if (!atom_find_record_time(kb, keys[ki], fact, rt, sizeof(rt))) {
                            time_absent = 1; continue;
                        }
                        if (!atom_time_compatible(kb, atom, keys[ki], rt, why_t, sizeof(why_t))) {
                            if (strcmp(why_t, "time absent") == 0) time_absent = 1;
                            else time_conflict = 1;
                            continue;
                        }
                    }
                    if (want_neg) has_neg = 1; else has_pos = 1;
                }
                if (f) free(f);
            }
        }
        if (functional && !has_pos && non_time >= 2 &&
            frame_val[0] && frame_val[1]) {
            int want_neg = 0;
            const char *pat[TRUTH_ATOM_MAX_SLOTS + 1];
            const TlFact **f;
            size_t n = 0, fi;
            for (int q = 0; q < non_time; q++) pat[q] = NULL;
            f = tl_kb_match_neg(kb, keys[ki], pat, (size_t)non_time, want_neg, &n);
            for (fi = 0; f && fi < n; fi++) {
                if (!f[fi] || f[fi]->n_args < 2 || !f[fi]->args[0]) continue;
                if (atom_value_matches(kb, frame_val[0], f[fi]->args[0]) &&
                    !atom_value_matches(kb, frame_val[1], f[fi]->args[1])) {
                    has_conflict = 1; break;
                }
            }
            if (f) free(f);
        }
    }
    if (!saw_rel) {
        snprintf(out->reason, sizeof(out->reason), "predicate absent");
        snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
        out->declined = 1; return 1;
    }
    if (!saw_tuple) {
        snprintf(out->reason, sizeof(out->reason), "slot absent");
        snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
        out->declined = 1; return 1;
    }
    if (!has_pos && !has_neg && !has_conflict) {
        if (time_conflict) snprintf(why, sizeof(why), "time conflict");
        else if (time_absent) snprintf(why, sizeof(why), "time absent");
        else snprintf(why, sizeof(why), "slot absent");
        snprintf(out->reason, sizeof(out->reason), "%s", why);
        snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
        out->declined = 1; return 1;
    }
    for (int mi = 0; mi < atom->n_mods; mi++) {
        if (!atom_modifier_present(kb, &atom->mods[mi])) {
            snprintf(out->reason, sizeof(out->reason), "modifier absent");
            snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN");
            out->declined = 1; return 1;
        }
    }
    if (negated) {
        if (has_neg) { snprintf(out->verdict, sizeof(out->verdict), "SUPPORTS"); snprintf(out->reason, sizeof(out->reason), "explicit negation witness"); }
        else if (has_pos) { snprintf(out->verdict, sizeof(out->verdict), "REFUTES"); snprintf(out->reason, sizeof(out->reason), "evidence asserts the claimed tuple"); }
        else { snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN"); snprintf(out->reason, sizeof(out->reason), "no record decides"); out->declined = 1; }
    } else {
        if (has_neg || has_conflict) { snprintf(out->verdict, sizeof(out->verdict), "REFUTES"); snprintf(out->reason, sizeof(out->reason), has_conflict ? "functional value conflict (claim-side detectors declined)" : "explicit negation witness"); }
        else if (has_pos) { snprintf(out->verdict, sizeof(out->verdict), "SUPPORTS"); snprintf(out->reason, sizeof(out->reason), "evidence asserts the claimed tuple"); }
        else { snprintf(out->verdict, sizeof(out->verdict), "UNKNOWN"); snprintf(out->reason, sizeof(out->reason), "no record decides"); out->declined = 1; }
    }
    return 1;
}

#endif TRUTH_ENGINE_IMPLEMENTATION 
