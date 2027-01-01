/*
 * truth_engine_test.c — TruthEngine Phase B3: per-outpoint unit tests.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2027-01-01
 *
 * Builds small targeted TL knowledge bases (one per outpoint type), runs the
 * truth engine audit, and verifies detection. Also verifies the clean corpus
 * produces zero false positives.
 *
  * Build:
 *   gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_engine_test.exe src/truth_engine_test.c src/sem_synonymy.c -lm
 *
 * Exit 0 if all tests pass. */
#define TENSOR_LOGIC_IMPLEMENTATION
#define TL_LANG_IMPLEMENTATION
#include "tl_lang.h"
#include "truth_engine.h"
#include "sem_synonymy.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(name, cond) do { \
    if (cond) { g_pass++; printf("  PASS  %s\n", name); } \
    else      { g_fail++; printf("  FAIL  %s\n", name); } \
} while (0)

/* Helper: parse TL text, load + forward-chain KB, run audit.
 * Returns number of findings (sets *n_out). */
static int run_audit(const char *tl, TruthFinding *out, int cap, int *n_out) {
    TlProgram prog;
    TlKB kb;
    int ok;
    prog = tl_parse(tl);
    if (!tl_program_ok(&prog)) {
        fprintf(stderr, "    PARSE ERROR: %s\n", tl_program_error(&prog));
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    if (!kb.ok) {
        fprintf(stderr, "    KB LOAD ERROR: %s\n", kb.err);
        tl_kb_free(&kb);
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    (void)tl_kb_forward(&kb);
    ok = truth_engine_audit(&kb, out, cap, n_out);
    tl_kb_free(&kb);
    tl_program_free(&prog);
    return ok ? *n_out : -1;
}

/* Helper: run the CLAIM-AWARE audit (evidence-side + claim-side detectors)
 * over a KB + TruthClaim. Returns number of findings (sets *n_out). */
static int run_audit_claim(const char *tl, const TruthClaim *claim,
                           TruthFinding *out, int cap, int *n_out) {
    TlProgram prog;
    TlKB kb;
    int ok;
    prog = tl_parse(tl);
    if (!tl_program_ok(&prog)) {
        fprintf(stderr, "    PARSE ERROR: %s\n", tl_program_error(&prog));
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    if (!kb.ok) {
        fprintf(stderr, "    KB LOAD ERROR: %s\n", kb.err);
        tl_kb_free(&kb);
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    (void)tl_kb_forward(&kb);
    ok = truth_engine_audit_claim(&kb, claim, out, cap, n_out);
    tl_kb_free(&kb);
    tl_program_free(&prog);
    return ok ? *n_out : -1;
}

/* Helper: run the CLAIM-AWARE audit + the findings→verdict derivation
 * (E3.5 scope f slice 2) over a KB + TruthClaim. Returns the audit finding
 * count (sets *n_out); the (possibly amended) verdict is written into
 * vout/vcap. Returns -1 on load/parse error. */
static int run_audit_then_derive(const char *tl, const TruthClaim *claim,
                                 const char *structural, TruthFinding *out,
                                 int cap, int *n_out, char *vout, int vcap) {
    TlProgram prog;
    TlKB kb;
    int ok, changed;
    prog = tl_parse(tl);
    if (!tl_program_ok(&prog)) {
        fprintf(stderr, "    PARSE ERROR: %s\n", tl_program_error(&prog));
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    if (!kb.ok) {
        fprintf(stderr, "    KB LOAD ERROR: %s\n", kb.err);
        tl_kb_free(&kb);
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    (void)tl_kb_forward(&kb);
    ok = truth_engine_audit_claim(&kb, claim, out, cap, n_out);
    changed = truth_engine_derive_verdict(&kb, claim, structural, out,
                                          *n_out, vout, vcap);
    tl_kb_free(&kb);
    tl_program_free(&prog);
    return ok ? ((changed << 16) | *n_out) : -1;
}

/* Helper: run the claim-aware audit + the v2 findings-first derivation
 * (design §4.7) over a KB + TruthClaim. Returns the audit finding count
 * (sets *n_out); the derivation (verdict, basis, detail, flags) is written
 * into *vd. Returns -1 on load/parse error. */
static int run_audit_then_derive_ex(const char *tl, const TruthClaim *claim,
                                    const char *structural,
                                    const char *reason, TruthFinding *out,
                                    int cap, int *n_out,
                                    TruthVerdictDerivation *vd) {
    TlProgram prog;
    TlKB kb;
    int ok;
    prog = tl_parse(tl);
    if (!tl_program_ok(&prog)) {
        fprintf(stderr, "    PARSE ERROR: %s\n", tl_program_error(&prog));
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    if (!kb.ok) {
        fprintf(stderr, "    KB LOAD ERROR: %s\n", kb.err);
        tl_kb_free(&kb);
        tl_program_free(&prog);
        *n_out = 0;
        return -1;
    }
    (void)tl_kb_forward(&kb);
    ok = truth_engine_audit_claim(&kb, claim, out, cap, n_out);
    memset(vd, 0, sizeof(*vd));
    truth_engine_derive_verdict_ex(&kb, claim, structural, reason, out, *n_out,
                                   vd);
    tl_kb_free(&kb);
    tl_program_free(&prog);
    return ok ? *n_out : -1;
}

/* Count CLAIM-SIDE findings of a given outpoint name. */
static int count_claim_findings(TruthFinding *f, int n, const char *name) {
    int c = 0;
    for (int i = 0; i < n; i++)
        if (strcmp(f[i].source, "the claim") == 0 &&
            strcmp(f[i].outpoint, name) == 0) c++;
    return c;
}

/* Helper: build a TruthClaim inline for tests. */
static TruthClaim make_claim(const char *id, const char *rel,
                             const char *a1, const char *a2,
                             int functional, int negated) {
    TruthClaim c;
    memset(&c, 0, sizeof(c));
    snprintf(c.id, sizeof(c.id), "%.23s", id ? id : "t1");
    snprintf(c.relation, sizeof(c.relation), "%.23s", rel);
    snprintf(c.args[0], sizeof(c.args[0]), "%.23s", a1 ? a1 : "");
    if (a2 && a2[0] && strcmp(a2, "-") != 0) {
        snprintf(c.args[1], sizeof(c.args[1]), "%.23s", a2);
        c.n_args = 2;
    } else {
        c.n_args = 1;
    }
    c.functional = functional ? 1 : 0;
    c.negated = negated ? 1 : 0;
    snprintf(c.source, sizeof(c.source), "the claim");
    return c;
}

/* Count findings matching a given outpoint name. */
static int count_findings(TruthFinding *f, int n, const char *name) {
    int c = 0;
    for (int i = 0; i < n; i++)
        if (strcmp(f[i].outpoint, name) == 0) c++;
    return c;
}

/* ------------------------------------------------------------------ */
/* Clean KB — zero false positives                                     */
/* ------------------------------------------------------------------ */
static void test_clean_no_false_positives(void) {
    printf("Test: clean KB — no false positives\n");
    const char *tl =
        "BeforeC(x, y) <- Before(x, y).\n"
        "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n"
        "ParentAt(E00, E01, T00).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
        "ParentAt(E01, E02, T01).\n"
        "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
        "ProvArg1(P2, E01). ProvArg2(P2, E02). ProvTime(P2, T01).\n"
        "Before(T00, T01).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("clean: 0 findings", n == 0);
}

/* ------------------------------------------------------------------ */
/* 1. Omitted Data — ProvArg2 missing where schema expects it          */
/* ------------------------------------------------------------------ */
static void test_omitted_data(void) {
    printf("Test: Omitted Data detection\n");
    /* 2 records with arg2, 1 without -> majority expects arg2 */
    const char *tl =
        "ParentAt(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, ParentAt). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
        "ParentAt(E01, E02, T01).\n"
        "Prov(P2). ProvRel(P2, ParentAt). ProvArg1(P2, E01). ProvArg2(P2, E02). ProvTime(P2, T01).\n"
        "ParentAt(E02, E03, T02).\n"
        "Prov(P3). ProvRel(P3, ParentAt). ProvArg1(P3, E02). ProvTime(P3, T02).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("omitted data: >=1 finding", count_findings(f, n, "Omitted Data") >= 1);
}

/* ------------------------------------------------------------------ */
/* 3. Dropped Time — ProvTime missing where schema expects it          */
/* ------------------------------------------------------------------ */
static void test_dropped_time(void) {
    printf("Test: Dropped Time detection\n");
    const char *tl =
        "ParentAt(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, ParentAt). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
        "ParentAt(E01, E02, T01).\n"
        "Prov(P2). ProvRel(P2, ParentAt). ProvArg1(P2, E01). ProvArg2(P2, E02). ProvTime(P2, T01).\n"
        "ParentAt(E02, E03, T02).\n"
        "Prov(P3). ProvRel(P3, ParentAt). ProvArg1(P3, E02). ProvArg2(P3, E03).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("dropped time: >=1 finding", count_findings(f, n, "Dropped Time") >= 1);
}

/* ------------------------------------------------------------------ */
/* 2. Altered Sequence — ParentAt time ordering violation              */
/* ------------------------------------------------------------------ */
static void test_altered_sequence(void) {
    printf("Test: Altered Sequence detection\n");
    const char *tl =
        "BeforeC(x, y) <- Before(x, y).\n"
        "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n"
        "Before(T00, T01).\n"
        "Before(T01, T02).\n"
        "ParentAt(E00, E01, T02).\n"
        "Prov(P1). ProvRel(P1, ParentAt). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T02).\n"
        "ParentAt(E01, E02, T00).\n"
        "Prov(P2). ProvRel(P2, ParentAt). ProvArg1(P2, E01). ProvArg2(P2, E02). ProvTime(P2, T00).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("altered sequence: >=1 finding",
          count_findings(f, n, "Altered Sequence") >= 1);
}

/* ------------------------------------------------------------------ */
/* 11. Contrary Facts — (P, !P) coexistence                            */
/* ------------------------------------------------------------------ */
static void test_contrary_facts(void) {
    printf("Test: Contrary Facts detection\n");
    const char *tl =
        "KnowsAt(E00, E16, T01).\n"
        "!KnowsAt(E00, E16, T01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "Prov(P2). ProvSrc(P2, S4). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E16). ProvTime(P2, T01). ProvNeg(P2).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("contrary facts: >=1 finding",
          count_findings(f, n, "Contrary Facts") >= 1);
    /* Honest-decline (P2/OC-005): a contradiction whose negated side is
     * RULE-DERIVED (no ProvNeg record) is world knowledge, not a second
     * sourced STATEMENT — the detector must NOT fire Contrary Facts; the
     * Falsehood detector still flags the sourced positive (that is the
     * wrong_source-free canonical falsehood scene). */
    {
        const char *tl2 =
            "KnowsAt(E00, E16, T01).\n"
            "!KnowsAt(E00, E17, t) <- KnowsAt(E00, E16, t).\n"
            "KnowsAt(E00, E17, T01).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
            "Prov(P3). ProvSrc(P3, S2). ProvRel(P3, KnowsAt). ProvArg1(P3, E00). ProvArg2(P3, E17). ProvTime(P3, T01).\n";
        n = 0;
        rc = run_audit(tl2, f, 64, &n);
        CHECK("derived negation: audit ok", rc >= 0);
        CHECK("derived negation: 0 Contrary Facts (decline)",
              count_findings(f, n, "Contrary Facts") == 0);
        CHECK("derived negation: >=1 Falsehood (the sourced positive)",
              count_findings(f, n, "Falsehood") >= 1);
    }
}

/* ------------------------------------------------------------------ */
/* 10. Wrong Source — source WITHOUT STANDING for the datum (DS #10)   */
/* The signal is the authority/qualification mismatch declared by the  */
/* SourceRank x RelReq conventions — NOT the coexistence of P and !P.  */
/* ------------------------------------------------------------------ */
static void test_wrong_source(void) {
    printf("Test: Wrong Source detection\n");
    /* Canonical DS #10: S5 (level L5, rumor) negates a fact officially
     * recorded by S1 (level L1) while RelReq(KnowsAt, L3) requires
     * level <= L3 — the sergeant countermanding the lieutenant's order. */
    const char *tl =
        "KnowsAt(E00, E16, T01).\n"
        "!KnowsAt(E00, E16, T01).\n"
        "SourceRank(S1, L1). SourceRank(S4, L3). SourceRank(S5, L5).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "Prov(P2). ProvSrc(P2, S5). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E16). ProvTime(P2, T01). ProvNeg(P2).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("wrong source: >=1 finding (S5 has no standing for KnowsAt)",
          count_findings(f, n, "Wrong Source") >= 1);

    /* Conflation-killer (the v1 defect): the SAME (P, !P) pair but from a
     * QUALIFIED source (S4, level L3 <= L3) is Contrary Facts territory —
     * it must NOT emit Wrong Source. */
    const char *tl2 =
        "KnowsAt(E00, E16, T01).\n"
        "!KnowsAt(E00, E16, T01).\n"
        "SourceRank(S1, L1). SourceRank(S4, L3). SourceRank(S5, L5).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "Prov(P2). ProvSrc(P2, S4). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E16). ProvTime(P2, T01). ProvNeg(P2).\n";
    n = 0;
    rc = run_audit(tl2, f, 64, &n);
    CHECK("audit ok (qualified-pair)", rc >= 0);
    CHECK("qualified negation: 0 Wrong Source (Contrary Facts only)",
          count_findings(f, n, "Wrong Source") == 0);
    CHECK("qualified negation: still Contrary Facts",
          count_findings(f, n, "Contrary Facts") >= 1);
}

/* ------------------------------------------------------------------ */
/* Named-tier order (design §12.3 path 2; memo §4 path 3). Levels may  */
/* be scalar L1..L5 OR named tiers ordered by TierAbove edges (taken   */
/* by transitivity). Each check is satisfiable ONLY by the new branch   */
/* (OC-007 discipline).                                                */
/* ------------------------------------------------------------------ */
static void test_named_tiers(void) {
    printf("Test: named-tier Wrong Source (TierAbove order)\n");

    /* Named tier ABOVE the requirement → source qualifies → 0 Wrong Source.
     * Official outranks Reporter outranks L3 (RelReq), so Official is fine. */
    const char *tl_ok =
        "KnowsAt(E00, E16, T01).\n"
        "TierAbove(Official, Reporter).\n"
        "TierAbove(Reporter, L3).\n"
        "SourceRank(S1, Official).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
        "ProvArg2(P1, E16). ProvTime(P1, T01).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl_ok, f, 64, &n);
    CHECK("tier above: audit ok", rc >= 0);
    CHECK("tier above (transitive): 0 Wrong Source",
          count_findings(f, n, "Wrong Source") == 0);

    /* Named tier BELOW the requirement → Wrong Source fires (named message).
     * Rumor is below L3 (L3 > L5 scalar chain, TierAbove(L5, Rumor)). */
    const char *tl_bad =
        "KnowsAt(E00, E16, T01).\n"
        "TierAbove(L5, Rumor).\n"
        "SourceRank(S5, Rumor).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S5). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
        "ProvArg2(P1, E16). ProvTime(P1, T01).\n";
    n = 0;
    rc = run_audit(tl_bad, f, 64, &n);
    CHECK("tier below: audit ok", rc >= 0);
    CHECK("tier below (named): >=1 Wrong Source",
          count_findings(f, n, "Wrong Source") >= 1);
    /* the named-tier finding names the tiers, not a numeric level */
    int named_msg = 0;
    for (int i = 0; i < n; i++)
        if (strcmp(f[i].outpoint, "Wrong Source") == 0 &&
            strstr(f[i].location, "at tier Rumor") != NULL)
            named_msg = 1;
    CHECK("tier below: finding uses the named-tier message", named_msg);

    /* INCOMPARABLE tiers (no path either way) → decline, never fire.
     * Guild and L3 have no TierAbove relation between them. */
    const char *tl_incmp =
        "KnowsAt(E00, E16, T01).\n"
        "TierAbove(Guild, Cabal).\n"        /* unrelated to L3 */
        "SourceRank(S1, Guild).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
        "ProvArg2(P1, E16). ProvTime(P1, T01).\n";
    n = 0;
    rc = run_audit(tl_incmp, f, 64, &n);
    CHECK("incomparable: audit ok", rc >= 0);
    CHECK("incomparable tiers: 0 Wrong Source (decline)",
          count_findings(f, n, "Wrong Source") == 0);

    /* STACK ON TOP: a new tier above the current top, no renumbering.
     * Sovereign > Official > Reporter > L3 → Sovereign qualifies for L3. */
    const char *tl_stack =
        "KnowsAt(E00, E16, T01).\n"
        "TierAbove(Sovereign, Official).\n"
        "TierAbove(Official, Reporter).\n"
        "TierAbove(Reporter, L3).\n"
        "SourceRank(S1, Sovereign).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
        "ProvArg2(P1, E16). ProvTime(P1, T01).\n";
    n = 0;
    rc = run_audit(tl_stack, f, 64, &n);
    CHECK("stack-on-top: audit ok", rc >= 0);
    CHECK("stack-on-top (Sovereign over L3): 0 Wrong Source",
          count_findings(f, n, "Wrong Source") == 0);

    /* MIXED: a named-tier requirement with a scalar source below it.
     * RelReq at Reporter (named), source at L5 (scalar) which is below L3,
     * and Reporter > L3 > L5 → L5 is below Reporter → fires. */
    const char *tl_mixed =
        "KnowsAt(E00, E16, T01).\n"
        "TierAbove(Reporter, L3).\n"
        "SourceRank(S5, L5).\n"
        "RelReq(KnowsAt, Reporter).\n"
        "Prov(P1). ProvSrc(P1, S5). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
        "ProvArg2(P1, E16). ProvTime(P1, T01).\n";
    n = 0;
    rc = run_audit(tl_mixed, f, 64, &n);
    CHECK("mixed scalar-below-named: audit ok", rc >= 0);
    CHECK("mixed scalar-below-named: >=1 Wrong Source",
          count_findings(f, n, "Wrong Source") >= 1);
}

/* ------------------------------------------------------------------ */
/* 14. Incorrectly Included Datum — time entity in person slot         */
/* ------------------------------------------------------------------ */
/* 14. Incorrectly Included Datum — foreign-class id in a non-arg0 slot*/
/* (design §4.18; memo §4 path 4 scope B). #14 judges arg1 (object) and */
/* time via SlotClass; arg0 is #7's exclusive domain. Each check is    */
/* satisfiable ONLY by the new declaration-driven branch (OC-007).     */
/* ------------------------------------------------------------------ */
static void test_incorrectly_included_datum(void) {
    printf("Test: Incorrectly Included Datum detection\n");
    TruthFinding f[64];
    int n = 0, rc;
    TruthScopeLog log;
    int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT];

    /* Fire: object slot carries a time id but SlotClass requires Person.
     * Killed(Tesla, T05, T08): arg1 = T05 (class time) vs required Person. */
    const char *tl_fire =
        "Killed(E00, T05, T08).\n"
        "EntityClass(E00, Person).\n"
        "SlotClass(Killed, Arg1, Person).\n"
        "SlotClass(Killed, Arg2, Person).\n"
        "SlotClass(Killed, Time, time).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Killed). ProvArg1(P1, E00). "
        "ProvArg2(P1, T05). ProvTime(P1, T08).\n";
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_fire, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("declared object mismatch: audit ok", rc >= 0);
    CHECK("declared object mismatch: >=1 Incorrectly Included Datum",
          count_findings(f, n, "Incorrectly Included Datum") >= 1);
    {
        int named = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(f[i].outpoint, "Incorrectly Included Datum") == 0 &&
                strstr(f[i].location, "object slot requires 'Person'") != NULL)
                named = 1;
        CHECK("declared object mismatch: finding names object slot + classes", named);
    }
    CHECK("declared object mismatch: #14 judged, violated",
          j[PLP_DATA_IN_SAME_CLASSIFICATION] == 1 &&
          v[PLP_DATA_IN_SAME_CLASSIFICATION] == 1);

    /* No fire: matching classes — judged and satisfied. Killed(Tesla, Bob, T08). */
    const char *tl_ok =
        "Killed(E00, E01, T08).\n"
        "EntityClass(E00, Person). EntityClass(E01, Person).\n"
        "SlotClass(Killed, Arg1, Person).\n"
        "SlotClass(Killed, Arg2, Person).\n"
        "SlotClass(Killed, Time, time).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Killed). ProvArg1(P1, E00). "
        "ProvArg2(P1, E01). ProvTime(P1, T08).\n";
    n = 0;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_ok, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("declared match: audit ok", rc >= 0);
    CHECK("declared match: 0 Incorrectly Included Datum",
          count_findings(f, n, "Incorrectly Included Datum") == 0);
    CHECK("declared match: judged and satisfied",
          j[PLP_DATA_IN_SAME_CLASSIFICATION] == 1 &&
          v[PLP_DATA_IN_SAME_CLASSIFICATION] == 0);

    /* Honest decline: no SlotClass for the relation -> not judged, no mark
     * (the old prefix heuristic is GONE: a bare T-in-object no longer fires
     * without a declaration). */
    const char *tl_none =
        "Killed(E00, T05, T08).\n"
        "EntityClass(E00, Person).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Killed). ProvArg1(P1, E00). "
        "ProvArg2(P1, T05). ProvTime(P1, T08).\n";
    n = 0;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_none, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("undeclared: audit ok", rc >= 0);
    CHECK("undeclared: 0 Incorrectly Included Datum (decline)",
          count_findings(f, n, "Incorrectly Included Datum") == 0);
    CHECK("undeclared: #14 not judged (no mark)",
          j[PLP_DATA_IN_SAME_CLASSIFICATION] == 0);

    /* Untyped id decline: SlotClass declared but the object id has no
     * EntityClass (an E-id) -> untyped -> not judged for that slot. */
    const char *tl_untyped =
        "Killed(E00, E09, T08).\n"
        "EntityClass(E00, Person).\n"   /* E09 deliberately has no class */
        "SlotClass(Killed, Arg2, Person).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Killed). ProvArg1(P1, E00). "
        "ProvArg2(P1, E09). ProvTime(P1, T08).\n";
    n = 0;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_untyped, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("untyped object: audit ok", rc >= 0);
    CHECK("untyped object: 0 Incorrectly Included Datum (decline)",
          count_findings(f, n, "Incorrectly Included Datum") == 0);
    CHECK("untyped object: #14 not judged (no mark)",
          j[PLP_DATA_IN_SAME_CLASSIFICATION] == 0);

    /* Time-slot fire: a person id in the time slot. Killed(Tesla, Bob, E02):
     * SlotClass(Killed, Time, time) but ProvTime carries E02 (Person). */
    const char *tl_time =
        "Killed(E00, E01, E02).\n"
        "EntityClass(E00, Person). EntityClass(E01, Person). EntityClass(E02, Person).\n"
        "SlotClass(Killed, Arg2, Person).\n"
        "SlotClass(Killed, Time, time).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Killed). ProvArg1(P1, E00). "
        "ProvArg2(P1, E01). ProvTime(P1, E02).\n";
    n = 0;
    rc = run_audit(tl_time, f, 64, &n);
    CHECK("time-slot mismatch: audit ok", rc >= 0);
    CHECK("time-slot mismatch: >=1 Incorrectly Included Datum",
          count_findings(f, n, "Incorrectly Included Datum") >= 1);

    /* Arg0 hand-off: a subject-slot defect now fires #7 (Assumed
     * Similarities), NOT #14. Killed(T05, E01, T08): subject T05 (class
     * time) vs SlotClass(Killed, Arg1, Person). #14 must stay silent. */
    const char *tl_arg0 =
        "Killed(T05, E01, T08).\n"
        "EntityClass(E01, Person).\n"
        "SlotClass(Killed, Arg1, Person).\n"
        "SlotClass(Killed, Arg2, Person).\n"
        "SlotClass(Killed, Time, time).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Killed). ProvArg1(P1, T05). "
        "ProvArg2(P1, E01). ProvTime(P1, T08).\n";
    n = 0;
    rc = run_audit(tl_arg0, f, 64, &n);
    CHECK("arg0 defect: audit ok", rc >= 0);
    CHECK("arg0 defect: 0 Incorrectly Included Datum (#14 does not judge arg0)",
          count_findings(f, n, "Incorrectly Included Datum") == 0);
    CHECK("arg0 defect: #7 fires (subject time vs required Person)",
          count_findings(f, n, "Assumed \"Similarities\" Not Similar") >= 1);
}


/* ------------------------------------------------------------------ */
/* 4. Falsehood — positive claim contradicted by negation              */
/* ------------------------------------------------------------------ */
static void test_falsehood(void) {
    printf("Test: Falsehood detection\n");
    const char *tl =
        "KnowsAt(E00, E16, T01).\n"
        "!KnowsAt(E00, E16, T01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "Prov(P2). ProvSrc(P2, S4). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E16). ProvTime(P2, T01). ProvNeg(P2).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);
    CHECK("falsehood: >=1 finding",
          count_findings(f, n, "Falsehood") >= 1);
}

/* ------------------------------------------------------------------ */
/* Claim-into-audit-view (E3.5 scope b): finding carries audited claim  */
/* ------------------------------------------------------------------ */
static void test_claim_content_populated(void) {
    printf("Test: claim content populated in findings\n");
    /* Wrong Source case: S5 (L5) cites KnowsAt, RelReq(KnowsAt, L3) */
    const char *tl =
        "KnowsAt(E00, E16, T01).\n"
        "!KnowsAt(E00, E16, T01).\n"
        "SourceRank(S1, L1). SourceRank(S5, L5).\n"
        "RelReq(KnowsAt, L3).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "Prov(P2). ProvSrc(P2, S5). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E16). ProvTime(P2, T01). ProvNeg(P2).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok", rc >= 0);

    /* Find the Wrong Source finding and verify claim content */
    int found = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(f[i].outpoint, "Wrong Source") == 0) {
            CHECK("  content: relation", strcmp(f[i].relation, "KnowsAt") == 0);
            CHECK("  content: n_args == 3", f[i].n_args == 3);
            CHECK("  content: arg0", strcmp(f[i].args[0], "E00") == 0);
            CHECK("  content: arg1", strcmp(f[i].args[1], "E16") == 0);
            CHECK("  content: arg2/time", strcmp(f[i].args[2], "T01") == 0);
            CHECK("  content: time", strcmp(f[i].time, "T01") == 0);
            CHECK("  content: source", strcmp(f[i].source, "S5") == 0);
            CHECK("  content: negated", f[i].negated == 1);
            found = 1;
            break;
        }
    }
    CHECK("wrong source finding present", found);
}

/* ------------------------------------------------------------------ */
/* P3: #12 Added Time (design §4.5) — OC-007 discipline: every KB here  */
/* masks the OLD paths (complete Prov rows, no (P, !P)) so ONLY the new */
/* detector can satisfy; fire + decline + no-prerequisite cases.        */
/* ------------------------------------------------------------------ */
static void test_added_time(void) {
    printf("Test: Added Time — declared window, median band, structural\n");
    /* Timeline T00..T06 shared by all cases. */
    static const char *chain =
        "Before(T00, T01). Before(T01, T02). Before(T02, T03). "
        "Before(T03, T04). Before(T04, T05). Before(T05, T06).\n";
    char tl[2048];
    TruthFinding f[64];
    int n = 0, rc;

    /* 1. Declared window, span 1 (inside [1,2]) -> declines. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00). ProvEnd(P1, T01).\n"
        "ExpectedWindow(Opened, W1, W2).\n", chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (declared, in-window)", rc >= 0);
    CHECK("declared window, span 1: 0 Added Time",
          count_findings(f, n, "Added Time") == 0);

    /* 2. Declared window, span 3 (P2: T02..T05, outside [1,2]) -> fires
     *    exactly once; the in-window sibling (P1, span 1) stays silent. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00). ProvEnd(P1, T01).\n"
        "Opened(E02, E03, T02).\n"
        "Prov(P2). ProvRel(P2, Opened). ProvArg1(P2, E02). ProvArg2(P2, E03). ProvTime(P2, T02). ProvEnd(P2, T05).\n"
        "ExpectedWindow(Opened, W1, W2).\n", chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (declared, out-of-window)", rc >= 0);
    CHECK("declared window, span 3: exactly 1 Added Time",
          count_findings(f, n, "Added Time") == 1);
    {
        int hit = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(f[i].outpoint, "Added Time") == 0 &&
                strstr(f[i].location, "P2 (") != NULL) hit = 1;
        CHECK("finding is on the span-3 record (P2)", hit);
    }

    /* 3. Boundary: span == hi (2) is inside the inclusive window. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00). ProvEnd(P1, T02).\n"
        "ExpectedWindow(Opened, W1, W2).\n", chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (boundary)", rc >= 0);
    CHECK("declared window, span 2 (= hi): 0 Added Time",
          count_findings(f, n, "Added Time") == 0);

    /* 4. No prerequisite: no ProvEnd rows anywhere -> declines. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n",
        chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (no ProvEnd)", rc >= 0);
    CHECK("no ProvEnd: declines (0 Added Time)",
          count_findings(f, n, "Added Time") == 0);

    /* 5. Undeclared window, only 2 spans -> no stable median -> declines. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00). ProvEnd(P1, T04).\n"
        "Opened(E02, E03, T01).\n"
        "Prov(P2). ProvRel(P2, Opened). ProvArg1(P2, E02). ProvArg2(P2, E03). ProvTime(P2, T01). ProvEnd(P2, T02).\n",
        chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (2 spans, undeclared)", rc >= 0);
    CHECK("undeclared, <3 spans: declines (0 Added Time)",
          count_findings(f, n, "Added Time") == 0);

    /* 6. Median band: 4 spans of 1 + 1 span of 5, undeclared ->
     *    median 1, band [0,2] -> only the span-5 record fires. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T00).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00). ProvEnd(P1, T01).\n"
        "Opened(E02, E03, T01).\n"
        "Prov(P2). ProvRel(P2, Opened). ProvArg1(P2, E02). ProvArg2(P2, E03). ProvTime(P2, T01). ProvEnd(P2, T02).\n"
        "Opened(E04, E05, T02).\n"
        "Prov(P3). ProvRel(P3, Opened). ProvArg1(P3, E04). ProvArg2(P3, E05). ProvTime(P3, T02). ProvEnd(P3, T03).\n"
        "Opened(E06, E07, T03).\n"
        "Prov(P4). ProvRel(P4, Opened). ProvArg1(P4, E06). ProvArg2(P4, E07). ProvTime(P4, T03). ProvEnd(P4, T04).\n"
        "Opened(E08, E09, T00).\n"
        "Prov(P5). ProvRel(P5, Opened). ProvArg1(P5, E08). ProvArg2(P5, E09). ProvTime(P5, T00). ProvEnd(P5, T05).\n",
        chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (median band)", rc >= 0);
    CHECK("median band: exactly 1 Added Time (span 5 vs median 1)",
          count_findings(f, n, "Added Time") == 1);
    {
        int hit = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(f[i].outpoint, "Added Time") == 0 &&
                strstr(f[i].location, "P5 (") != NULL) hit = 1;
        CHECK("median-band finding is on P5 (span 5)", hit);
    }

    /* 7. Structurally impossible: end before start -> fires with NO
     *    window knowledge at all (no ExpectedWindow, no other spans). */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T03).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T03). ProvEnd(P1, T01).\n",
        chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (negative span)", rc >= 0);
    CHECK("end before start: exactly 1 Added Time",
          count_findings(f, n, "Added Time") == 1);
    {
        int hit = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(f[i].outpoint, "Added Time") == 0 &&
                strstr(f[i].location, "ends before it starts") != NULL) hit = 1;
        CHECK("negative-span finding says 'ends before it starts'", hit);
    }

    /* 8. Unorderable time ids (not on the Before chain) -> decline. */
    snprintf(tl, sizeof(tl),
        "%s\n"
        "Opened(E00, E01, T09).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T09). ProvEnd(P1, T10).\n"
        "ExpectedWindow(Opened, W1, W2).\n", chain);
    n = 0;
    rc = run_audit(tl, f, 64, &n);
    CHECK("audit ok (unorderable)", rc >= 0);
    CHECK("unorderable time ids: declines (0 Added Time)",
          count_findings(f, n, "Added Time") == 0);
}

/* ------------------------------------------------------------------ */
/* E3.5 scope (c): declared schemas                                     */
/* SchemaTime(rel) declared -> missing ProvTime flagged even without    */
/* an intra-corpus majority; no declaration -> declines (0 findings).   */
/* ------------------------------------------------------------------ */
static void test_declared_schema_dropped_time(void) {
    printf("Test: declared SchemaTime drives Dropped Time\n");
    /* 1 of 2 records has time: majority fails (1 > 1 is false), so any
     * Dropped Time finding here can only come from the DECLARATION. */
    const char *tl_declared =
        "KnowsAt(E00, E16, T01).\n"
        "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "KnowsAt(E00, E17).\n"
        "Prov(P2). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E17).\n"
        "SchemaTime(KnowsAt).\n";
    const char *tl_undeclared =
        "KnowsAt(E00, E16, T01).\n"
        "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16). ProvTime(P1, T01).\n"
        "KnowsAt(E00, E17).\n"
        "Prov(P2). ProvRel(P2, KnowsAt). ProvArg1(P2, E00). ProvArg2(P2, E17).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl_declared, f, 64, &n);
    CHECK("audit ok (declared)", rc >= 0);
    CHECK("declared SchemaTime: >=1 Dropped Time",
          count_findings(f, n, "Dropped Time") >= 1);

    n = 0;
    rc = run_audit(tl_undeclared, f, 64, &n);
    CHECK("audit ok (undeclared)", rc >= 0);
    CHECK("no SchemaTime: declines (0 Dropped Time)",
          count_findings(f, n, "Dropped Time") == 0);
}

/* ------------------------------------------------------------------ */
/* E3.5 scope (c): declared schemas — Omitted Data variant              */
/* ------------------------------------------------------------------ */
static void test_declared_schema_omitted_data(void) {
    printf("Test: declared SchemaArg2 drives Omitted Data\n");
    const char *tl_declared =
        "LikesAt(E00).\n"
        "Prov(P1). ProvRel(P1, LikesAt). ProvArg1(P1, E00).\n"
        "LikesAt(E00, E05).\n"
        "Prov(P2). ProvRel(P2, LikesAt). ProvArg1(P2, E00). ProvArg2(P2, E05).\n"
        "SchemaArg2(LikesAt).\n";
    const char *tl_undeclared =
        "LikesAt(E00).\n"
        "Prov(P1). ProvRel(P1, LikesAt). ProvArg1(P1, E00).\n"
        "LikesAt(E00, E05).\n"
        "Prov(P2). ProvRel(P2, LikesAt). ProvArg1(P2, E00). ProvArg2(P2, E05).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl_declared, f, 64, &n);
    CHECK("audit ok (declared)", rc >= 0);
    CHECK("declared SchemaArg2: >=1 Omitted Data",
          count_findings(f, n, "Omitted Data") >= 1);

    n = 0;
    rc = run_audit(tl_undeclared, f, 64, &n);
    CHECK("audit ok (undeclared)", rc >= 0);
    CHECK("no SchemaArg2: declines (0 Omitted Data)",
          count_findings(f, n, "Omitted Data") == 0);
}

/* ------------------------------------------------------------------ */
/* E3.5 scope (c) part 2: ingested ordering rule vs provenance dating  */
/* Before(E00, E01) (both entity-class) asserts E00 precedes E01; the  */
/* Altered Sequence detector checks the dating of timed records        */
/* mentioning each side.                                               */
/* ------------------------------------------------------------------ */
static void test_ingested_ordering(void) {
    printf("Test: ingested ordering rule vs provenance dating\n");
    /* Contradiction: the E00 record is dated T01, the E01 record T00, and
     * BeforeC(T00, T01) — the dating says E01's event came first, against
     * the ingested rule. */
    const char *tl_contra =
        "BeforeC(x, y) <- Before(x, y).\n"
        "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n"
        "Before(T00, T01).\n"
        "Before(E00, E01).\n"
        "EntityClass(E00, entity). EntityClass(E01, entity).\n"
        "EntityClass(T00, time). EntityClass(T01, time).\n"
        "Opened(E00, E02).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E02). ProvTime(P1, T01).\n"
        "Built(E01, E03).\n"
        "Prov(P2). ProvRel(P2, Built). ProvArg1(P2, E01). ProvArg2(P2, E03). ProvTime(P2, T00).\n";
    /* Consistent dating: the E00 record is dated T00 (before E01's T01). */
    const char *tl_agree =
        "BeforeC(x, y) <- Before(x, y).\n"
        "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n"
        "Before(T00, T01).\n"
        "Before(E00, E01).\n"
        "EntityClass(E00, entity). EntityClass(E01, entity).\n"
        "EntityClass(T00, time). EntityClass(T01, time).\n"
        "Opened(E00, E02).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E02). ProvTime(P1, T00).\n"
        "Built(E01, E03).\n"
        "Prov(P2). ProvRel(P2, Built). ProvArg1(P2, E01). ProvArg2(P2, E03). ProvTime(P2, T01).\n";
    /* Decline: no dating at all — no derived ordering to contradict. */
    const char *tl_untimed =
        "Before(E00, E01).\n"
        "EntityClass(E00, entity). EntityClass(E01, entity).\n"
        "Opened(E00, E02).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). ProvArg2(P1, E02).\n"
        "Built(E01, E03).\n"
        "Prov(P2). ProvRel(P2, Built). ProvArg1(P2, E01). ProvArg2(P2, E03).\n";
    TruthFinding f[64];
    int n = 0;
    int rc;
    TruthScopeLog log;
    int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT];

    rc = run_audit(tl_contra, f, 64, &n);
    CHECK("audit ok (contradicted)", rc >= 0);
    CHECK("contradicted ordering: >=1 Altered Sequence",
          count_findings(f, n, "Altered Sequence") >= 1);

    n = 0;
    rc = run_audit(tl_agree, f, 64, &n);
    CHECK("audit ok (consistent)", rc >= 0);
    CHECK("consistent dating: 0 Altered Sequence",
          count_findings(f, n, "Altered Sequence") == 0);

    n = 0;
    rc = run_audit(tl_untimed, f, 64, &n);
    CHECK("audit ok (untimed)", rc >= 0);
    CHECK("no dating: declines (0 Altered Sequence)",
          count_findings(f, n, "Altered Sequence") == 0);

    /* Sep 30, 2026 (C2 x C3 gap): rules whose args carry a DECLARED class
     * (Person/Org/Place/Document/...) must still be checked — the old
     * `class != "entity"` skip excluded them, so a corpus with BOTH
     * declarations and ORDERING (the first real-world corpus, TIME)
     * silently skipped every rule: 0 marks, #3 unjudged. Only time/source
     * ids (the timeline's Before facts) are skipped. The contradicted
     * scene fails pre-fix (old code: 0 findings); the satisfied mark on
     * the consistent scene fails pre-fix too (rule never judged). */
    const char *tl_classed_contra =
        "BeforeC(x, y) <- Before(x, y).\n"
        "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n"
        "Before(T00, T01).\n"
        "Before(E00, E01).\n"
        "EntityClass(E00, Document). EntityClass(E01, Place).\n"
        "EntityClass(T00, time). EntityClass(T01, time).\n"
        "Opened(E00, E02).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). "
        "ProvArg2(P1, E02). ProvTime(P1, T01).\n"
        "Built(E01, E03).\n"
        "Prov(P2). ProvRel(P2, Built). ProvArg1(P2, E01). "
        "ProvArg2(P2, E03). ProvTime(P2, T00).\n";
    const char *tl_classed_agree =
        "BeforeC(x, y) <- Before(x, y).\n"
        "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n"
        "Before(T00, T01).\n"
        "Before(E00, E01).\n"
        "EntityClass(E00, Document). EntityClass(E01, Place).\n"
        "EntityClass(T00, time). EntityClass(T01, time).\n"
        "Opened(E00, E02).\n"
        "Prov(P1). ProvRel(P1, Opened). ProvArg1(P1, E00). "
        "ProvArg2(P1, E02). ProvTime(P1, T00).\n"
        "Built(E01, E03).\n"
        "Prov(P2). ProvRel(P2, Built). ProvArg1(P2, E01). "
        "ProvArg2(P2, E03). ProvTime(P2, T01).\n";
    n = 0;
    rc = run_audit(tl_classed_contra, f, 64, &n);
    CHECK("classed rule: audit ok (contradicted)", rc >= 0);
    CHECK("classed rule (Document/Place): fires Altered Sequence",
          count_findings(f, n, "Altered Sequence") >= 1);
    n = 0;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_classed_agree, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("classed rule: audit ok (consistent)", rc >= 0);
    CHECK("classed rule: 0 Altered Sequence",
          count_findings(f, n, "Altered Sequence") == 0);
    CHECK("classed rule: satisfied mark judged on Before(E00,E01)",
          truth_scope_is_satisfied(&log, PLP_EVENTS_IN_CORRECT_SEQUENCE,
                                   "Before(E00,E01)") == 1);
}

/* ------------------------------------------------------------------ */
/* Claim-side detectors (E3.5 scope d)                                  */
/* The claim enters the audit view as its own assertion; these run the  */
/* claim against the evidence. Each test is satisfiable ONLY by the     */
/* new claim-side path (the evidence-side audit sees no (P,!P)          */
/* contradiction, so the old audit_contrary_facts/audit_falsehood       */
/* cannot fire). OC-007 discipline: mask the old-path precondition.     */
/* ------------------------------------------------------------------ */
static void test_claim_side_contrary_facts(void) {
    printf("Test: claim-side Contrary Facts (functional value-mismatch)\n");
    /* Evidence asserts KnowsAt(E00, E16) — a different value for the same
     * functional subject. No positive KnowsAt(E00,E17) exists, so the
     * evidence-side audit_contrary_facts (which needs (P,!P) coexistence)
     * CANNOT fire. Only the claim-side detector can. */
    const char *tl_contra =
        "KnowsAt(E00, E16).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). "
        "ProvArg1(P1, E00). ProvArg2(P1, E16).\n";
    TruthFinding f[64];
    int n = 0;
    int rc;

    /* Claim: KnowsAt(E00, E17), functional (single birthplace/knows-one). */
    TruthClaim c = make_claim("c1", "KnowsAt", "E00", "E17", 1, 0);
    rc = run_audit_claim(tl_contra, &c, f, 64, &n);
    CHECK("claim-side Contrary Facts: audit ok", rc >= 0);
    CHECK("claim-side Contrary Facts: >=1 Contrary Facts",
          count_findings(f, n, "Contrary Facts") >= 1);
    CHECK("claim-side Contrary Facts: source is the claim",
          n >= 1 && strcmp(f[0].source, "the claim") == 0);

    /* Multi-valued relation must NOT fire (A can like both B and C). */
    n = 0;
    const char *tl_likes =
        "LikesAt(E00, E16).\n"
        "Prov(P1). ProvRel(P1, LikesAt). ProvArg1(P1, E00). ProvArg2(P1, E16).\n";
    TruthClaim c3 = make_claim("c3", "LikesAt", "E00", "E17", 0 /* non-functional */, 0);
    rc = run_audit_claim(tl_likes, &c3, f, 64, &n);
    CHECK("claim-side Contrary Facts: multi-valued relation fires nothing",
          count_findings(f, n, "Contrary Facts") == 0);
}

static void test_claim_side_falsehood(void) {
    printf("Test: claim-side Falsehood (explicit negation witness)\n");
    /* Evidence asserts !KnowsAt(E00, E16) (with ProvNeg). The claim is
     * KnowsAt(E00, E16). The evidence-side audit_falsehood needs an in-KB
     * (P,!P) SAME-tuple contradiction — but there is NO positive
     * KnowsAt(E00,E16), so the old path cannot fire. Only the claim-side
     * Falsehood (exact-tuple negation) can. */
    const char *tl_neg =
        "!KnowsAt(E00, E16).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). "
        "ProvArg1(P1, E00). ProvArg2(P1, E16). ProvNeg(P1).\n";
    TruthFinding f[64];
    int n = 0;
    int rc;

    /* Claim asserts the thing the evidence negates. */
    TruthClaim c = make_claim("c2", "KnowsAt", "E00", "E16", 1, 0);
    rc = run_audit_claim(tl_neg, &c, f, 64, &n);
    CHECK("claim-side Falsehood: audit ok", rc >= 0);
    CHECK("claim-side Falsehood: >=1 Falsehood",
          count_findings(f, n, "Falsehood") >= 1);

    /* No negation, no multi-source validation -> honest decline (no finding).
     * The coexistence (if any) is untreated Contrary Facts, not Falsehood. */
    n = 0;
    const char *tl_clean =
        "KnowsAt(E00, E16).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). "
        "ProvArg1(P1, E00). ProvArg2(P1, E16).\n";
    TruthClaim c2 = make_claim("c4", "KnowsAt", "E00", "E17", 1, 0);
    rc = run_audit_claim(tl_clean, &c2, f, 64, &n);
    CHECK("claim-side Falsehood: no witness -> declines (0 Falsehood)",
          count_findings(f, n, "Falsehood") == 0);
}

/* ------------------------------------------------------------------ */
/* Claim-side Omitted Data (E3.5 scope e)                                */
/* NEI made constructive: when no evidence record decides the claim, the */
/* finding names the missing datum. Each KB below has COMPLETE Prov rows */
/* and no (P,!P) contradiction, so the evidence-side audit_omitted_data  */
/* (Prov-field coverage) and audit_falsehood cannot fire — the checks    */
/* are satisfiable ONLY by the new claim-side path (OC-007 discipline).  */
/* ------------------------------------------------------------------ */
static void test_claim_side_omitted_data(void) {
    printf("Test: claim-side Omitted Data (NEI missing-datum characterization)\n");
    TruthFinding f[64];
    int n = 0;
    int rc;

    /* Tier 1: the KB has no record bearing on KnowsAt(E00, ...) at all —
     * the subject-relation pair is absent (the FEVER NEI shape). */
    const char *tl_unrelated =
        "LivesAt(E05, E09).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, LivesAt). "
        "ProvArg1(P1, E05). ProvArg2(P1, E09).\n";
    TruthClaim c = make_claim("c5", "KnowsAt", "E00", "E17", 1, 0);
    rc = run_audit_claim(tl_unrelated, &c, f, 64, &n);
    CHECK("claim-side Omitted Data: audit ok", rc >= 0);
    CHECK("no bearing: >=1 Omitted Data",
          count_findings(f, n, "Omitted Data") >= 1);
    CHECK("no bearing: source is the claim",
          n >= 1 && strcmp(f[0].source, "the claim") == 0);
    CHECK("no bearing: finding carries the claim tuple",
          n >= 1 && strcmp(f[0].relation, "KnowsAt") == 0 &&
          f[0].n_args == 2 &&
          strcmp(f[0].args[0], "E00") == 0 &&
          strcmp(f[0].args[1], "E17") == 0);

    /* Decline: exact positive match — the tuple is addressed (SUPPORTS). */
    n = 0;
    const char *tl_exact =
        "KnowsAt(E00, E17).\n"
        "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E17).\n";
    rc = run_audit_claim(tl_exact, &c, f, 64, &n);
    CHECK("exact positive: declines (0 Omitted Data)",
          count_findings(f, n, "Omitted Data") == 0);

    /* Decline: exact negation witness — the tuple is addressed (the
     * claim-side Falsehood fires instead; nothing is omitted). */
    n = 0;
    const char *tl_negw =
        "!KnowsAt(E00, E17).\n"
        "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E17). "
        "ProvNeg(P1).\n";
    rc = run_audit_claim(tl_negw, &c, f, 64, &n);
    CHECK("exact negation: declines (0 Omitted Data)",
          count_findings(f, n, "Omitted Data") == 0);
    CHECK("exact negation: Falsehood fired instead",
          count_findings(f, n, "Falsehood") >= 1);

    /* Tier 2: partial coverage — a multi-valued relation with a different
     * value. Contrary Facts declines (not functional), so the coverage gap
     * is the only honest finding. */
    n = 0;
    const char *tl_partial =
        "LikesAt(E00, E16).\n"
        "Prov(P1). ProvRel(P1, LikesAt). ProvArg1(P1, E00). ProvArg2(P1, E16).\n";
    TruthClaim c2 = make_claim("c6", "LikesAt", "E00", "E17", 0, 0);
    rc = run_audit_claim(tl_partial, &c2, f, 64, &n);
    CHECK("partial coverage: >=1 Omitted Data",
          count_findings(f, n, "Omitted Data") >= 1);

    /* Decline: a functional value-mismatch is Contrary Facts, NOT Omitted
     * Data — the datum exists (it contradicts). */
    n = 0;
    const char *tl_func =
        "KnowsAt(E00, E16).\n"
        "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). ProvArg2(P1, E16).\n";
    TruthClaim c3 = make_claim("c7", "KnowsAt", "E00", "E17", 1, 0);
    rc = run_audit_claim(tl_func, &c3, f, 64, &n);
    CHECK("functional mismatch: Contrary Facts not Omitted Data",
          count_findings(f, n, "Omitted Data") == 0 &&
          count_findings(f, n, "Contrary Facts") >= 1);

    /* 1-arg claim: no record bears on OutAt(E00) -> tier 1 fires. */
    n = 0;
    const char *tl_unary =
        "LivesAt(E05, E09).\n"
        "Prov(P1). ProvRel(P1, LivesAt). ProvArg1(P1, E05). ProvArg2(P1, E09).\n";
    TruthClaim c4 = make_claim("c8", "OutAt", "E00", "-", 0, 0);
    rc = run_audit_claim(tl_unary, &c4, f, 64, &n);
    CHECK("1-arg claim: >=1 Omitted Data",
          count_findings(f, n, "Omitted Data") >= 1);
}

/* Stub token-similarity for unit tests: "count" is attested by "number",
 * nothing else attests (0.0). Models the trained word-paraphrase signal
 * without a model dependency in the test TU. */
static float stub_tok_sim(const char *a, const char *b, void *ctx) {
    (void)ctx;
    if (!a || !b) return 0.0f;
    if ((strcmp(a, "count") == 0 && strcmp(b, "number") == 0) ||
        (strcmp(a, "number") == 0 && strcmp(b, "count") == 0))
        return 0.99f;
    return 0.0f;
}

/* Direct probe of the hook path: with the stub registered, "count" attests
 * against a doc bag holding "number", while an unrelated token does not.
 * OC-007 discipline: each branch satisfiable only by the hook. */
static int bag_has_covers_sem_count_number(void) {
    TokBag doc;
    int attested_count, attested_other;
    memset(&doc, 0, sizeof(doc));
    bag_add(&doc, "number");
    attested_count = bag_covers_sem(&doc, "count");
    attested_other = bag_covers_sem(&doc, "xyzzy");
    truth_engine_set_tok_sim(NULL, NULL, 0.50f);
    if (bag_covers_sem(&doc, "count")) return 0;  /* hook-off must not attest */
    truth_engine_set_tok_sim(stub_tok_sim, NULL, 0.50f);
    return attested_count == 1 && attested_other == 0;
}

/* ------------------------------------------------------------------ */
/* 13. Added Inapplicable Data — corpus-text grounding (E3.5 scope f)   */
/* ------------------------------------------------------------------ */
static void test_grounding_added_inapplicable_data(void) {
    printf("Test: Added Inapplicable Data (corpus-text grounding)\n");

    /* All assertion content tokens (relation + mention surfaces) appear
     * in the corpus text -> grounded -> silent. */
    const char *tl_grounded =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "DocText(D00, works_hard_at_night).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl_grounded, f, 64, &n);
    CHECK("grounded: audit ok", rc >= 0);
    CHECK("grounded: 0 Added Inapplicable Data",
          count_findings(f, n, "Added Inapplicable Data") == 0);

    /* One assertion (Meditates) whose content is entirely absent from the
     * corpus text -> fires, naming the offending relation. */
    const char *tl_ungrounded =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "Meditates(E00, E02).\n"
        "Prov(P2). ProvSrc(P2, S2). ProvRel(P2, Meditates). "
        "ProvArg1(P2, E00). ProvArg2(P2, E02).\n"
        "DocText(D00, works_hard_at_night).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n"
        "MentionText(E02, lotus).\n";
    n = 0;
    rc = run_audit(tl_ungrounded, f, 64, &n);
    CHECK("ungrounded: audit ok", rc >= 0);
    CHECK("ungrounded: >=1 Added Inapplicable Data",
          count_findings(f, n, "Added Inapplicable Data") >= 1);
    {
        int hit = 0;
        for (int i = 0; i < n; i++) {
            if (strcmp(f[i].outpoint, "Added Inapplicable Data") == 0 &&
                strcmp(f[i].relation, "Meditates") == 0)
                hit = 1;
        }
        CHECK("ungrounded: finding names the offending assertion (Meditates)", hit);
    }

    /* No DocText in the KB -> the detector declines (0 findings) even for
     * the same ungrounded assertion. */
    const char *tl_no_text =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "Meditates(E00, E02).\n"
        "Prov(P2). ProvSrc(P2, S2). ProvRel(P2, Meditates). "
        "ProvArg1(P2, E00). ProvArg2(P2, E02).\n";
    n = 0;
    rc = run_audit(tl_no_text, f, 64, &n);
    CHECK("no DocText: declines (0 Added Inapplicable Data)",
          count_findings(f, n, "Added Inapplicable Data") == 0);

    /* Bookkeeping records (Mention) must not fire even with a tiny doc. */
    const char *tl_mention_only =
        "Mention(E00).\n"
        "Prov(P1). ProvRel(P1, Mention). ProvArg1(P1, E00).\n"
        "DocText(D00, works_hard_at_night).\n"
        "MentionText(E00, worker).\n";
    /* Semantic-attestation scene: "count" has no surface match in the doc
     * ("number" does) — the 100038 FEVER shape (StudentCount vs "student
     * number totaled"). */
    const char *tl_syn =
        "Count(E00).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Count). ProvArg1(P1, E00).\n"
        "DocText(D00, number).\n"
        "MentionText(E00, xyzzy).\n";
    n = 0;
    rc = run_audit(tl_mention_only, f, 64, &n);
    CHECK("Mention bookkeeping: audit ok", rc >= 0);
    CHECK("Mention bookkeeping: 0 Added Inapplicable Data",
          count_findings(f, n, "Added Inapplicable Data") == 0);

    /* Semantic attestation (scope f slice 6): with the hook set, a content
     * token absent from DocText attests via a trained synonym. The scene
     * carries 2 content tokens (count + xyzzy); surface grounding covers 0,
     * so the detector fires. With count~number attested, coverage is 1/2 —
     * still below 0.50, so the finding stays. The hook's effect is measured
     * directly: count attests (bag_covers_sem=1) while xyzzy does not. */
    truth_engine_set_tok_sim(NULL, NULL, 0.50f);
    n = 0;
    rc = run_audit(tl_syn, f, 64, &n);
    CHECK("synonym: surface-only fires", rc >= 0 &&
          count_findings(f, n, "Added Inapplicable Data") >= 1);
    truth_engine_set_tok_sim(stub_tok_sim, NULL, 0.50f);
    CHECK("synonym: count attests via hook", bag_has_covers_sem_count_number());
    truth_engine_set_tok_sim(NULL, NULL, 0.50f);

    /* Sep 30, 2026: a doc bag that OVERFLOWS GROUND_TOK_CAP must DECLINE —
     * coverage on a truncated bag is computed on incomplete evidence. The
     * scene's assertion content IS attested, but only in the doc rows that
     * spill past the cap: pre-fix the bag silently dropped those tokens
     * and the detector fired a FALSE Added Inapplicable Data (the TIME
     * corpus: 1844 unique doc tokens vs 128 -> 57 false findings). The
     * fillers fill the cap exactly; works/hard/worker arrive after. */
    {
        static char big[130000];
        size_t off = 0;
        int i;
        for (i = 0; i <= 4096 && off < sizeof(big) - 96; i++) {
            if (i <= 4095)
                off += (size_t)snprintf(big + off, sizeof(big) - off,
                                        "DocText(D%04d, f%04d).\n", i, i);
            else
                off += (size_t)snprintf(big + off, sizeof(big) - off,
                                        "DocText(D%04d, works_hard_worker).\n", i);
        }
        off += (size_t)snprintf(big + off, sizeof(big) - off,
            "WorksHard(E00, E01).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "MentionText(E00, worker).\n");
        n = 0;
        rc = run_audit(big, f, 64, &n);
        CHECK("overflow bag: audit ok", rc >= 0);
        CHECK("overflow bag: declines (0 Added Inapplicable Data)",
              count_findings(f, n, "Added Inapplicable Data") == 0);
    }
}

/* ------------------------------------------------------------------ */
/* 8. Assumed Differences Not Different — duplicate/near-duplicate      */
/*    mention surfaces minted as distinct entities (scope f slice 3)    */
/* ------------------------------------------------------------------ */
static void test_assumed_difference(void) {
    printf("Test: Assumed Difference Not Different (mention-surface pairs)\n");

    /* Two DIFFERENT entity ids carrying the SAME mention surface = the same
     * thing minted as two entities (the data treats same as different). */
    const char *tl_dup =
        "MentionText(E00, john_smith).\n"
        "MentionText(E01, john_smith).\n";
    TruthFinding f[64];
    int n = 0;
    int rc = run_audit(tl_dup, f, 64, &n);
    CHECK("duplicate surfaces: audit ok", rc >= 0);
    CHECK("duplicate surfaces: >= 1 Assumed Differences Not Different",
          count_findings(f, n, "Assumed Differences Not Different") >= 1);
    {
        int hit = 0;
        for (int i = 0; i < n; i++) {
            if (strcmp(f[i].outpoint, "Assumed Differences Not Different") == 0 &&
                strcmp(f[i].args[0], "E00") == 0 &&
                strcmp(f[i].args[1], "E01") == 0)
                hit = 1;
        }
        CHECK("duplicate surfaces: finding names the pair (E00, E01)", hit);
    }

    /* Near-duplicate surfaces (a transcription/typo-distance pair) still
     * fire — the same referent minted under a garbled second surface. */
    const char *tl_near =
        "MentionText(E00, sledgehammer).\n"
        "MentionText(E01, sledgehamer).\n";
    n = 0;
    rc = run_audit(tl_near, f, 64, &n);
    CHECK("near-duplicate surfaces: audit ok", rc >= 0);
    CHECK("near-duplicate surfaces: >= 1 Assumed Differences Not Different",
          count_findings(f, n, "Assumed Differences Not Different") >= 1);

    /* Clearly distinct surfaces — the h006 scene's own surfaces — stay
     * silent. Semantic synonymy (person/man, tool/sledgehammer) is NOT a
     * surface duplicate; that signal belongs to the equivalence layer. */
    const char *tl_distinct =
        "MentionText(E00, person).\n"
        "MentionText(E01, sledgehammer).\n"
        "MentionText(E02, man).\n"
        "MentionText(E03, drinking).\n"
        "MentionText(E04, hat).\n"
        "MentionText(E05, tool).\n";
    n = 0;
    rc = run_audit(tl_distinct, f, 64, &n);
    CHECK("distinct surfaces: audit ok", rc >= 0);
    CHECK("distinct surfaces: 0 Assumed Differences Not Different",
          count_findings(f, n, "Assumed Differences Not Different") == 0);

    /* The same entity id with MULTIPLE legal surfaces is bookkeeping, not a
     * finding (aliases refer to the SAME entity). */
    const char *tl_multi =
        "MentionText(E00, john_smith).\n"
        "MentionText(E00, mr_smith).\n";
    n = 0;
    rc = run_audit(tl_multi, f, 64, &n);
    CHECK("same-id multi-surface: audit ok", rc >= 0);
    CHECK("same-id multi-surface: 0 Assumed Differences Not Different",
          count_findings(f, n, "Assumed Differences Not Different") == 0);

    /* No mention layer -> declines (no invented signal). */
    const char *tl_none =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
    n = 0;
    rc = run_audit(tl_none, f, 64, &n);
    CHECK("no MentionText: declines (0 Assumed Differences Not Different)",
          count_findings(f, n, "Assumed Differences Not Different") == 0);
}

/* ------------------------------------------------------------------ */
/* 6. Assumed "Identities" Not Identical — entity-equivalence collapse  */
/* ------------------------------------------------------------------ */
static void test_assumed_identities(void) {
    printf("Test: Assumed Identities Not Identical (#6)\n");
    TruthFinding f[64];
    int n = 0, rc;

    /* Honest decline: no SameAs facts -> 0 findings. */
    const char *tl_none =
        "WorksHard(E00, E01). WorksHard(E01, E02).\n"
        "MentionText(E00, alice). MentionText(E01, bob).\n";
    rc = run_audit(tl_none, f, 64, &n);
    CHECK("no SameAs: audit ok", rc >= 0);
    CHECK("no SameAs: 0 Assumed Identities Not Different",
          count_findings(f, n, "Assumed \"Identities\" Not Identical") == 0);

    /* Fire: SameAs(E1, E2) declared but both used as distinct arg0. */
    const char *tl_collapse =
        "WorksHard(E01, E03). WorksHard(E02, E04).\n"
        "SameAs(E01, E02).\n"
        "MentionText(E01, alice). MentionText(E02, alice).\n";
    n = 0;
    rc = run_audit(tl_collapse, f, 64, &n);
    CHECK("collapse: audit ok", rc >= 0);
    CHECK("collapse: >= 1 Assumed Identities Not Identical",
          count_findings(f, n, "Assumed \"Identities\" Not Identical") >= 1);
}

/* ------------------------------------------------------------------ */
/* Namespace registration (design §13, Oct 13, 2026 — cross-document  */
/* claims). Namespace(ns) is a per-corpus identity-prefix DECLARATION */
/* (the intake's --namespace flag emits it); its single arg is the    */
/* namespace token, not an entity. Registered in #6's domain-skip list*/
/* so the detector never counts a Namespace fact as a domain use of an*/
/* id. Each check is satisfiable ONLY by the new registration entry    */
/* (OC-007 discipline): check 1 fails (false #6 fire) without the skip,*/
/* check 2 is its fire-scene control.                                  */
/* ------------------------------------------------------------------ */
static void test_namespace_registration(void) {
    printf("Test: Namespace declaration registration (13)\n");
    TruthFinding f[64];
    int n = 0, rc;

    /* Check 1 (ONLY the skip-list entry passes it): SameAs(alpha, beta)
     * declared; alpha appears ONLY as Namespace(alpha)'s arg (no domain
     * fact uses alpha); beta IS used as a domain arg0. Without the
     * Namespace skip, the Namespace fact counts as alpha's domain
     * occurrence — both sides "used as distinct" — and #6 falsely fires.
     * With the skip: alpha has 0 domain uses, so the declared identity
     * is respected and the detector stays silent. */
    const char *tl_decl_only =
        "Namespace(alpha).\n"
        "SameAs(alpha, beta).\n"
        "WorksHard(beta, gamma).\n"
        "MentionText(beta, bob). MentionText(gamma, carol).\n";
    rc = run_audit(tl_decl_only, f, 64, &n);
    CHECK("namespace: declaration-only audit ok", rc >= 0);
    CHECK("namespace: Namespace fact is not a domain use (0 findings)",
          count_findings(f, n, "Assumed \"Identities\" Not Identical") == 0);

    /* Check 2 (fire-scene control): the same KB plus a REAL domain use of
     * alpha — #6 must still fire, so the skip is a registration, not a
     * silencer. */
    const char *tl_domain_use =
        "Namespace(alpha).\n"
        "SameAs(alpha, beta).\n"
        "WorksHard(alpha, gamma).\n"
        "WorksHard(beta, gamma).\n"
        "MentionText(alpha, alice). MentionText(beta, alice).\n";
    n = 0;
    rc = run_audit(tl_domain_use, f, 64, &n);
    CHECK("namespace: domain-use audit ok", rc >= 0);
    CHECK("namespace: domain use of the id still fires #6",
          count_findings(f, n, "Assumed \"Identities\" Not Identical") >= 1);

    /* Check 3: namespaced PREFIXED ids (alpha_E00) are ordinary strings to
     * the detector — SameAs over prefixed ids fires exactly as over bare
     * ones (the §13 merge never changes detector semantics). */
    const char *tl_prefixed =
        "Namespace(alpha).\n"
        "SameAs(alpha_E00, alpha_E01).\n"
        "WorksHard(alpha_E00, alpha_E02).\n"
        "WorksHard(alpha_E01, alpha_E02).\n"
        "MentionText(alpha_E00, alice). MentionText(alpha_E01, alice).\n";
    n = 0;
    rc = run_audit(tl_prefixed, f, 64, &n);
    CHECK("namespace: prefixed-id audit ok", rc >= 0);
    CHECK("namespace: prefixed ids fire #6 like bare ids",
          count_findings(f, n, "Assumed \"Identities\" Not Identical") >= 1);
}

/* ------------------------------------------------------------------ */
/* 7. Assumed "Similarities" Not Similar — class-membership mismatch    */
/* ------------------------------------------------------------------ */
static void test_assumed_similarities(void) {
    printf("Test: Assumed Similarities Not Similar (#7)\n");
    TruthFinding f[64];
    int n = 0, rc;
    TruthScopeLog log;
    int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT];

    /* Honest decline: no EntityClass or SchemaArg1 -> 0 findings, and
     * NOTHING judged (no scope mark: a datum outside the prerequisite
     * cover is never marked). */
    const char *tl_none =
        "WorksHard(E00, E01).\n"
        "MentionText(E00, alice). MentionText(E01, bob).\n";
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_none, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("no classes: audit ok", rc >= 0);
    CHECK("no classes: 0 Assumed Similarities Not Similar",
          count_findings(f, n, "Assumed \"Similarities\" Not Similar") == 0);
    CHECK("no classes: not judged (no mark)",
          j[PLP_SIMILARITIES_ARE_SIMILAR] == 0);

    /* Fire: EntityClass(E1, Person) but SchemaArg1(WorksHard, Animal) and
     * WorksHard(E1, x) — E1's class (Person) doesn't match the relation's
     * required arg1 class (Animal). */
    const char *tl_mismatch =
        "WorksHard(E01, E02).\n"
        "EntityClass(E01, Person).\n"
        "SchemaArg1(WorksHard, Animal).\n";
    n = 0;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_mismatch, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("mismatch: audit ok", rc >= 0);
    CHECK("mismatch: >= 1 Assumed Similarities Not Similar",
          count_findings(f, n, "Assumed \"Similarities\" Not Similar") >= 1);
    /* P5: the pair WAS judged and failed — violated, pluspoint absent. */
    CHECK("mismatch: judged, violated, not satisfied",
          j[PLP_SIMILARITIES_ARE_SIMILAR] == 1 &&
          v[PLP_SIMILARITIES_ARE_SIMILAR] == 1 &&
          s[PLP_SIMILARITIES_ARE_SIMILAR] == 0);
    CHECK("mismatch: fire => pluspoint absent on the datum",
          truth_scope_is_satisfied(&log, PLP_SIMILARITIES_ARE_SIMILAR,
                                   "WorksHard~E01") == 0);

    /* No fire: matching class — judged and satisfied on the datum. */
    const char *tl_match =
        "WorksHard(E01, E02).\n"
        "EntityClass(E01, Animal).\n"
        "SchemaArg1(WorksHard, Animal).\n";
    n = 0;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl_match, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    truth_scope_totals(&log, j, s, v);
    CHECK("match: audit ok", rc >= 0);
    CHECK("match: 0 Assumed Similarities Not Similar",
          count_findings(f, n, "Assumed \"Similarities\" Not Similar") == 0);
    CHECK("match: judged and satisfied (class matches constraint)",
          j[PLP_SIMILARITIES_ARE_SIMILAR] == 1 &&
          v[PLP_SIMILARITIES_ARE_SIMILAR] == 0 &&
          truth_scope_is_satisfied(&log, PLP_SIMILARITIES_ARE_SIMILAR,
                                   "WorksHard~E01") == 1);

    /* Outside the cover: an entity with no EntityClass declaration is not
     * judged even though the relation carries a constraint. */
    {
        const char *tl = 
            "WorksHard(E07, E02).\n"
            "EntityClass(E01, Animal).\n"
            "SchemaArg1(WorksHard, Animal).\n";
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("undeclared class: audit ok", rc >= 0);
        CHECK("undeclared class: not judged (no mark)",
              j[PLP_SIMILARITIES_ARE_SIMILAR] == 0);
    }

    /* GUARD RELAXED (design §4.18): a non-entity subject now fires too.
     * Chased(T05, E02) with SlotClass(Chased, Arg1, Person): T05's
     * structural class (time) != required Person — #7 is the complete arg0
     * authority and catches this gross subject error it used to decline on. */
    {
        const char *tl =
            "Chased(T05, E02).\n"
            "EntityClass(E02, Person).\n"
            "SlotClass(Chased, Arg1, Person).\n";
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("time subject: audit ok", rc >= 0);
        CHECK("time subject: >= 1 Assumed Similarities Not Similar (guard relaxed)",
              count_findings(f, n, "Assumed \"Similarities\" Not Similar") >= 1);
    }

    /* SlotClass(rel, Arg1, C) is the canonical form (SchemaArg1 its alias):
     * the mismatch above via SlotClass proves #7 reads the uniform vocab. */
    {
        const char *tl =
            "Chased(E01, E02).\n"
            "EntityClass(E01, Animal).\n"
            "SlotClass(Chased, Arg1, Person).\n";
        n = 0;
        rc = run_audit(tl, f, 64, &n);
        CHECK("SlotClass Arg1: audit ok", rc >= 0);
        CHECK("SlotClass Arg1: >= 1 Assumed Similarities Not Similar",
              count_findings(f, n, "Assumed \"Similarities\" Not Similar") >= 1);
    }
}

/* ------------------------------------------------------------------ */
/* 9. Wrong Target — goal/attribution misassignment                     */
/* ------------------------------------------------------------------ */
static void test_wrong_target(void) {
    printf("Test: Wrong Target (#9)\n");
    TruthFinding f[64];
    int n = 0, rc;

    /* Honest decline: no Target convention -> 0 findings. */
    const char *tl_none =
        "WorksHard(E00, E01).\n"
        "MentionText(E00, alice). MentionText(E01, bob).\n";
    rc = run_audit(tl_none, f, 64, &n);
    CHECK("no Target: audit ok", rc >= 0);
    CHECK("no Target: 0 Wrong Target",
          count_findings(f, n, "Wrong Target") == 0);

    /* A malformed declaration only (Target(rel), one arg): there is no
     * well-formed objective to judge against -> decline, no marks. */
    {
        const char *tl_bad =
            "Target(KnowsAt).\n"
            "KnowsAt(E00, E02).\n"
            "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
            "ProvArg2(P1, E02).\n";
        TruthScopeLog log;
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl_bad, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("malformed Target: audit ok", rc >= 0);
        CHECK("malformed Target: declines (0 Wrong Target)",
              count_findings(f, n, "Wrong Target") == 0);
        CHECK("malformed Target: nothing judged (no mark)",
              j[PLP_CORRECT_TARGET] == 0);
    }

    /* Fire + satisfied: the declared objective is E00; the record about E05
     * is directed at the wrong entity (mistaken identity / injustice). */
    {
        const char *tl =
            "Target(KnowsAt, E00).\n"
            "KnowsAt(E00, E02).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, KnowsAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E02).\n"
            "KnowsAt(E05, E03).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, KnowsAt). "
            "ProvArg1(P2, E05). ProvArg2(P2, E03).\n";
        TruthScopeLog log;
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        int hit = 0, content_ok = 0;
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("declared objective: audit ok", rc >= 0);
        CHECK("declared objective: exactly 1 Wrong Target",
              count_findings(f, n, "Wrong Target") == 1);
        for (int i = 0; i < n; i++) {
            if (strcmp(f[i].outpoint, "Wrong Target") != 0) continue;
            if (strstr(f[i].location, "P2") != NULL &&
                strstr(f[i].location, "E05") != NULL &&
                strstr(f[i].location, "E00") != NULL) hit = 1;
            if (strcmp(f[i].relation, "KnowsAt") == 0 &&
                strcmp(f[i].source, "S1") == 0) content_ok = 1;
        }
        CHECK("declared objective: finding names record, subject, objective",
              hit);
        CHECK("declared objective: finding carries the record content",
              content_ok);
        CHECK("declared objective: both records judged",
              j[PLP_CORRECT_TARGET] == 2);
        CHECK("declared objective: 1 satisfied + 1 violated",
              s[PLP_CORRECT_TARGET] == 1 && v[PLP_CORRECT_TARGET] == 1);
        CHECK("gate invariant: the misdirected datum is NOT satisfied",
              truth_scope_is_satisfied(&log, PLP_CORRECT_TARGET, "P2") == 0);
        CHECK("gate invariant: the on-objective datum IS satisfied",
              truth_scope_is_satisfied(&log, PLP_CORRECT_TARGET, "P1") == 1);
    }

    /* Undeclared relation: a record of a relation with no Target declaration
     * is not judged at all (no mark) — the decline contract per record. */
    {
        const char *tl =
            "Target(KnowsAt, E00).\n"
            "KnowsAt(E00, E02).\n"
            "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E00). "
            "ProvArg2(P1, E02).\n"
            "LikesAt(E09, E01).\n"
            "Prov(P2). ProvRel(P2, LikesAt). ProvArg1(P2, E09). "
            "ProvArg2(P2, E01).\n";
        TruthScopeLog log;
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("undeclared relation: audit ok", rc >= 0);
        CHECK("undeclared relation: only the declared relation judged",
              j[PLP_CORRECT_TARGET] == 1);
        CHECK("undeclared relation: 0 Wrong Target",
              count_findings(f, n, "Wrong Target") == 0);
    }

    /* Non-entity subject (T/S id) that no declaration names is outside the
     * judgeable cover: no mark. One a declaration DOES name is judged. */
    {
        const char *tl =
            "Target(KnowsAt, E00).\n"
            "KnowsAt(T01, E02).\n"
            "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, T01). "
            "ProvArg2(P1, E02).\n";
        TruthScopeLog log;
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("non-entity subject: audit ok", rc >= 0);
        CHECK("non-entity subject: not judged (no mark)",
              j[PLP_CORRECT_TARGET] == 0 &&
              count_findings(f, n, "Wrong Target") == 0);
    }
    {
        const char *tl =
            "Target(KnowsAt, T01).\n"
            "KnowsAt(T01, E02).\n"
            "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, T01). "
            "ProvArg2(P1, E02).\n";
        TruthScopeLog log;
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("declared non-entity objective: judged and satisfied",
              j[PLP_CORRECT_TARGET] == 1 && v[PLP_CORRECT_TARGET] == 0 &&
              truth_scope_is_satisfied(&log, PLP_CORRECT_TARGET, "P1") == 1 &&
              count_findings(f, n, "Wrong Target") == 0);
    }

    /* The objective SET: two declarations for one relation; a record on
     * either declared objective holds. This is the payoff — #9 was the one
     * pluspoint with NO judging logic at all, so "Correct Target" was not
     * producible even on a corpus that declares the objective. */
    {
        const char *tl =
            "Target(KnowsAt, E00).\n"
            "Target(KnowsAt, E02).\n"
            "KnowsAt(E02, E03).\n"
            "Prov(P1). ProvRel(P1, KnowsAt). ProvArg1(P1, E02). "
            "ProvArg2(P1, E03).\n";
        TruthScopeLog log;
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        n = 0;
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("objective set: audit ok", rc >= 0);
        CHECK("objective set: the second declared objective holds",
              j[PLP_CORRECT_TARGET] == 1 && v[PLP_CORRECT_TARGET] == 0 &&
              count_findings(f, n, "Wrong Target") == 0);
        CHECK("objective set: Correct Target is now producible",
              truth_scope_is_satisfied(&log, PLP_CORRECT_TARGET, "P1") == 1);
    }
}

/* ------------------------------------------------------------------ */
/* Findings → verdict derivation — rule 1 attested support (scope f s2) */
/* ------------------------------------------------------------------ */
/* Findings → verdict derivation — rule 1 attested support (scope f s2) */
/* ------------------------------------------------------------------ */
static void test_derive_verdict_attested_support(void) {
    printf("Test: findings->verdict rule 1 (attested support)\n");
    char vout[16];
    TruthFinding f[64];
    int n = 0, rc;

    /* Demote: SUPPORT whose only Prov row for the exact claim tuple is
     * flagged ungrounded (content tokens absent from DocText). */
    const char *tl_unattested =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "DocText(D00, something_else_entirely).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    TruthClaim c1 = make_claim("d1", "WorksHard", "E00", "E01", 0, 0);
    rc = run_audit_then_derive(tl_unattested, &c1, "SUPPORTS", f, 64, &n,
                               vout, sizeof(vout));
    CHECK("demote: audit ok", rc >= 0);
    CHECK("demote: verdict UNKNOWN", (rc >> 16) == 1 &&
          strcmp(vout, "UNKNOWN") == 0);

    /* Keep: SUPPORT whose Prov row content IS attested by the corpus text
     * (no Added Inapplicable Data finding on the tuple). */
    n = 0;
    const char *tl_attested =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "DocText(D00, works_hard_at_night).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    rc = run_audit_then_derive(tl_attested, &c1, "SUPPORTS", f, 64, &n,
                               vout, sizeof(vout));
    CHECK("attested: audit ok", rc >= 0);
    CHECK("attested: stays SUPPORTS", (rc >> 16) == 0 &&
          strcmp(vout, "SUPPORTS") == 0);

    /* Decline: rule-derived support (no Prov row for the exact tuple) is
     * not attestability-checkable — verdict unchanged even though a
     * different, flagged row exists in the KB. */
    n = 0;
    const char *tl_derived =
        "WorksHard(E00, E01) <- Laboring(E00, E01).\n"
        "Laboring(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Laboring). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "DocText(D00, something_else_entirely).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    rc = run_audit_then_derive(tl_derived, &c1, "SUPPORTS", f, 64, &n,
                               vout, sizeof(vout));
    CHECK("derived support: audit ok", rc >= 0);
    CHECK("derived support: stays SUPPORTS (declines)",
          (rc >> 16) == 0 && strcmp(vout, "SUPPORTS") == 0);

    /* Never REFUTES: a flagged tuple does not touch a REFUTES verdict. */
    n = 0;
    const char *tl_refutes =
        "WorksHard(E00, E01).\n"
        "!WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "Prov(P2). ProvSrc(P2, S2). ProvRel(P2, WorksHard). "
        "ProvArg2(P2, E01). ProvArg1(P2, E00). ProvNeg(P2).\n"
        "DocText(D00, something_else_entirely).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    rc = run_audit_then_derive(tl_refutes, &c1, "REFUTES", f, 64, &n,
                               vout, sizeof(vout));
    CHECK("refutes: audit ok", rc >= 0);
    CHECK("refutes: stays REFUTES", (rc >> 16) == 0 &&
          strcmp(vout, "REFUTES") == 0);

    /* Negated-claim support: the negated Prov row is grounding-exempt, so
     * a negated SUPPORT is never demoted. */
    n = 0;
    const char *tl_neg =
        "!WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvNeg(P1).\n"
        "DocText(D00, something_else_entirely).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    TruthClaim c2 = make_claim("d2", "WorksHard", "E00", "E01", 0, 1);
    rc = run_audit_then_derive(tl_neg, &c2, "SUPPORTS", f, 64, &n,
                               vout, sizeof(vout));
    CHECK("negated support: audit ok", rc >= 0);
    CHECK("negated support: stays SUPPORTS", (rc >> 16) == 0 &&
          strcmp(vout, "SUPPORTS") == 0);
}

/* Findings -> verdict v2 (design §4.7, outpoint-first): each scene pins one
 * basis code; the last two pin the contradiction-witness POLARITY rule. */
static void test_derive_verdict_v2_bases(void) {
    printf("Test: findings->verdict v2 bases (findings-first derivation)\n");
    TruthFinding f[64];
    TruthVerdictDerivation vd;
    int n = 0, rc;

    /* 1. claim_falsehood — evidence asserts !P against a positive claim. */
    const char *tl_false =
        "WorksHard(E00, E01).\n"
        "!WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "Prov(P2). ProvSrc(P2, S2). ProvRel(P2, WorksHard). "
        "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvNeg(P2).\n";
    TruthClaim c1 = make_claim("v1", "WorksHard", "E00", "E01", 0, 0);
    rc = run_audit_then_derive_ex(tl_false, &c1, "REFUTES",
                                  "explicit negation witness", f, 64, &n, &vd);
    CHECK("v2 falsehood: audit ok", rc >= 0);
    CHECK("v2 falsehood: REFUTES", strcmp(vd.verdict, "REFUTES") == 0);
    CHECK("v2 falsehood: basis claim_falsehood",
          strcmp(vd.basis, "claim_falsehood") == 0);
    CHECK("v2 falsehood: decided by findings", vd.findings_judged == 1);
    CHECK("v2 falsehood: proposal unchanged", vd.changed == 0);

    /* 2. claim_contrary_facts — functional claim, one source, other value. */
    const char *tl_contrary =
        "Believes(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Believes). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
    TruthClaim c2 = make_claim("v2", "Believes", "E00", "E02", 1, 0);
    rc = run_audit_then_derive_ex(tl_contrary, &c2, "REFUTES",
                                  "functional value conflict", f, 64, &n, &vd);
    CHECK("v2 contrary: audit ok", rc >= 0);
    CHECK("v2 contrary: REFUTES", strcmp(vd.verdict, "REFUTES") == 0);
    CHECK("v2 contrary: basis claim_contrary_facts",
          strcmp(vd.basis, "claim_contrary_facts") == 0);

    /* 3. no_record_decides — nothing bears on the claim's tuple. */
    const char *tl_absent =
        "LikesAt(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, LikesAt). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
    TruthClaim c3 = make_claim("v3", "WorksHard", "E00", "E01", 0, 0);
    rc = run_audit_then_derive_ex(tl_absent, &c3, "UNKNOWN",
                                  "no record decides", f, 64, &n, &vd);
    CHECK("v2 absent: audit ok", rc >= 0);
    CHECK("v2 absent: UNKNOWN", strcmp(vd.verdict, "UNKNOWN") == 0);
    CHECK("v2 absent: basis no_record_decides",
          strcmp(vd.basis, "no_record_decides") == 0);
    CHECK("v2 absent: decided by findings", vd.findings_judged == 1);

    /* 4. attestation_gap_support — rule 1 as a basis (OC-010). */
    const char *tl_unattested =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "DocText(D00, something_else_entirely).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    rc = run_audit_then_derive_ex(tl_unattested, &c1, "SUPPORTS",
                                  "evidence asserts the claimed tuple",
                                  f, 64, &n, &vd);
    CHECK("v2 gap: audit ok", rc >= 0);
    CHECK("v2 gap: UNKNOWN (demoted)", strcmp(vd.verdict, "UNKNOWN") == 0);
    CHECK("v2 gap: basis attestation_gap_support",
          strcmp(vd.basis, "attestation_gap_support") == 0);
    CHECK("v2 gap: changed", vd.changed == 1);

    /* 5. attested_support — corpus text present, tuple unflagged. */
    const char *tl_attested =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
        "DocText(D00, works_hard_at_night).\n"
        "MentionText(E00, worker).\n"
        "MentionText(E01, night).\n";
    rc = run_audit_then_derive_ex(tl_attested, &c1, "SUPPORTS",
                                  "evidence asserts the claimed tuple",
                                  f, 64, &n, &vd);
    CHECK("v2 attested: audit ok", rc >= 0);
    CHECK("v2 attested: SUPPORTS", strcmp(vd.verdict, "SUPPORTS") == 0);
    CHECK("v2 attested: basis attested_support",
          strcmp(vd.basis, "attested_support") == 0);
    CHECK("v2 attested: decided by findings", vd.findings_judged == 1);
    CHECK("v2 attested: unchanged", vd.changed == 0);

    /* 6. structural_support — grounding not judged (no corpus text). */
    const char *tl_notext =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
    rc = run_audit_then_derive_ex(tl_notext, &c1, "SUPPORTS",
                                  "evidence asserts the claimed tuple",
                                  f, 64, &n, &vd);
    CHECK("v2 notext: audit ok", rc >= 0);
    CHECK("v2 notext: SUPPORTS", strcmp(vd.verdict, "SUPPORTS") == 0);
    CHECK("v2 notext: basis structural_support",
          strcmp(vd.basis, "structural_support") == 0);
    CHECK("v2 notext: detectors declined (judged=0)", vd.findings_judged == 0);

    /* 7. rule_derived_support — support chained by a rule, no Prov row for
     * the exact tuple (attestability not checkable). */
    const char *tl_derived =
        "WorksHard(E00, E01) <- Laboring(E00, E01).\n"
        "Laboring(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Laboring). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
    rc = run_audit_then_derive_ex(tl_derived, &c1, "SUPPORTS",
                                  "evidence asserts the claimed tuple",
                                  f, 64, &n, &vd);
    CHECK("v2 derived: audit ok", rc >= 0);
    CHECK("v2 derived: SUPPORTS", strcmp(vd.verdict, "SUPPORTS") == 0);
    CHECK("v2 derived: basis rule_derived_support",
          strcmp(vd.basis, "rule_derived_support") == 0);

    /* 8. structural_refutes — defensive net: the caller's REFUTES is carried
     * forward with the decline named when no claim-side finding corroborates
     * it (the finding-driven bases cover the reachable REFUTES paths). */
    rc = run_audit_then_derive_ex(tl_attested, &c1, "REFUTES",
                                  "explicit negation witness", f, 64, &n, &vd);
    CHECK("v2 structural refutes: audit ok", rc >= 0);
    CHECK("v2 structural refutes: REFUTES", strcmp(vd.verdict, "REFUTES") == 0);
    CHECK("v2 structural refutes: basis structural_refutes",
          strcmp(vd.basis, "structural_refutes") == 0);
    CHECK("v2 structural refutes: detectors declined", vd.findings_judged == 0);

    /* 9. Polarity guard (OC-036): a NEGATED claim whose negation the evidence
     * confirms is NOT contradicted — no Falsehood finding. */
    const char *tl_neg_ok =
        "!WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvNeg(P1).\n";
    TruthClaim c4 = make_claim("v4", "WorksHard", "E00", "E01", 0, 1);
    rc = run_audit_then_derive_ex(tl_neg_ok, &c4, "SUPPORTS",
                                  "evidence asserts the claimed negation",
                                  f, 64, &n, &vd);
    CHECK("v2 polarity-agree: audit ok", rc >= 0);
    CHECK("v2 polarity-agree: no claim Falsehood",
          count_claim_findings(f, n, "Falsehood") == 0);
    CHECK("v2 polarity-agree: SUPPORTS", strcmp(vd.verdict, "SUPPORTS") == 0);
    CHECK("v2 polarity-agree: unchanged", vd.changed == 0);

    /* 10. Polarity guard, contradiction side: a POSITIVE witness contradicts
     * a negated claim. */
    const char *tl_neg_contra =
        "WorksHard(E00, E01).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
        "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
    rc = run_audit_then_derive_ex(tl_neg_contra, &c4, "REFUTES",
                                  "evidence asserts the claimed tuple",
                                  f, 64, &n, &vd);
    CHECK("v2 polarity-contra: audit ok", rc >= 0);
    CHECK("v2 polarity-contra: claim Falsehood fired",
          count_claim_findings(f, n, "Falsehood") == 1);
    CHECK("v2 polarity-contra: REFUTES", strcmp(vd.verdict, "REFUTES") == 0);
    CHECK("v2 polarity-contra: basis claim_falsehood",
          strcmp(vd.basis, "claim_falsehood") == 0);
}

/* ------------------------------------------------------------------ */
/* Semantic-synonymy service tests (E2 v2 relation similarity). */

static void test_sem_synonymy_basic(void) {
    SemSynonymy *sm = sem_synonymy_create();
    CHECK("sem: create", sm != NULL);
    if (!sm) return;
    int rc = sem_synonymy_train(sm, "evals/truth/sem_synonymy_data.tsv",
                                 128, 500, 0.10f, 0.20f, 20260908u);
    CHECK("sem: train", rc == 0);
    CHECK("sem: vocab > 100", sem_synonymy_n_terms(sm) > 100);

    /* Synonym pairs score high. */
    float s1 = sem_synonymy_similarity(sm, "person", "man");
    float s2 = sem_synonymy_similarity(sm, "Holding", "Using");
    float s3 = sem_synonymy_similarity(sm, "automobile", "car");
    CHECK("sem: person~man > 0.5", s1 > 0.5f);
    CHECK("sem: Holding~Using > 0.5", s2 > 0.5f);
    CHECK("sem: automobile~car > 0.5", s3 > 0.5f);

    /* Non-synonym pairs score low. */
    float n1 = sem_synonymy_similarity(sm, "person", "tool");
    float n2 = sem_synonymy_similarity(sm, "Holding", "BornIn");
    CHECK("sem: person~tool < 0.4", n1 < 0.4f);
    CHECK("sem: Holding~BornIn < 0.4", n2 < 0.4f);

    /* Edge cases. */
    CHECK("sem: identical = 1.0", sem_synonymy_similarity(sm, "person", "person") == 1.0f);
    CHECK("sem: unknown = 0.0", sem_synonymy_similarity(sm, "person", "xyzzy") == 0.0f);

    sem_synonymy_free(sm);
}

static void test_sem_synonymy_persistence(void) {
    SemSynonymy *sm = sem_synonymy_create();
    if (!sm) { CHECK("sem: persist create", 0); return; }
    sem_synonymy_train(sm, "evals/truth/sem_synonymy_data.tsv",
                        128, 500, 0.10f, 0.20f, 20260908u);
    float s1 = sem_synonymy_similarity(sm, "person", "man");
    int rc = sem_synonymy_save(sm, "evals/truth/sem_synonymy_model_test.bin");
    CHECK("sem: save", rc == 0);
    sem_synonymy_free(sm);

    SemSynonymy *sm2 = sem_synonymy_load("evals/truth/sem_synonymy_model_test.bin");
    CHECK("sem: load", sm2 != NULL);
    if (sm2) {
        float s2 = sem_synonymy_similarity(sm2, "person", "man");
        CHECK("sem: loaded sim matches", fabsf(s2 - s1) < 1e-5f);
        sem_synonymy_free(sm2);
    }
}

/* ------------------------------------------------------------------ */
/* 5. Altered Importance — prominence vs actual significance           */
/*    (E3.5 scope g). Each check satisfiable ONLY by the new branch    */
/*    (OC-007 discipline): Paths U (repetition up-shift), D (coverage  */
/*    down-shift), M (monotone flattening) + their decline gates.      */
/* ------------------------------------------------------------------ */
static void test_altered_importance(void) {
    printf("Test: Altered Importance (#5)\n");

    /* Path U — up-shift: one LikesAt tuple cited 3x by ONE source while
     * its siblings get single mentions (relation-typical = 1): fires. */
    {
        const char *tl =
            "LikesAt(E00, E01, T00).\n"
            "LikesAt(E00, E02, T00).\n"
            "LikesAt(E00, E03, T00).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, LikesAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, LikesAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E02). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, LikesAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E03). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, LikesAt). "
            "ProvArg1(P4, E00). ProvArg2(P4, E01). ProvTime(P4, T00).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, LikesAt). "
            "ProvArg1(P5, E00). ProvArg2(P5, E01). ProvTime(P5, T00).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: audit ok", rc >= 0);
        CHECK("altered importance: up-shift fires exactly 1",
              count_findings(f, n, "Altered Importance") == 1);
        for (int i = 0; i < n; i++) {
            if (strcmp(f[i].outpoint, "Altered Importance") != 0) continue;
            CHECK("altered importance: finding carries claim content",
                  strcmp(f[i].relation, "LikesAt") == 0 &&
                  strcmp(f[i].args[0], "E00") == 0 &&
                  strcmp(f[i].args[1], "E01") == 0 && f[i].n_args >= 2);
        }
    }

    /* Path U — proportionate prominence stays silent: p=4 vs T=2 (ratio 2
     * < 3). */
    {
        const char *tl =
            "LikesAt(E00, E01, T00).\n"
            "LikesAt(E00, E02, T00).\n"
            "LikesAt(E00, E03, T00).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, LikesAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, LikesAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E02). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, LikesAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E02). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, LikesAt). "
            "ProvArg1(P4, E00). ProvArg2(P4, E03). ProvTime(P4, T00).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, LikesAt). "
            "ProvArg1(P5, E00). ProvArg2(P5, E03). ProvTime(P5, T00).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, LikesAt). "
            "ProvArg1(P6, E00). ProvArg2(P6, E03). ProvTime(P6, T00).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E00). ProvArg2(P7, E01). ProvTime(P7, T00).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E00). ProvArg2(P8, E01). ProvTime(P8, T00).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E00). ProvArg2(P9, E01). ProvTime(P9, T00).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E00). ProvArg2(P10, E01). ProvTime(P10, T00).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: proportionate repetition stays silent",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 0);
    }

    /* Path D — down-shift via DECLARED Importance(L1): siblings covered by
     * DocText, the major tuple buried (coverage 1/3 < 0.5). */
    {
        const char *tl =
            "Importance(Mentors, L1).\n"
            "Mentors(E00, E01).\n"
            "Mentors(E02, E03).\n"
            "Mentors(E04, E05).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, Mentors). "
            "ProvArg1(P2, E02). ProvArg2(P2, E03).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, Mentors). "
            "ProvArg1(P3, E04). ProvArg2(P3, E05).\n"
            "MentionText(E00, chen). MentionText(E01, li).\n"
            "MentionText(E02, carol). MentionText(E03, dave).\n"
            "MentionText(E04, eve). MentionText(E05, frank).\n"
            "DocText(D00, mentors_carol_dave_eve_frank).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: declared-major burial fires exactly 1",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 1);
    }

    /* Path D — down-shift via SIBLING COVERAGE VARIANCE (no declaration):
     * two covered siblings make the uncovered sibling's burial specific. */
    {
        const char *tl =
            "Mentors(E00, E01).\n"
            "Mentors(E02, E03).\n"
            "Mentors(E04, E05).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, Mentors). "
            "ProvArg1(P2, E02). ProvArg2(P2, E03).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, Mentors). "
            "ProvArg1(P3, E04). ProvArg2(P3, E05).\n"
            "MentionText(E00, chen). MentionText(E01, li).\n"
            "MentionText(E02, carol). MentionText(E03, dave).\n"
            "MentionText(E04, eve). MentionText(E05, frank).\n"
            "DocText(D00, mentors_carol_dave_eve_frank).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: sibling-variance burial fires exactly 1",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 1);
    }

    /* Path D declines: no DocText (no coverage channel at all). */
    {
        const char *tl =
            "Importance(Mentors, L1).\n"
            "Mentors(E00, E01).\n"
            "Mentors(E02, E03).\n"
            "Mentors(E04, E05).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, Mentors). "
            "ProvArg1(P2, E02). ProvArg2(P2, E03).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, Mentors). "
            "ProvArg1(P3, E04). ProvArg2(P3, E05).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: no DocText declines",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 0);
    }

    /* Path D declines: siblings NOT covered (the report covers nothing —
     * Added Inapplicable Data territory, not relative burial). */
    {
        const char *tl =
            "Importance(Mentors, L1).\n"
            "Mentors(E00, E01).\n"
            "Mentors(E02, E03).\n"
            "Mentors(E04, E05).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, Mentors). "
            "ProvArg1(P2, E02). ProvArg2(P2, E03).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, Mentors). "
            "ProvArg1(P3, E04). ProvArg2(P3, E05).\n"
            "MentionText(E00, chen). MentionText(E01, li).\n"
            "MentionText(E02, carol). MentionText(E03, dave).\n"
            "MentionText(E04, eve). MentionText(E05, frank).\n"
            "DocText(D00, mentors_xyzzy).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: no covered siblings declines",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 0);
    }

    /* Path M — monotone flattening: ParentAt(L1) and LikesAt(L4) BOTH at
     * median repetition 3 — different importances weighed equally. */
    {
        const char *tl =
            "Importance(ParentAt, L1).\n"
            "Importance(LikesAt, L4).\n"
            "ParentAt(E00, E01, T00).\n"
            "ParentAt(E01, E02, T01).\n"
            "LikesAt(E02, E03, T02).\n"
            "LikesAt(E03, E04, T03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, ParentAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E01). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, ParentAt). "
            "ProvArg1(P4, E01). ProvArg2(P4, E02). ProvTime(P4, T01).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, ParentAt). "
            "ProvArg1(P5, E01). ProvArg2(P5, E02). ProvTime(P5, T01).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, ParentAt). "
            "ProvArg1(P6, E01). ProvArg2(P6, E02). ProvTime(P6, T01).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E02). ProvArg2(P7, E03). ProvTime(P7, T02).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E02). ProvArg2(P8, E03). ProvTime(P8, T02).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E02). ProvArg2(P9, E03). ProvTime(P9, T02).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E03). ProvArg2(P10, E04). ProvTime(P10, T03).\n"
            "Prov(P11). ProvSrc(P11, S1). ProvRel(P11, LikesAt). "
            "ProvArg1(P11, E03). ProvArg2(P11, E04). ProvTime(P11, T03).\n"
            "Prov(P12). ProvSrc(P12, S1). ProvRel(P12, LikesAt). "
            "ProvArg1(P12, E03). ProvArg2(P12, E04). ProvTime(P12, T03).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: flattening fires exactly 1",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 1);
    }

    /* Path M declines: declared levels too close (span < 2). */
    {
        const char *tl =
            "Importance(ParentAt, L1).\n"
            "Importance(LikesAt, L2).\n"
            "ParentAt(E00, E01, T00).\n"
            "ParentAt(E01, E02, T01).\n"
            "LikesAt(E02, E03, T02).\n"
            "LikesAt(E03, E04, T03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, ParentAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E01). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, ParentAt). "
            "ProvArg1(P4, E01). ProvArg2(P4, E02). ProvTime(P4, T01).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, ParentAt). "
            "ProvArg1(P5, E01). ProvArg2(P5, E02). ProvTime(P5, T01).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, ParentAt). "
            "ProvArg1(P6, E01). ProvArg2(P6, E02). ProvTime(P6, T01).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E02). ProvArg2(P7, E03). ProvTime(P7, T02).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E02). ProvArg2(P8, E03). ProvTime(P8, T02).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E02). ProvArg2(P9, E03). ProvTime(P9, T02).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E03). ProvArg2(P10, E04). ProvTime(P10, T03).\n"
            "Prov(P11). ProvSrc(P11, S1). ProvRel(P11, LikesAt). "
            "ProvArg1(P11, E03). ProvArg2(P11, E04). ProvTime(P11, T03).\n"
            "Prov(P12). ProvSrc(P12, S1). ProvRel(P12, LikesAt). "
            "ProvArg1(P12, E03). ProvArg2(P12, E04). ProvTime(P12, T03).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: narrow level span declines",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 0);
    }

    /* Path M declines: no repetition anywhere (medians 1 — the report
     * never demonstrates it can weigh at all). */
    {
        const char *tl =
            "Importance(ParentAt, L1).\n"
            "Importance(LikesAt, L4).\n"
            "ParentAt(E00, E01, T00).\n"
            "LikesAt(E01, E02, T00).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, LikesAt). "
            "ProvArg1(P2, E01). ProvArg2(P2, E02). ProvTime(P2, T00).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("altered importance: no repetition declines",
              rc >= 0 && count_findings(f, n, "Altered Importance") == 0);
    }
}

/* ------------------------------------------------------------------ */
/* Altered Importance (#5) named-tier order (memo §4 path 5, design    */
/* §4.19). The Importance axis resolves in the declared tier order     */
/* (tier_cmp), exactly as RelReq did in path 3: scalar L1..L2 / span   */
/* >= 2 unchanged (byte-identical); named tiers ordered by TierAbove;  */
/* an incomparable/equal pair DECLINES. Each check is satisfiable ONLY  */
/* by its new tier branch (OC-007 discipline).                         */
/* ------------------------------------------------------------------ */
static void test_altered_importance_tiers(void) {
    printf("Test: Altered Importance (#5) named-tier order\n");

    /* Path M — named-tier flattening fires: Critical and Trivial are
     * strictly ordered (TierAbove(Critical, Trivial)) and both relations
     * sit at median repetition 3 → different importances, equal weight. */
    {
        const char *tl =
            "TierAbove(Critical, Trivial).\n"
            "Importance(ParentAt, Critical).\n"
            "Importance(LikesAt, Trivial).\n"
            "ParentAt(E00, E01, T00).\n"
            "ParentAt(E01, E02, T01).\n"
            "LikesAt(E02, E03, T02).\n"
            "LikesAt(E03, E04, T03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, ParentAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E01). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, ParentAt). "
            "ProvArg1(P4, E01). ProvArg2(P4, E02). ProvTime(P4, T01).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, ParentAt). "
            "ProvArg1(P5, E01). ProvArg2(P5, E02). ProvTime(P5, T01).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, ParentAt). "
            "ProvArg1(P6, E01). ProvArg2(P6, E02). ProvTime(P6, T01).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E02). ProvArg2(P7, E03). ProvTime(P7, T02).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E02). ProvArg2(P8, E03). ProvTime(P8, T02).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E02). ProvArg2(P9, E03). ProvTime(P9, T02).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E03). ProvArg2(P10, E04). ProvTime(P10, T03).\n"
            "Prov(P11). ProvSrc(P11, S1). ProvRel(P11, LikesAt). "
            "ProvArg1(P11, E03). ProvArg2(P11, E04). ProvTime(P11, T03).\n"
            "Prov(P12). ProvSrc(P12, S1). ProvRel(P12, LikesAt). "
            "ProvArg1(P12, E03). ProvArg2(P12, E04). ProvTime(P12, T03).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("tier importance: audit ok", rc >= 0);
        CHECK("tier importance: named flattening fires exactly 1",
              count_findings(f, n, "Altered Importance") == 1);
        int named_msg = 0;
        for (int i = 0; i < n; i++)
            if (strcmp(f[i].outpoint, "Altered Importance") == 0 &&
                strstr(f[i].location, "Critical") != NULL &&
                strstr(f[i].location, "Trivial") != NULL)
                named_msg = 1;
        CHECK("tier importance: finding names the tiers", named_msg);
    }

    /* Path M — INCOMPARABLE named tiers decline: no TierAbove path
     * between Guild and Cabal, so "clearly different" is undefined. */
    {
        const char *tl =
            "Importance(ParentAt, Guild).\n"
            "Importance(LikesAt, Cabal).\n"
            "ParentAt(E00, E01, T00).\n"
            "ParentAt(E01, E02, T01).\n"
            "LikesAt(E02, E03, T02).\n"
            "LikesAt(E03, E04, T03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, ParentAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E01). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, ParentAt). "
            "ProvArg1(P4, E01). ProvArg2(P4, E02). ProvTime(P4, T01).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, ParentAt). "
            "ProvArg1(P5, E01). ProvArg2(P5, E02). ProvTime(P5, T01).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, ParentAt). "
            "ProvArg1(P6, E01). ProvArg2(P6, E02). ProvTime(P6, T01).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E02). ProvArg2(P7, E03). ProvTime(P7, T02).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E02). ProvArg2(P8, E03). ProvTime(P8, T02).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E02). ProvArg2(P9, E03). ProvTime(P9, T02).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E03). ProvArg2(P10, E04). ProvTime(P10, T03).\n"
            "Prov(P11). ProvSrc(P11, S1). ProvRel(P11, LikesAt). "
            "ProvArg1(P11, E03). ProvArg2(P11, E04). ProvTime(P11, T03).\n"
            "Prov(P12). ProvSrc(P12, S1). ProvRel(P12, LikesAt). "
            "ProvArg1(P12, E03). ProvArg2(P12, E04). ProvTime(P12, T03).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("tier importance: incomparable audit ok", rc >= 0);
        CHECK("tier importance: incomparable tiers decline",
              count_findings(f, n, "Altered Importance") == 0);
    }

    /* Path M — EQUAL named tiers decline: both relations at the same
     * tier are not "clearly different", so no flattening. */
    {
        const char *tl =
            "Importance(ParentAt, Standard).\n"
            "Importance(LikesAt, Standard).\n"
            "ParentAt(E00, E01, T00).\n"
            "ParentAt(E01, E02, T01).\n"
            "LikesAt(E02, E03, T02).\n"
            "LikesAt(E03, E04, T03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, ParentAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E01). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, ParentAt). "
            "ProvArg1(P4, E01). ProvArg2(P4, E02). ProvTime(P4, T01).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, ParentAt). "
            "ProvArg1(P5, E01). ProvArg2(P5, E02). ProvTime(P5, T01).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, ParentAt). "
            "ProvArg1(P6, E01). ProvArg2(P6, E02). ProvTime(P6, T01).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E02). ProvArg2(P7, E03). ProvTime(P7, T02).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E02). ProvArg2(P8, E03). ProvTime(P8, T02).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E02). ProvArg2(P9, E03). ProvTime(P9, T02).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E03). ProvArg2(P10, E04). ProvTime(P10, T03).\n"
            "Prov(P11). ProvSrc(P11, S1). ProvRel(P11, LikesAt). "
            "ProvArg1(P11, E03). ProvArg2(P11, E04). ProvTime(P11, T03).\n"
            "Prov(P12). ProvSrc(P12, S1). ProvRel(P12, LikesAt). "
            "ProvArg1(P12, E03). ProvArg2(P12, E04). ProvTime(P12, T03).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("tier importance: equal audit ok", rc >= 0);
        CHECK("tier importance: equal tiers decline",
              count_findings(f, n, "Altered Importance") == 0);
    }

    /* Path M — STACK ON TOP: a named tier above L1 vs scalar L4, both at
     * median 3. The open-ended axis needs no renumbering — Sovereign
     * (above L1) is clearly different from L4. */
    {
        const char *tl =
            "TierAbove(Sovereign, L1).\n"
            "Importance(ParentAt, Sovereign).\n"
            "Importance(LikesAt, L4).\n"
            "ParentAt(E00, E01, T00).\n"
            "ParentAt(E01, E02, T01).\n"
            "LikesAt(E02, E03, T02).\n"
            "LikesAt(E03, E04, T03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, ParentAt). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01). ProvTime(P1, T00).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, ParentAt). "
            "ProvArg1(P2, E00). ProvArg2(P2, E01). ProvTime(P2, T00).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, ParentAt). "
            "ProvArg1(P3, E00). ProvArg2(P3, E01). ProvTime(P3, T00).\n"
            "Prov(P4). ProvSrc(P4, S1). ProvRel(P4, ParentAt). "
            "ProvArg1(P4, E01). ProvArg2(P4, E02). ProvTime(P4, T01).\n"
            "Prov(P5). ProvSrc(P5, S1). ProvRel(P5, ParentAt). "
            "ProvArg1(P5, E01). ProvArg2(P5, E02). ProvTime(P5, T01).\n"
            "Prov(P6). ProvSrc(P6, S1). ProvRel(P6, ParentAt). "
            "ProvArg1(P6, E01). ProvArg2(P6, E02). ProvTime(P6, T01).\n"
            "Prov(P7). ProvSrc(P7, S1). ProvRel(P7, LikesAt). "
            "ProvArg1(P7, E02). ProvArg2(P7, E03). ProvTime(P7, T02).\n"
            "Prov(P8). ProvSrc(P8, S1). ProvRel(P8, LikesAt). "
            "ProvArg1(P8, E02). ProvArg2(P8, E03). ProvTime(P8, T02).\n"
            "Prov(P9). ProvSrc(P9, S1). ProvRel(P9, LikesAt). "
            "ProvArg1(P9, E02). ProvArg2(P9, E03). ProvTime(P9, T02).\n"
            "Prov(P10). ProvSrc(P10, S1). ProvRel(P10, LikesAt). "
            "ProvArg1(P10, E03). ProvArg2(P10, E04). ProvTime(P10, T03).\n"
            "Prov(P11). ProvSrc(P11, S1). ProvRel(P11, LikesAt). "
            "ProvArg1(P11, E03). ProvArg2(P11, E04). ProvTime(P11, T03).\n"
            "Prov(P12). ProvSrc(P12, S1). ProvRel(P12, LikesAt). "
            "ProvArg1(P12, E03). ProvArg2(P12, E04). ProvTime(P12, T03).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("tier importance: stack-on-top audit ok", rc >= 0);
        CHECK("tier importance: stack-on-top fires exactly 1",
              count_findings(f, n, "Altered Importance") == 1);
    }

    /* Path D — named-tier DECLARED-MAJOR burial fires: Mentors declared at
     * Critical (above L1) is major; its datum is buried (coverage 1/3 < 0.5)
     * while siblings are covered. */
    {
        const char *tl =
            "TierAbove(Critical, L1).\n"
            "Importance(Mentors, Critical).\n"
            "Mentors(E00, E01).\n"
            "Mentors(E02, E03).\n"
            "Mentors(E04, E05).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, Mentors). "
            "ProvArg1(P2, E02). ProvArg2(P2, E03).\n"
            "Prov(P3). ProvSrc(P3, S1). ProvRel(P3, Mentors). "
            "ProvArg1(P3, E04). ProvArg2(P3, E05).\n"
            "MentionText(E00, chen). MentionText(E01, li).\n"
            "MentionText(E02, carol). MentionText(E03, dave).\n"
            "MentionText(E04, eve). MentionText(E05, frank).\n"
            "DocText(D00, mentors_carol_dave_eve_frank).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("tier importance: declared-major burial audit ok", rc >= 0);
        CHECK("tier importance: named declared-major burial fires exactly 1",
              count_findings(f, n, "Altered Importance") == 1);
    }

    /* Path D — named tier BELOW L1 is NOT major: Mentors at Minor (L1 above
     * Minor) is not a top tier, and the sole covered sibling is not enough
     * (needs >= 2) — so the burial attribution declines. */
    {
        const char *tl =
            "TierAbove(L1, Minor).\n"
            "Importance(Mentors, Minor).\n"
            "Mentors(E00, E01).\n"
            "Mentors(E02, E03).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Prov(P2). ProvSrc(P2, S1). ProvRel(P2, Mentors). "
            "ProvArg1(P2, E02). ProvArg2(P2, E03).\n"
            "MentionText(E00, chen). MentionText(E01, li).\n"
            "MentionText(E02, carol). MentionText(E03, dave).\n"
            "DocText(D00, mentors_carol_dave).\n";
        TruthFinding f[64];
        int n = 0;
        int rc = run_audit(tl, f, 64, &n);
        CHECK("tier importance: below-L1 audit ok", rc >= 0);
        CHECK("tier importance: below-L1 is not major (declines attribution)",
              count_findings(f, n, "Altered Importance") == 0);
    }
}
/* ------------------------------------------------------------------ */
/* ------------------------------------------------------------------ */
/* P5 — pluspoint layer (dual-of-decline)                              */
/* ------------------------------------------------------------------ */

/* Machinery: the caller-owned scope log, its totals, density, the
 * pluspoint-present rule, and the violation-is-decisive precedence. */
static void test_pluspoint_machinery(void) {
    printf("Test: P5 pluspoint scope-log machinery\n");
    TruthScopeLog log;

    {
        int i, j, ok = 1;
        for (i = 0; i < TRUTH_PLUSPOINT_COUNT; i++) {
            if (!truth_pluspoint_names[i] || !truth_pluspoint_names[i][0]) ok = 0;
            for (j = i + 1; j < TRUTH_PLUSPOINT_COUNT; j++)
                if (strcmp(truth_pluspoint_names[i],
                           truth_pluspoint_names[j]) == 0) ok = 0;
        }
        CHECK("pluspoints: 14 named and distinct", ok);
    }

    /* An empty log is NOT 14 pluspoints: nothing was judged. */
    truth_scope_log_init(&log);
    CHECK("empty log: judged 0", truth_scope_judged_count(&log) == 0);
    CHECK("empty log: density 0.0", truth_scope_density(&log) == 0.0f);
    CHECK("empty log: 0 pluspoints present",
          truth_scope_pluspoints_present(&log) == 0);
    CHECK("empty log: an unjudged datum is not satisfied",
          truth_scope_is_satisfied(&log, PLP_TIME_NOTED, "P1") == 0);

    truth_scope_log_mark(&log, PLP_TIME_NOTED, "P1", 1);
    truth_scope_log_mark(&log, PLP_TIME_NOTED, "P2", 1);
    CHECK("satisfied marks: judged 2", truth_scope_judged_count(&log) == 2);
    CHECK("satisfied marks: density 1.0", truth_scope_density(&log) == 1.0f);
    CHECK("satisfied marks: pluspoint present",
          truth_scope_pluspoints_present(&log) == 1);
    CHECK("satisfied datum query",
          truth_scope_is_satisfied(&log, PLP_TIME_NOTED, "P1") == 1);

    /* A violation anywhere on the pluspoint removes it, and on its own
     * datum it beats any satisfied mark (shared-pluspoint detectors). */
    truth_scope_log_mark(&log, PLP_TIME_NOTED, "P2", 0);
    CHECK("violation: pluspoint no longer present",
          truth_scope_pluspoints_present(&log) == 0);
    CHECK("violation decisive on its datum",
          truth_scope_is_satisfied(&log, PLP_TIME_NOTED, "P2") == 0);

    {
        int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
        int v[TRUTH_PLUSPOINT_COUNT];
        truth_scope_totals(&log, j, s, v);
        CHECK("totals: Time Noted 3 judged = 2 satisfied + 1 violated",
              j[PLP_TIME_NOTED] == 3 && s[PLP_TIME_NOTED] == 2 &&
              v[PLP_TIME_NOTED] == 1);
        CHECK("totals: an unjudged pluspoint stays at zero",
              j[PLP_CORRECT_SOURCE] == 0 && s[PLP_CORRECT_SOURCE] == 0 &&
              v[PLP_CORRECT_SOURCE] == 0);
    }

    /* Over-capacity marks are COUNTED, never silently lost: a truncated log
     * would understate violations and could inflate a pluspoint. */
    truth_scope_log_init(&log);
    for (int i = 0; i < TRUTH_SCOPE_MARKS_CAP + 5; i++)
        truth_scope_log_mark(&log, PLP_ADEQUATE_DATA, "P1", 1);
    CHECK("over-cap: dropped marks counted", log.dropped == 5);
    CHECK("over-cap: log holds exactly the cap",
          log.n == TRUTH_SCOPE_MARKS_CAP);
}

/* The decline contract: a detector whose prerequisites are absent emits NO
 * mark, so its pluspoint is "not judged" — and an unjudged pluspoint is
 * NEVER reported as present (absence of findings is not a pluspoint). */
static void test_pluspoint_decline_no_marks(void) {
    printf("Test: P5 a declined detector emits no pluspoint mark\n");
    /* Mentors is deliberately OUTSIDE the relation set that carries a known
     * class pattern (ParentAt/KnowsAt/LikesAt) — otherwise the class check
     * would legitimately judge the record. */
    const char *tl =
        "Mentors(E00).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, Mentors). ProvArg1(P1, E00).\n";
    TruthFinding f[64];
    TruthScopeLog log;
    int n = 0, rc;
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    CHECK("decline scene: audit ok", rc >= 0);
    CHECK("decline scene: nothing judged (0 marks)",
          truth_scope_judged_count(&log) == 0);
    CHECK("decline scene: 0 pluspoints present",
          truth_scope_pluspoints_present(&log) == 0);
    CHECK("decline scene: no pluspoint claimed for the unjudged record",
          truth_scope_is_satisfied(&log, PLP_RELATED_FACTS_KNOWN, "P1") == 0);
    CHECK("decline scene: no marks were dropped", log.dropped == 0);
}

/* The gate invariant on the REAL detecting path: an outpoint finding on a
 * datum ⇒ its pluspoint is absent on that datum; the same detector's clean
 * datum ⇒ the pluspoint holds there. */
static void test_pluspoint_fire_and_satisfy(void) {
    printf("Test: P5 violated + satisfied marks on the detecting path\n");
    const char *tl =
        "LikesAt(E00).\n"
        "Prov(P1). ProvRel(P1, LikesAt). ProvArg1(P1, E00).\n"
        "LikesAt(E00, E05).\n"
        "Prov(P2). ProvRel(P2, LikesAt). ProvArg1(P2, E00). ProvArg2(P2, E05).\n"
        "SchemaArg2(LikesAt).\n"
        "SlotClass(LikesAt, Arg2, Person).\n"
        "EntityClass(E00, Person). EntityClass(E05, Person).\n";
    TruthFinding f[64];
    TruthScopeLog log;
    int n = 0, rc, j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT];
    truth_scope_log_init(&log);
    truth_engine_set_scope_mark(truth_scope_log_mark, &log);
    rc = run_audit(tl, f, 64, &n);
    truth_engine_set_scope_mark(NULL, NULL);
    CHECK("fire scene: audit ok", rc >= 0);
    CHECK("fire scene: the outpoint still fires exactly once",
          count_findings(f, n, "Omitted Data") == 1);
    CHECK("gate invariant: flagged datum is NOT satisfied",
          truth_scope_is_satisfied(&log, PLP_RELATED_FACTS_KNOWN, "P1") == 0);
    CHECK("gate invariant: the clean judged datum IS satisfied",
          truth_scope_is_satisfied(&log, PLP_RELATED_FACTS_KNOWN, "P2") == 1);
    truth_scope_totals(&log, j, s, v);
    CHECK("fire scene: Related Facts Known judged both records",
          j[PLP_RELATED_FACTS_KNOWN] == 2);
    CHECK("fire scene: 1 satisfied + 1 violated",
          s[PLP_RELATED_FACTS_KNOWN] == 1 &&
          v[PLP_RELATED_FACTS_KNOWN] == 1);
    /* A second detector judged the record that carries the object slot into
     * its own pluspoint. Under §4.18 #14 is DECLARATION-driven and judges a
     * slot only when the record carries it AND SlotClass names its class:
     * P1 (1-arg LikesAt, no ProvArg2) is not judged by #14; P2 (E05 in the
     * object slot, class Person = required) is judged and satisfied. */
    CHECK("fire scene: class-check pluspoint holds on the object-carrying record",
          j[PLP_DATA_IN_SAME_CLASSIFICATION] == 1 &&
          v[PLP_DATA_IN_SAME_CLASSIFICATION] == 0);
}

/* Claim-side "Adequate Data": the evidence pool decides the claim (tuple
 * addressed) ⇒ pluspoint holds; the pool cannot decide it (nothing bears on
 * the subject-relation, or only partial coverage) ⇒ absent. */
static void test_pluspoint_claim_adequate_data(void) {
    printf("Test: P5 Adequate Data on the claim-side path\n");
    /* The KB fact is 2-arg: the claim-side checks match on ARITY as well as
     * arguments (tl_kb_match_neg relaxes NULL arguments, not arity), so a
     * 2-arg claim cannot be decided by a 3-arg record. */
    const char *tl =
        "LikesAt(E00, E05).\n"
        "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, LikesAt). "
        "ProvArg1(P1, E00). ProvArg2(P1, E05).\n";
    TruthFinding f[64];
    TruthScopeLog log;
    int n = 0, rc;

    {
        TruthClaim c = make_claim("101", "LikesAt", "E00", "E05", 0, 0);
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit_claim(tl, &c, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        CHECK("claim addressed: audit ok", rc >= 0);
        CHECK("claim addressed: Adequate Data holds",
              truth_scope_is_satisfied(&log, PLP_ADEQUATE_DATA, "101") == 1);
    }

    {
        /* Same subject, unaddressed value: partial coverage => the deciding
         * datum is missing. */
        TruthClaim c = make_claim("102", "LikesAt", "E00", "E07", 0, 0);
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit_claim(tl, &c, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        CHECK("claim unaddressed: audit ok", rc >= 0);
        CHECK("claim unaddressed: Omitted Data fires",
              count_findings(f, n, "Omitted Data") >= 1);
        CHECK("gate invariant: Adequate Data absent on the flagged claim",
              truth_scope_is_satisfied(&log, PLP_ADEQUATE_DATA, "102") == 0);
    }

    {
        /* Nothing bears on the subject at all: still judged (the pool IS the
         * evidence), still absent. */
        TruthClaim c = make_claim("103", "LikesAt", "E09", "E05", 0, 0);
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit_claim(tl, &c, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        CHECK("claim no bearing: audit ok", rc >= 0);
        CHECK("claim no bearing: Adequate Data absent",
              truth_scope_is_satisfied(&log, PLP_ADEQUATE_DATA, "103") == 0);
    }
}

/* Grounding-path pluspoint marks: #13's satisfied side judges a grounded
 * assertion into BOTH "Applicable Data" and "Data Proven Factual" (the
 * canon's #4/#11 pairing); its finding marks both violated on the offending
 * datum (a violation is decisive per datum); without a DocText layer nothing
 * is judged, and "not judged" is never a pluspoint. */
static void test_pluspoint_grounding_marks(void) {
    printf("Test: P5 Applicable Data + Data Proven Factual on the grounding path\n");
    TruthFinding f[64];
    TruthScopeLog log;
    int n = 0, rc;
    int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT];

    /* Grounded: the assertion's content is attested -> both pluspoints are
     * judged on P1 and hold. */
    {
        const char *tl =
            "WorksHard(E00, E01).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "DocText(D00, works_hard_at_night).\n"
            "MentionText(E00, worker).\n"
            "MentionText(E01, night).\n";
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("grounding hold: audit ok", rc >= 0);
        CHECK("grounding hold: 0 Added Inapplicable Data",
              count_findings(f, n, "Added Inapplicable Data") == 0);
        CHECK("grounding hold: Applicable Data judged once, satisfied",
              j[PLP_APPLICABLE_DATA] == 1 && s[PLP_APPLICABLE_DATA] == 1 &&
              v[PLP_APPLICABLE_DATA] == 0);
        CHECK("grounding hold: Data Proven Factual judged once, satisfied",
              j[PLP_DATA_PROVEN_FACTUAL] == 1 &&
              s[PLP_DATA_PROVEN_FACTUAL] == 1 &&
              v[PLP_DATA_PROVEN_FACTUAL] == 0);
        CHECK("grounding hold: both pluspoints satisfied on P1",
              truth_scope_is_satisfied(&log, PLP_APPLICABLE_DATA, "P1") == 1 &&
              truth_scope_is_satisfied(&log, PLP_DATA_PROVEN_FACTUAL,
                                       "P1") == 1);
    }

    /* Violation: the ungrounded assertion is judged and flagged — the gate
     * invariant holds on #13's path (a finding on a datum => that datum is
     * not satisfied for either pluspoint), while the grounded datum stays
     * satisfied. */
    {
        const char *tl =
            "WorksHard(E00, E01).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n"
            "Meditates(E00, E02).\n"
            "Prov(P2). ProvSrc(P2, S2). ProvRel(P2, Meditates). "
            "ProvArg1(P2, E00). ProvArg2(P2, E02).\n"
            "DocText(D00, works_hard_at_night).\n"
            "MentionText(E00, worker).\n"
            "MentionText(E01, night).\n"
            "MentionText(E02, lotus).\n";
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("grounding fire: audit ok", rc >= 0);
        CHECK("grounding fire: >= 1 Added Inapplicable Data",
              count_findings(f, n, "Added Inapplicable Data") >= 1);
        CHECK("gate invariant: the ungrounded datum is NOT satisfied "
              "(Applicable Data)",
              truth_scope_is_satisfied(&log, PLP_APPLICABLE_DATA, "P2") == 0);
        CHECK("gate invariant: the ungrounded datum is NOT satisfied "
              "(Data Proven Factual)",
              truth_scope_is_satisfied(&log, PLP_DATA_PROVEN_FACTUAL,
                                       "P2") == 0);
        CHECK("grounding fire: the grounded datum stays satisfied",
              truth_scope_is_satisfied(&log, PLP_APPLICABLE_DATA, "P1") == 1 &&
              truth_scope_is_satisfied(&log, PLP_DATA_PROVEN_FACTUAL,
                                       "P1") == 1);
        CHECK("grounding fire: violation counted (judged >= 1, violated > 0)",
              j[PLP_APPLICABLE_DATA] >= 1 && v[PLP_APPLICABLE_DATA] >= 1 &&
              j[PLP_DATA_PROVEN_FACTUAL] >= 1 &&
              v[PLP_DATA_PROVEN_FACTUAL] >= 1);
    }

    /* Decline: no DocText layer -> nothing judged for either pluspoint. */
    {
        const char *tl =
            "WorksHard(E00, E01).\n"
            "Prov(P1). ProvSrc(P1, S1). ProvRel(P1, WorksHard). "
            "ProvArg1(P1, E00). ProvArg2(P1, E01).\n";
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("grounding decline: audit ok", rc >= 0);
        CHECK("grounding decline: Applicable Data not judged",
              j[PLP_APPLICABLE_DATA] == 0);
        CHECK("grounding decline: Data Proven Factual not judged",
              j[PLP_DATA_PROVEN_FACTUAL] == 0);
    }
}

/* Pair-wise "Differences Are Different": #8's judged unit is an entity PAIR
 * (its cover is O(mentions^2), the capacity story in truth_engine.h), so the
 * dual is measured per pair — distinct surfaces ⇒ the pair is judged and the
 * pluspoint holds on it; a near-duplicate surface ⇒ judged and violated (the
 * outpoint fired on that exact datum); no mention layer ⇒ nothing judged, and
 * "not judged" is never a pluspoint. */
static void test_pluspoint_differences_pairs(void) {
    printf("Test: P5 Differences Are Different on the mention-pair path\n");
    TruthFinding f[64];
    TruthScopeLog log;
    int n = 0, rc;
    int j[TRUTH_PLUSPOINT_COUNT], s[TRUTH_PLUSPOINT_COUNT];
    int v[TRUTH_PLUSPOINT_COUNT];

    /* Decline: no mention layer — the pair-level prerequisite is absent. */
    {
        const char *tl_none = "WorksHard(E00, E01).\n";
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl_none, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("pairs decline: audit ok", rc >= 0);
        CHECK("pairs decline: nothing judged (0 marks)",
              truth_scope_judged_count(&log) == 0);
        CHECK("pairs decline: Differences Are Different not judged",
              j[PLP_DIFFERENCES_ARE_DIFFERENT] == 0);
    }

    /* Hold: three distinct surfaces = C(3,2) = 3 judged pairs, all satisfied. */
    {
        const char *tl_distinct =
            "MentionText(E00, alice).\n"
            "MentionText(E01, bernard).\n"
            "MentionText(E02, carla).\n";
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl_distinct, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("pairs hold: audit ok", rc >= 0);
        CHECK("pairs hold: no Assumed Differences finding",
              count_findings(f, n, "Assumed Differences Not Different") == 0);
        CHECK("pairs hold: 3 pairs judged (pairwise cover)",
              j[PLP_DIFFERENCES_ARE_DIFFERENT] == 3);
        CHECK("pairs hold: all 3 satisfied, none violated",
              s[PLP_DIFFERENCES_ARE_DIFFERENT] == 3 &&
              v[PLP_DIFFERENCES_ARE_DIFFERENT] == 0);
        CHECK("pairs hold: pluspoint present",
              truth_scope_pluspoints_present(&log) == 1);
    }

    /* Violation: the duplicate pair is judged and flagged — the gate invariant
     * (a finding on a datum ⇒ that datum is not satisfied) holds on this
     * detector's path too, while the clean pairs stay satisfied, and one
     * violation removes the pluspoint corpus-wide. */
    {
        const char *tl_dup =
            "MentionText(E00, john_smith).\n"
            "MentionText(E01, john_smith).\n"
            "MentionText(E02, carla).\n";
        truth_scope_log_init(&log);
        truth_engine_set_scope_mark(truth_scope_log_mark, &log);
        rc = run_audit(tl_dup, f, 64, &n);
        truth_engine_set_scope_mark(NULL, NULL);
        truth_scope_totals(&log, j, s, v);
        CHECK("pairs violate: audit ok", rc >= 0);
        CHECK("pairs violate: >= 1 Assumed Differences finding",
              count_findings(f, n, "Assumed Differences Not Different") >= 1);
        CHECK("gate invariant: the duplicate pair is NOT satisfied",
              truth_scope_is_satisfied(&log, PLP_DIFFERENCES_ARE_DIFFERENT,
                                       "E00~E01") == 0);
        CHECK("pairs violate: the clean pair stays satisfied",
              truth_scope_is_satisfied(&log, PLP_DIFFERENCES_ARE_DIFFERENT,
                                       "E01~E02") == 1);
        CHECK("pairs violate: pluspoint absent (judged >= 1, violated > 0)",
              j[PLP_DIFFERENCES_ARE_DIFFERENT] >= 1 &&
              v[PLP_DIFFERENCES_ARE_DIFFERENT] >= 1 &&
              truth_scope_pluspoints_present(&log) == 0);
    }
}
/* ======================================================================== */
/* Cross-vocabulary claim bridging tests (design §10)                       */
/* Honest-decline discipline: each test checks that bridging declines       */
/* when it should (no MentionText, low sim, ambiguous tie, already-ids)     */
/* and fires precisely when it should (clear surface→id match).             */
/* ======================================================================== */
static void test_cross_vocab_bridge_no_mentiontext(void) {
    printf("Test: bridge decline — no MentionText\n");
    TruthEntityMatch bridges[8];
    const char *tl = "WonState(time_E02, time_E45).\n";
    TlProgram prog = tl_parse(tl);
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    (void)tl_kb_forward(&kb);

    TruthClaim claim;
    memset(&claim, 0, sizeof(claim));
    snprintf(claim.id, sizeof(claim.id), "c1");
    snprintf(claim.relation, sizeof(claim.relation), "WonState");
    snprintf(claim.args[0], sizeof(claim.args[0]), "Trump");
    snprintf(claim.args[1], sizeof(claim.args[1]), "Michigan");
    claim.n_args = 2;

    int n = truth_claim_bridge(&kb, &claim, bridges, 8, 0.85f);
    CHECK("bridge decline: no MentionText → 0 matches", n == 0);

    tl_kb_free(&kb);
    tl_program_free(&prog);
}

static void test_cross_vocab_bridge_bare_ids(void) {
    printf("Test: bridge decline — bare minted ids\n");
    TruthEntityMatch bridges[8];
    const char *tl =
        "WonState(time_E02, time_E45).\n"
        "MentionText(time_E02, Trump).\n"
        "MentionText(time_E45, Michigan).\n";
    TlProgram prog = tl_parse(tl);
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    (void)tl_kb_forward(&kb);

    TruthClaim claim;
    memset(&claim, 0, sizeof(claim));
    snprintf(claim.id, sizeof(claim.id), "c2");
    snprintf(claim.relation, sizeof(claim.relation), "WonState");
    snprintf(claim.args[0], sizeof(claim.args[0]), "time_E02");
    snprintf(claim.args[1], sizeof(claim.args[1]), "time_E45");
    claim.n_args = 2;

    int n = truth_claim_bridge(&kb, &claim, bridges, 8, 0.85f);
    CHECK("bridge decline: bare minted ids → 0 matches", n == 0);

    tl_kb_free(&kb);
    tl_program_free(&prog);
}

static void test_cross_vocab_bridge_resolve(void) {
    printf("Test: bridge resolve — exact surface match\n");
    TruthEntityMatch bridges[8];
    const char *tl =
        "WonState(time_E02, time_E45).\n"
        "MentionText(time_E02, Trump).\n"
        "MentionText(time_E45, Michigan).\n";
    TlProgram prog = tl_parse(tl);
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    (void)tl_kb_forward(&kb);

    TruthClaim claim;
    memset(&claim, 0, sizeof(claim));
    snprintf(claim.id, sizeof(claim.id), "c3");
    snprintf(claim.relation, sizeof(claim.relation), "WonState");
    snprintf(claim.args[0], sizeof(claim.args[0]), "Trump");
    snprintf(claim.args[1], sizeof(claim.args[1]), "Michigan");
    claim.n_args = 2;

    int n = truth_claim_bridge(&kb, &claim, bridges, 8, 0.85f);
    CHECK("bridge resolve: both surfaces matched", n == 2);
    if (n == 2) {
        CHECK("bridge resolve: arg0 → time_E02",
              strcmp(bridges[0].entity_id, "time_E02") == 0);
        CHECK("bridge resolve: arg1 → time_E45",
              strcmp(bridges[1].entity_id, "time_E45") == 0);
        CHECK("bridge resolve: sim >= 0.85",
              bridges[0].sim >= 0.85f && bridges[1].sim >= 0.85f);
    }

    tl_kb_free(&kb);
    tl_program_free(&prog);
}

static void test_cross_vocab_bridge_tie(void) {
    printf("Test: bridge decline — ambiguous tie\n");
    TruthEntityMatch bridges[8];
    const char *tl =
        "WonState(time_E02, time_E45).\n"
        "WonState(time_E06, time_E45).\n"
        "MentionText(time_E02, Trump).\n"
        "MentionText(time_E06, Trump).\n";
    TlProgram prog = tl_parse(tl);
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    (void)tl_kb_forward(&kb);

    TruthClaim claim;
    memset(&claim, 0, sizeof(claim));
    snprintf(claim.id, sizeof(claim.id), "c4");
    snprintf(claim.relation, sizeof(claim.relation), "WonState");
    snprintf(claim.args[0], sizeof(claim.args[0]), "Trump");
    snprintf(claim.args[1], sizeof(claim.args[1]), "Michigan");
    claim.n_args = 2;

    int n = truth_claim_bridge(&kb, &claim, bridges, 8, 0.85f);
    CHECK("bridge decline: ambiguous tie → 0 matches", n == 0);

    tl_kb_free(&kb);
    tl_program_free(&prog);
}

static void test_cross_vocab_bridge_low_sim(void) {
    printf("Test: bridge decline — low similarity\n");
    TruthEntityMatch bridges[8];
    const char *tl =
        "WonState(time_E02, time_E45).\n"
        "MentionText(time_E02, Obama).\n";
    TlProgram prog = tl_parse(tl);
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    (void)tl_kb_forward(&kb);

    TruthClaim claim;
    memset(&claim, 0, sizeof(claim));
    snprintf(claim.id, sizeof(claim.id), "c5");
    snprintf(claim.relation, sizeof(claim.relation), "WonState");
    snprintf(claim.args[0], sizeof(claim.args[0]), "Trump");
    snprintf(claim.args[1], sizeof(claim.args[1]), "Michigan");
    claim.n_args = 2;

    int n = truth_claim_bridge(&kb, &claim, bridges, 8, 0.85f);
    CHECK("bridge decline: low sim → 0 matches", n == 0);

    tl_kb_free(&kb);
    tl_program_free(&prog);
}

static void test_lexicon_sample_words(void) {
    printf("Test: lexicon TL data — lemma, class, frame for sample words\n");
    TlKB lex;
    char err[256];
    TruthLexEntry e;

    int ok = truth_lexicon_load("resources/data/lexicon.tl", &lex,
                                err, sizeof(err));
    CHECK("lexicon loads through TL parser", ok == 1);
    if (!ok) {
        printf("  lexicon load error: %s\n", err);
        return;
    }

    CHECK("worked resolves to lemma WORK class VERB",
          truth_lexicon_lookup(&lex, "worked", &e) == 1 &&
          strcmp(e.lemma, "WORK") == 0 &&
          strcmp(e.word_class, "VERB") == 0);
    CHECK("worked frame: WORK arity 3 with time slot",
          strcmp(e.pred, "WORK") == 0 && e.arity == 3 && e.has_time == 1 &&
          e.n_slots == 3);
    CHECK("worked slots: subject, with, time",
          strcmp(e.slots[0], "subject") == 0 &&
          strcmp(e.slots[1], "with") == 0 &&
          strcmp(e.slots[2], "time") == 0);

    CHECK("was resolves to lemma BE class COPULA with no frame",
          truth_lexicon_lookup(&lex, "was", &e) == 1 &&
          strcmp(e.lemma, "BE") == 0 &&
          strcmp(e.word_class, "COPULA") == 0 &&
          e.pred[0] == '\0' && e.arity == 0);

    CHECK("actress resolves to lemma ACTRESS class NOUN",
          truth_lexicon_lookup(&lex, "actress", &e) == 1 &&
          strcmp(e.lemma, "ACTRESS") == 0 &&
          strcmp(e.word_class, "NOUN") == 0);
    CHECK("actress frame: ACTRESS arity 2 slots subject, time",
          strcmp(e.pred, "ACTRESS") == 0 && e.arity == 2 &&
          e.has_time == 1 && e.n_slots == 2 &&
          strcmp(e.slots[0], "subject") == 0 &&
          strcmp(e.slots[1], "time") == 0);

    CHECK("artists resolves to lemma ARTIST frame arity 2",
          truth_lexicon_lookup(&lex, "artists", &e) == 1 &&
          strcmp(e.lemma, "ARTIST") == 0 &&
          strcmp(e.pred, "ARTIST") == 0 && e.arity == 2);

    CHECK("totaled frame: TOTAL arity 3 slots subject, at, time",
          truth_lexicon_lookup(&lex, "totaled", &e) == 1 &&
          strcmp(e.pred, "TOTAL") == 0 && e.arity == 3 &&
          strcmp(e.slots[1], "at") == 0 &&
          strcmp(e.slots[2], "time") == 0);

    CHECK("has frame: HAVE arity 4 slots subject, object, in, time",
          truth_lexicon_lookup(&lex, "has", &e) == 1 &&
          strcmp(e.pred, "HAVE") == 0 && e.arity == 4 &&
          e.n_slots == 4 &&
          strcmp(e.slots[1], "object") == 0 &&
          strcmp(e.slots[2], "in") == 0 &&
          strcmp(e.slots[3], "time") == 0);

    CHECK("speakers resolves to lemma SPEAKER class NOUN with no frame",
          truth_lexicon_lookup(&lex, "speakers", &e) == 1 &&
          strcmp(e.lemma, "SPEAKER") == 0 &&
          strcmp(e.word_class, "NOUN") == 0 && e.pred[0] == '\0');

    CHECK("unknown word is not found",
          truth_lexicon_lookup(&lex, "notaword", &e) == 0 &&
          e.lemma[0] == '\0');

    tl_kb_free(&lex);
}

/* Program Target 5 — word-level atom matching. */
static int atom_test_load(const char *tl, TlKB *kb) {
    TlProgram prog = tl_parse(tl);
    if (!tl_program_ok(&prog)) { tl_program_free(&prog); return 0; }
    tl_kb_init(kb);
    tl_kb_load(kb, &prog);
    tl_program_free(&prog);
    if (!kb->ok) { tl_kb_free(kb); return 0; }
    (void)tl_kb_forward(kb);
    return 1;
}

static void test_atom_word_level_matching(void) {
    TlKB lex, kb;
    TruthAtom atom;
    TruthAtomResult res;
    char err[128];
    int ok;
    const char *born_kb =
        "Born__in(E00, E01).\n"
        "Prov(P1). ProvRel(P1, Born__in). ProvArg1(P1, E00).\n"
        "ProvArg2(P1, E01). ProvTime(P1, T00).\n"
        "MentionText(E00, nyc). MentionText(E01, paris).\n";
    const char *compete_kb =
        "Competes__in(E00, E01).\n"
        "Prov(P1). ProvRel(P1, Competes__in). ProvArg1(P1, E00).\n"
        "ProvArg2(P1, E01). ProvTime(P1, T00).\n"
        "MentionText(E00, new_york_knicks). MentionText(E01, eastern_conference).\n"
        "MentionText(E01, atlantic_division).\n";
    const char *dancer_kb =
        "Dancer(E00). MentionText(E00, magic_johnson).\n";
    const char *actor_kb =
        "Actor(E00). Film(E00).\n"
        "Prov(P1). ProvRel(P1, Actor). ProvArg1(P1, E00). ProvTime(P1, T00).\n"
        "MentionText(E00, sean_penn).\n";
    const char *minute_kb =
        "Minute(E00).\n"
        "Prov(P1). ProvRel(P1, Minute). ProvArg1(P1, E00). ProvTime(P1, T00).\n"
        "MentionText(E00, wait).\n";
    const char *time_kb =
        "Born__in(E00, E01).\n"
        "Prov(P1). ProvRel(P1, Born__in). ProvArg1(P1, E00).\n"
        "ProvArg2(P1, E01). ProvTime(P1, T00).\n"
        "MentionText(E00, nyc). MentionText(E01, paris).\n"
        "Before(T00, T01). ExpectedWindow(Born__in, W1, W1).\n";
    const char *born_wild_kb =
        "Born__in(E00, T00).\n"
        "Prov(P1). ProvRel(P1, Born__in). ProvArg1(P1, E00).\n"
        "ProvArg2(P1, T00). ProvTime(P1, T00).\n"
        "MentionText(E00, nyc). MentionText(T00, past).\n";

    printf("Test: Target 5 word-level atom matching\n");
    memset(&lex, 0, sizeof(lex));
    if (!truth_lexicon_load("resources/data/lexicon.tl", &lex, err, sizeof(err))) {
        CHECK("lexicon loads for atom matching", 0);
        return;
    }
    CHECK("lexicon loads for atom matching", 1);

    ok = atom_test_load(born_kb, &kb);
    CHECK("Born in NYC atom matches Born__in fact", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=nyc;in=paris",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    CHECK("Born at NYC does not match the in fact and does not flip", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=nyc;at=paris",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          res.declined == 1 && strcmp(res.verdict, "UNKNOWN") == 0);
    CHECK("absent slot value in the claim is unconstrained and matches", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=nyc;in=-",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    CHECK("absent slot value still checks the named subject", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=paris;in=-",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          res.declined == 1 && strcmp(res.verdict, "UNKNOWN") == 0);
    CHECK("arity mismatch declines no frame fit", ok &&
          truth_atom_parse_fields(&atom, "Born", "4", "subject=nyc;in=paris",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "no frame fit") == 0 && res.declined == 1);
    tl_kb_free(&kb);

    ok = atom_test_load(compete_kb, &kb);
    CHECK("Competes in conference matches at the conference constant", ok &&
          truth_atom_parse_fields(&atom, "Competes", "3",
                                  "subject=new_york_knicks;in=eastern_conference",
                                  "present", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    CHECK("Competes in another conference does not match", ok &&
          truth_atom_parse_fields(&atom, "Competes", "3",
                                  "subject=new_york_knicks;in=unknown_conference",
                                  "present", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "UNKNOWN") == 0 && res.declined == 1);
    tl_kb_free(&kb);

    ok = atom_test_load(dancer_kb, &kb);
    CHECK("WasTapDancer fact with no record time declines time absent UNKNOWN", ok &&
          truth_atom_parse_fields(&atom, "Dancer", "2",
                                  "subject=magic_johnson", "past", "-", "-",
                                  err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "time absent") == 0 &&
          strcmp(res.verdict, "UNKNOWN") == 0 && res.declined == 1);
    CHECK("fused name WasTapDancer is rejected, not split",
          !truth_atom_parse_fields(&atom, "WasTapDancer", "2",
                                   "subject=magic_johnson", "past", "-", "-",
                                   err, sizeof(err)) &&
          strstr(err, "fused name rejected") != NULL);
    tl_kb_free(&kb);

    ok = atom_test_load(actor_kb, &kb);
    CHECK("modifier Film@subject validates as its own predicate", ok &&
          truth_atom_parse_fields(&atom, "Actor", "2", "subject=sean_penn",
                                  "present", "Film@subject=sean_penn", "-",
                                  err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    CHECK("missing modifier fact declines modifier absent", ok &&
          truth_atom_parse_fields(&atom, "Actor", "2", "subject=sean_penn",
                                  "present", "Child@subject=sean_penn", "-",
                                  err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "modifier absent") == 0);
    tl_kb_free(&kb);

    ok = atom_test_load(born_wild_kb, &kb);
    CHECK("wildcard slot matches a fact with one fewer non-time arg", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=nyc;in=-",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    tl_kb_free(&kb);

    ok = atom_test_load(time_kb, &kb);
    CHECK("claim time outside ExpectedWindow declines time conflict", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=nyc;in=paris",
                                  "T02", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "time conflict") == 0 && res.declined == 1);
    CHECK("claim time within ExpectedWindow matches through Before", ok &&
          truth_atom_parse_fields(&atom, "Born", "3", "subject=nyc;in=paris",
                                  "T01", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    tl_kb_free(&kb);

    ok = atom_test_load(minute_kb, &kb);
    CHECK("Minute with declared sense SENSE_MINUTE_01 matches", ok &&
          truth_atom_parse_fields(&atom, "Minute", "2", "subject=wait",
                                  "past", "-", "SENSE_MINUTE_01",
                                  err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.verdict, "SUPPORTS") == 0);
    CHECK("Minute with no sense declines no sense", ok &&
          truth_atom_parse_fields(&atom, "Minute", "2", "subject=wait",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "no sense") == 0 && res.declined == 1);
    CHECK("Minute with wrong sense declines no sense", ok &&
          truth_atom_parse_fields(&atom, "Minute", "2", "subject=wait",
                                  "past", "-", "SENSE_READ_01",
                                  err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "no sense") == 0 && res.declined == 1);
    tl_kb_free(&kb);

    ok = atom_test_load(born_kb, &kb);
    CHECK("unknown word declines unknown word", ok &&
          truth_atom_parse_fields(&atom, "Notaword", "2", "subject=nyc",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "unknown word") == 0 && res.declined == 1);
    CHECK("lexicon word with no frame declines predicate absent", ok &&
          truth_atom_parse_fields(&atom, "Speaker", "2", "subject=nyc",
                                  "past", "-", "-", err, sizeof(err)) &&
          truth_atom_match(&kb, &lex, &atom, 0, 0, &res) &&
          strcmp(res.reason, "predicate absent") == 0 && res.declined == 1);
    tl_kb_free(&kb);
    tl_kb_free(&lex);
}

int main(void) {
    printf("TruthEngine Phase B3 — per-outpoint unit tests\n");
    printf("==============================================\n");

    test_clean_no_false_positives();
    test_omitted_data();
    test_dropped_time();
    test_added_time();
    test_altered_sequence();
    test_contrary_facts();
    test_wrong_source();
    test_named_tiers();
    test_incorrectly_included_datum();
    test_falsehood();
    test_claim_content_populated();
    test_declared_schema_dropped_time();
    test_declared_schema_omitted_data();
    test_ingested_ordering();
    test_claim_side_contrary_facts();
    test_claim_side_falsehood();
    test_claim_side_omitted_data();
    test_grounding_added_inapplicable_data();
    test_assumed_difference();
    test_assumed_identities();
    test_namespace_registration();
    test_assumed_similarities();
    test_wrong_target();
    test_altered_importance();
    test_altered_importance_tiers();
    test_derive_verdict_attested_support();
    test_derive_verdict_v2_bases();
    test_sem_synonymy_basic();
    test_sem_synonymy_persistence();
    test_cross_vocab_bridge_no_mentiontext();
    test_cross_vocab_bridge_bare_ids();
    test_cross_vocab_bridge_resolve();
    test_cross_vocab_bridge_tie();
    test_cross_vocab_bridge_low_sim();

    /* P5 — pluspoint layer (dual-of-decline) */
    test_pluspoint_machinery();
    test_pluspoint_decline_no_marks();
    test_pluspoint_fire_and_satisfy();
    test_pluspoint_grounding_marks();
    test_pluspoint_claim_adequate_data();
    test_pluspoint_differences_pairs();

    /* Program Target 2 — word-level lexicon TL data */
    test_lexicon_sample_words();

    /* Program Target 5 — word-level atom matching */
    test_atom_word_level_matching();

    printf("==============================================\n");
    printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}