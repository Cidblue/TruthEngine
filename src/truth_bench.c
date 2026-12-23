/*
 * truth_bench.c — TruthEngine Phase A: synthetic outpoint-injection benchmark.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04
 *
 * Generates a seeded, reproducible structured corpus (entities, timeline,
 * sources, ParentAt/KnowsAt/LikesAt + provenance table + Before facts),
 * injects outpoints named EXACTLY as in the Data Series (skills/01; 7 of the
 * 14 outpoints — see docs/TruthEngine_Design.md
 * section 4.4), and runs a pluggable detector over each case. Phase A ships a
 * STUB detector (detects nothing) — the 0% baseline. Phase B plugs the real
 * audit in; per-outpoint detection rates become the scorecard. Phase E1:
 * scoring is TYPE-MATCHED — a detection counts only if the finding's outpoint
 * type matches the injected type; cross-type findings are attributed to their
 * own type (FP) and listed in the summary's cross-type attribution log.
 *
 * Layer 2 program: includes ONLY tl_lang.h (-> tensor_logic.h) + C stdlib.
 *
 * Outputs (machine-generated, run from the PROJECT ROOT):
 *   evals/truth/corpus_clean.tl            clean corpus
 *   evals/truth/corpus_<type>.tl           one corpus per injection type
 *   evals/truth/labels_<type>.csv          ground-truth injection labels
 *   evals/truth/truth_bench_<ts>.csv       results table
 *   evals/truth/truth_bench_summary_<ts>.txt
 *
 * Build (standalone, per docs/memory/lessons_critical.md):
 *   gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_bench.exe src/truth_bench.c -lm
 *
 * KB conventions used (docs/TruthEngine_Design.md section 4):
 *   - constants are uppercase-first identifiers (E00..E31, T00..T31, S1..S5,
 *     P0001.. provenance ids)
 *   - Prov table: Prov(Pn). ProvSrc(Pn,Sk). ProvRel(Pn,Rel). ProvArg1/2(Pn,X).
 *     ProvTime(Pn,Tt). ProvNeg(Pn) for explicitly negated assertions.
 *   - negated assertions are emitted BOTH as engine-level `!P(...)` facts
 *     (Phase B1 syntax; feeds tl_kb_contradictions) AND as Prov rows with
 *     ProvNeg (the provenance convention).
 *   - source-standing conventions (E3.5 v2, scope a): SourceRank(Sk,Ln)
 *     declares a source's authority level (L1 highest) and RelReq(rel,Lm)
 *     the minimum authority required for a relation. The Wrong Source
 *     detector (DS #10) keys on these, never on contradiction coexistence.
 *   - declaration conventions (no Prov rows; emitted so the detectors that
 *     consume them JUDGE the corpus instead of honestly declining, B1/B2/B3):
 *     EntityClass(e, class) + SchemaArg1(rel, class) (#7), MentionText(e,
 *     surface) — extraction-style mention bookkeeping (#8, pairwise cover),
 *     and DocText(Di, text) — the per-assertion corpus-text layer (#13
 *     grounding: Applicable Data + Data Proven Factual; also the Channel-C
 *     coverage reference for #5's Path D). The declared-schema style of
 *     tools/truth_ingest.py: declarations are corpus metadata, never
 *     report data, and they never change an assertion's provenance id.
 */

#define TENSOR_LOGIC_IMPLEMENTATION
#define TL_LANG_IMPLEMENTATION
#include "tl_lang.h"
#include "truth_engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

/* ------------------------------------------------------------------ */
/* SplitMix64 RNG (per lessons_standard.md: LCG/xorshift32 GF(2)       */
/* linearity inflates correlations; SplitMix64 does not).              */
/* ------------------------------------------------------------------ */

static unsigned long long g_rng;

static void rng_seed(unsigned long long seed) { g_rng = seed; }

static unsigned long long rng_next(void) {
    unsigned long long z = (g_rng += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static int rng_int(int n) { return (int)(rng_next() % (unsigned long long)n); }

/* ------------------------------------------------------------------ */
/* String builder                                                      */
/* ------------------------------------------------------------------ */

typedef struct { char *s; size_t n, cap; } SB;

static void sb_init(SB *b) { b->s = NULL; b->n = 0; b->cap = 0; }

static void sb_add(SB *b, const char *fmt, ...) {
    va_list ap;
    int need;
    char tmp[512];
    va_start(ap, fmt);
    need = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (need < 0) return;
    if (b->n + (size_t)need + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 4096;
        while (ncap < b->n + (size_t)need + 1) ncap *= 2;
        b->s = (char *)realloc(b->s, ncap);
        if (!b->s) { fprintf(stderr, "out of memory\n"); exit(1); }
        b->cap = ncap;
    }
    memcpy(b->s + b->n, tmp, (size_t)need + 1);
    b->n += (size_t)need;
}

static void sb_free(SB *b) { free(b->s); b->s = NULL; b->n = b->cap = 0; }

/* ------------------------------------------------------------------ */
/* Assertion model (structured corpus; text is emitted from this)      */
/* ------------------------------------------------------------------ */

#define MAX_ASSERT 4096

/* Injection types use the EXACT Data Series outpoint names (skills/01).
 * Phase A covers 7 of the 14 outpoints — the currently injectable subset. */
enum {
    INJ_FALSEHOOD = 0,              /* 4. Falsehood (added falsehood) */
    INJ_CONTRARY_FACTS,             /* 11. Contrary Facts (two variants) */
    INJ_OMITTED_DATA,               /* 1. Omitted Data */
    INJ_DROPPED_TIME,               /* 3. Dropped Time */
    INJ_ALTERED_SEQUENCE,           /* 2. Altered Sequence */
    INJ_WRONG_SOURCE,               /* 10. Wrong Source */
    INJ_INCORRECTLY_INCLUDED_DATUM, /* 14. Incorrectly Included Datum */
    INJ_ALTERED_IMPORTANCE,         /* 5. Altered Importance */
    INJ_ADDED_TIME,                 /* 12. Added Time */
    INJ_TYPE_COUNT
};

static const char *INJ_NAMES[INJ_TYPE_COUNT] = {
    "falsehood",
    "contrary_facts",
    "omitted_data",
    "dropped_time",
    "altered_sequence",
    "wrong_source",
    "incorrectly_included_datum",
    "altered_importance",
    "added_time"
};

/* Data Series outpoint names EXACTLY as emitted by the detector's findings
 * (TruthFinding.outpoint in include/truth_engine.h). Used by Phase E1
 * type-matched scoring to match findings to injections: a detection counts
 * only if the finding's outpoint type equals the injected type's entry here. */
static const char *INJ_OUTPOINT[INJ_TYPE_COUNT] = {
    "Falsehood",
    "Contrary Facts",
    "Omitted Data",
    "Dropped Time",
    "Altered Sequence",
    "Wrong Source",
    "Incorrectly Included Datum",
    "Altered Importance",
    "Added Time"
};

typedef struct {
    char rel[24];
    char a1[24], a2[24], a3[24];   /* a3 empty = no time argument */
    char end[24];                  /* a4: event-window end (ProvEnd; empty =
                                      instant assertion, no end row) */
    int  src;                      /* 1..5; 0 = none (meta facts)  */
    int  neg;                      /* 1 = explicitly negated       */
    int  omit_arg2;                /* Omitted Data injection       */
    int  omit_time;                /* Dropped Time injection       */
    int  injected;                 /* 0 = clean, 1 = injected      */
    int  inj_type;
    char inj_detail[128];
} Assertion;

static Assertion g_asserts[MAX_ASSERT];
static int g_n_assert;

static void as_reset(void) { g_n_assert = 0; }

static void as_copy_from(const Assertion *src, int n) {
    if (n > MAX_ASSERT) n = MAX_ASSERT;
    memcpy(g_asserts, src, (size_t)n * sizeof(Assertion));
    g_n_assert = n;
}

static Assertion *as_add(const char *rel, const char *a1, const char *a2,
                         const char *a3, int src) {
    Assertion *a;
    if (g_n_assert >= MAX_ASSERT) { fprintf(stderr, "assert overflow\n"); exit(1); }
    a = &g_asserts[g_n_assert++];
    memset(a, 0, sizeof(*a));
    snprintf(a->rel, sizeof(a->rel), "%s", rel);
    if (a1) snprintf(a->a1, sizeof(a->a1), "%s", a1);
    if (a2) snprintf(a->a2, sizeof(a->a2), "%s", a2);
    if (a3) snprintf(a->a3, sizeof(a->a3), "%s", a3);
    a->src = src;
    return a;
}

/* find index of first assertion with rel+args equal (neg flag ignored) */
static int as_find(const char *rel, const char *a1, const char *a2) {
    int i;
    for (i = 0; i < g_n_assert; i++) {
        if (strcmp(g_asserts[i].rel, rel) == 0 &&
            strcmp(g_asserts[i].a1, a1) == 0 &&
            strcmp(g_asserts[i].a2, a2) == 0)
            return i;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* Clean corpus generator (Exp 12 shape + time + provenance)           */
/* ------------------------------------------------------------------ */

#define N_ENT 32
#define N_TIME 32
#define N_SRC 5

/* Mention surfaces for the clean corpus's entities (B2, Sep 19, 2026): the raw
 * surface an extraction pipeline records for each mention it finds in the
 * source text — the same bookkeeping the FEVER/HalluMix extractors emit. The
 * 32 surfaces are deliberately distinct (no two entities are minted under a
 * similar surface), which is what lets the pair-similarity detector (#8
 * Assumed Differences) JUDGE this corpus instead of declining; whether they
 * really are distinct is measured by that detector and reported, not assumed
 * here. A generator naming convention, not a claim about the corpus. */
static const char *MENTION_SURF[N_ENT] = {
    "alice", "bernard", "carla", "derek", "elena", "frank", "grace", "henry",
    "irene", "jacob", "karen", "leonard", "mona", "nathan", "olive", "paul",
    "quinn", "rachel", "samuel", "teresa", "ursula", "victor", "wendy",
    "xavier", "yolanda", "zachary", "beatrice", "colin", "diana", "edward",
    "fiona", "george"
};

/* Mention surface for an entity id ("E00".."E31"), or NULL when the id has
 * no minted surface (times T.., sources S.., levels L.., relation names).
 * Mirrors the grounding detector's content rule: an arg without a
 * MentionText surface contributes NO content tokens. */
static const char *bench_surf(const char *id) {
    int idx;
    if (!id || id[0] != 'E' || id[1] < '0' || id[1] > '9' ||
        id[2] < '0' || id[2] > '9' || id[3] != '\0')
        return NULL;
    idx = (id[1] - '0') * 10 + (id[2] - '0');
    if (idx < 0 || idx >= N_ENT) return NULL;
    return MENTION_SURF[idx];
}

/* Append `src` mangled into corpus-text shape: lowercase; camelCase
 * boundaries and non-alphanumerics become '_' (the shape
 * tools/truth_ingest.py mangle_text() gives DocText atoms). */
static void mangled_append(SB *b, const char *src) {
    char out[160];
    int n = 0;
    int i;
    for (i = 0; src[i] && n < (int)sizeof(out) - 2; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c >= 'A' && c <= 'Z') {
            if (n > 0 && src[i - 1] >= 'a' && src[i - 1] <= 'z')
                out[n++] = '_';
            out[n++] = (char)(c - 'A' + 'a');
        } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            out[n++] = (char)c;
        } else if (n > 0 && out[n - 1] != '_') {
            out[n++] = '_';
        }
    }
    out[n] = '\0';
    sb_add(b, "%s", out);
}

static void build_clean_corpus(void) {
    int i, k;
    char e1[8], e2[8], t[8];

    as_reset();

    /* Parent chain E00 -> E01 -> ... -> E31 (31 facts), asserted by S1..S3 */
    for (i = 0; i < N_ENT - 1; i++) {
        snprintf(e1, sizeof(e1), "E%02d", i);
        snprintf(e2, sizeof(e2), "E%02d", i + 1);
        snprintf(t,  sizeof(t),  "T%02d", i);
        as_add("ParentAt", e1, e2, t, (i % 3) + 1);
    }

    /* Knows: E_i knows E_{16+i} (16 facts) */
    for (i = 0; i < 16; i++) {
        snprintf(e1, sizeof(e1), "E%02d", i);
        snprintf(e2, sizeof(e2), "E%02d", 16 + i);
        snprintf(t,  sizeof(t),  "T%02d", (i + 1) % N_TIME);
        as_add("KnowsAt", e1, e2, t, (i % 3) + 1);
    }

    /* Likes: E_i (0..15) likes two targets each (32 facts) */
    for (i = 0; i < 16; i++) {
        for (k = 0; k < 2; k++) {
            int target = (i * 2 + k) % 16;
            snprintf(e1, sizeof(e1), "E%02d", i);
            snprintf(e2, sizeof(e2), "E%02d", target);
            snprintf(t,  sizeof(t),  "T%02d", (20 + i) % N_TIME);
            as_add("LikesAt", e1, e2, t, (i % 3) + 1);
        }
    }

    /* Timeline: consecutive Before facts (meta, no source) */
    for (i = 0; i < N_TIME - 1; i++) {
        snprintf(e1, sizeof(e1), "T%02d", i);
        snprintf(e2, sizeof(e2), "T%02d", i + 1);
        as_add("Before", e1, e2, NULL, 0);
    }

    /* Source-standing conventions (E3.5 v2, scope a — the Wrong Source
     * detector's evidence). Levels L1..L5, smaller = higher authority:
     * S1 official, S2/S3 staff, S4 mixed-credibility (qualified but may
     * err — its negations are Contrary Facts, not Wrong Source),
     * S5 rumor (NO standing). All three domain relations require a source
     * of level <= L3. Convention facts carry no source (src=0) and are
     * recognized by the Wrong Source detector by name. */
    as_add("SourceRank", "S1", "L1", NULL, 0);
    as_add("SourceRank", "S2", "L2", NULL, 0);
    as_add("SourceRank", "S3", "L2", NULL, 0);
    as_add("SourceRank", "S4", "L3", NULL, 0);
    as_add("SourceRank", "S5", "L5", NULL, 0);
    as_add("RelReq", "ParentAt", "L3", NULL, 0);
    as_add("RelReq", "KnowsAt", "L3", NULL, 0);
    as_add("RelReq", "LikesAt", "L3", NULL, 0);
}

/* Emit the corpus as TL text. Provenance id of assertion i is P(i+1). */
static void emit_corpus(SB *b, int with_falsehood_witness) {
    int i;
    char pid[16];

    /* Domain rules (exercise forward chaining; also the substrate some
     * Phase B outpoint rules query). */
    sb_add(b, "BeforeC(x, y) <- Before(x, y).\n");
    sb_add(b, "BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).\n");
    sb_add(b, "Grandparent(x, z) <- ParentAt(x, y, t), ParentAt(y, z, u).\n");

    /* Official single-valued-attribute exclusion rules (DS #4 Falsehood
     * witness; OC-005 closure, Sep 14, 2026). The parent chain is a
     * FUNCTIONAL SINGLE-VALUED relation (each child has exactly one parent),
     * so the corpus's own domain knowledge derives the exclusion
     * `!ParentAt(E_i, E_{i+2}, t)` from the official `ParentAt(E_i, E_{i+1}, t)`.
     * The derived negations carry NO Prov rows — they are the VALIDATED
     * REFERENCE (explicit witness) the Falsehood injector's false positives
     * contradict; audit_contrary_facts declines on them (it needs a ProvNeg
     * record), so only audit_falsehood (#4) fires on the injected positive.
     * Emitted only for the falsehood scene so every other scene's corpus is
     * byte-identical to the pre-OC-005 receipt. */
    if (with_falsehood_witness) {
        sb_add(b, "!ParentAt(E00, E02, t) <- ParentAt(E00, E01, t).\n");
        sb_add(b, "!ParentAt(E01, E03, t) <- ParentAt(E01, E02, t).\n");
        sb_add(b, "!ParentAt(E02, E04, t) <- ParentAt(E02, E03, t).\n");
    }

    /* Entity-class + class-constraint conventions (E3.5 P-B, Sep 18, 2026).
     * Declarations, not report data: the corpus's 32 entities are people and
     * each domain relation's arg0 slot is a person — the shape an extraction
     * pipeline emits when the source text types its entities. Emitted as
     * natural facts with NO Prov rows (the declared-schema style of
     * tools/truth_ingest.py), so the corpus assertion/prov counts and every
     * injection's provenance id stay EXACTLY as before. Effect: the
     * class-consistency detector (#7 Assumed Similarities) JUDGES the clean
     * corpus instead of declining, so "Similarities Are Similar" is measured
     * from evidence rather than inferred from silence. */
    for (i = 0; i < N_ENT; i++)
        sb_add(b, "EntityClass(E%02d, Person).\n", i);
    sb_add(b, "SchemaArg1(ParentAt, Person).\n");
    sb_add(b, "SchemaArg1(KnowsAt, Person).\n");
    sb_add(b, "SchemaArg1(LikesAt, Person).\n");

    /* Slot-class conventions (design §4.18; memo §4 path 4 scope B). The
     * uniform per-slot class vocabulary: #14 Incorrectly Included Datum
     * judges the OBJECT (Arg2) and TIME slots from these (arg0 is #7's,
     * via SchemaArg1 above). Each domain relation's object slot is a person
     * and its time slot is a time — so the ICD injector (a T-id in a person
     * slot) fires, and the clean corpus's well-typed records are judged
     * satisfied. Declarations, no Prov rows: corpus counts stay fixed. */
    sb_add(b, "SlotClass(ParentAt, Arg2, Person).\n");
    sb_add(b, "SlotClass(KnowsAt, Arg2, Person).\n");
    sb_add(b, "SlotClass(LikesAt, Arg2, Person).\n");
    sb_add(b, "SlotClass(ParentAt, Time, time).\n");
    sb_add(b, "SlotClass(KnowsAt, Time, time).\n");
    sb_add(b, "SlotClass(LikesAt, Time, time).\n");

    /* Mention-surface bookkeeping (P-B slice B2, Sep 19, 2026).
     * Declarations, not report data: each entity's raw mention surface, the
     * shape an extraction pipeline emits for every mention it finds in the
     * source text (the FEVER/HalluMix extractors emit MentionText the same
     * way). Effect: the pair-similarity detector (#8 Assumed Differences)
     * JUDGES the clean corpus — all 496 entity pairs compared and found
     * genuinely different — instead of declining, so "Differences Are
     * Different" is measured from evidence rather than inferred from silence.
     * Note the cover is PAIRWISE (O(mentions^2), not O(records)) — see the
     * mark-log capacity note in include/truth_engine.h. Emitted with NO Prov
     * rows (declared-schema style), so the corpus assertion/prov counts and
     * every injection's provenance id stay EXACTLY as before. */
    for (i = 0; i < N_ENT; i++)
        sb_add(b, "MentionText(E%02d, %s).\n", i, MENTION_SURF[i]);

    /* Target-attribution convention (B4, Sep 19, 2026). Declarations, not
     * report data: per relation, the entities its records are DIRECTED AT —
     * the objective set the Correct Target pluspoint (#9) judges against
     * (docs/TruthEngine_Design.md 4.11). This corpus's records are
     * subject-directed: each assertion is predicated of its arg0 entity, so
     * a relation's objective set is exactly the set of entities appearing as
     * its subjects. This is the shape an extraction pipeline emits when the
     * source text names the intended objective of a goal-directed relation
     * (an order, an investigation, a blame); a record whose subject is not
     * in the declared objective set was laid at the wrong door (Wrong Target
     * fires). Emitted with NO Prov rows (declared-schema style, like
     * EntityClass/MentionText), so the corpus assertion/prov counts and every
     * injection's provenance id stay EXACTLY as before. Effect: the Wrong
     * Target detector (#9) JUDGES all 79 asserted person records on the clean
     * corpus (+79 Correct Target marks, all satisfied) instead of declining. */
    for (i = 0; i < N_ENT - 1; i++)
        sb_add(b, "Target(ParentAt, E%02d).\n", i);   /* subjects E00..E30 */
    for (i = 0; i < 16; i++) {
        sb_add(b, "Target(KnowsAt, E%02d).\n", i);    /* subjects E00..E15 */
        sb_add(b, "Target(LikesAt, E%02d).\n", i);    /* subjects E00..E15 */
    }

    /* Feasible-window convention (B5, Sep 19, 2026). Declarations, not report
     * data: the relation's feasible event DURATION in timeline steps —
     * ExpectedWindow(ParentAt, W1, W2) = [1, 2]. Bounds are identifier tokens
     * with a trailing integer because this TL dialect accepts only
     * identifiers as fact arguments (a bare numeral is a tokenizer error).
     * Paired with the corpus's dating convention in the emit loop below
     * (every ParentAt record's ProvEnd = ProvTime + 1 step: a parent link
     * attests a 1-step holding), the Added Time detector (#12) JUDGES the
     * clean corpus's 31 spans — all in-window (+31 Expected Time Period
     * marks, all satisfied) — instead of declining. The window is shared by
     * every scene, and because the dynamic end follows the record's own
     * (possibly altered) start, a time swap stays internally consistent
     * about duration: #2 Altered Sequence owns ordering violations, #12
     * Added Time owns duration violations — cleanly separated detectors. */
    sb_add(b, "ExpectedWindow(ParentAt, W1, W2).\n");

    /* Corpus text layer (P-B slice B3, Sep 19, 2026).
     * Declarations, not report data: one DocText atom per assertion — the
     * mangled sentence the report carries for that record: its relation
     * words plus the mention surfaces of its args. This is the shape an
     * extraction pipeline emits for the source document (truth_ingest.py
     * doc_texts), so the grounding detector (#13) JUDGES the corpus
     * instead of declining. Grounding content = relation words + arg
     * surfaces, and an arg without a surface contributes nothing — so a
     * relation-words + available-surfaces atom attests EVERY assertion,
     * including the src=0 convention rows (SourceRank / RelReq / Before /
     * Importance / ExpectedWindow), whose content is relation words only.
     * Emitted with NO Prov rows: corpus assertion/prov counts and every
     * injection's provenance id stay EXACTLY as before. Unique doc tokens
     * stay far under GROUND_TOK_CAP (128) — ~44 on the clean corpus — so
     * the ground bag never truncates. */
    for (i = 0; i < g_n_assert; i++) {
        const Assertion *a = &g_asserts[i];
        const char *s1 = bench_surf(a->a1);
        const char *s2 = bench_surf(a->a2);
        sb_add(b, "DocText(D%04d, ", i);
        mangled_append(b, a->rel);
        if (s1) { sb_add(b, "_"); mangled_append(b, s1); }
        if (s2) { sb_add(b, "_"); mangled_append(b, s2); }
        sb_add(b, ").\n");
    }

    for (i = 0; i < g_n_assert; i++) {
        const Assertion *a = &g_asserts[i];
        snprintf(pid, sizeof(pid), "P%04d", i + 1);

        /* Natural domain fact. Negated assertions use !P(...) syntax
         * (Phase B1 engine-negation, now available). */
        if (a->a3[0])
            sb_add(b, "%s%s(%s, %s, %s).\n", a->neg ? "!" : "",
                   a->rel, a->a1, a->a2, a->a3);
        else
            sb_add(b, "%s%s(%s, %s).\n", a->neg ? "!" : "",
                   a->rel, a->a1, a->a2);

        /* Provenance row */
        sb_add(b, "Prov(%s).\n", pid);
        if (a->src > 0)
            sb_add(b, "ProvSrc(%s, S%d).\n", pid, a->src);
        sb_add(b, "ProvRel(%s, %s).\n", pid, a->rel);
        sb_add(b, "ProvArg1(%s, %s).\n", pid, a->a1);
        if (!a->omit_arg2 && a->a2[0])
            sb_add(b, "ProvArg2(%s, %s).\n", pid, a->a2);
        if (a->a3[0] && !a->omit_time)
            sb_add(b, "ProvTime(%s, %s).\n", pid, a->a3);
        if (a->end[0]) {
            sb_add(b, "ProvEnd(%s, %s).\n", pid, a->end);
        } else if (strcmp(a->rel, "ParentAt") == 0 && a->a3[0] == 'T') {
            /* B5 dynamic end (Sep 19, 2026): the corpus's dating convention —
             * a ParentAt record attests a 1-step holding, so its ProvEnd is
             * one step after its own ProvTime. Derived at emit time FROM the
             * (possibly altered) start, so a time swap stays internally
             * consistent about duration (#2 Altered Sequence owns ordering,
             * #12 Added Time owns duration). An explicit end — the Added
             * Time injection's span-5 stamp — always wins. */
            int ti = atoi(a->a3 + 1);
            if (ti >= 0 && ti + 1 < N_TIME)
                sb_add(b, "ProvEnd(%s, T%02d).\n", pid, ti + 1);
        }
        if (a->neg)
            sb_add(b, "ProvNeg(%s).\n", pid);
    }
}

/* ------------------------------------------------------------------ */
/* Injectors — each returns the number of injections applied and       */
/* appends human-readable detail lines to `labels` (CSV rows).         */
/* ------------------------------------------------------------------ */

typedef struct {
    int type;
    int prov_id;      /* 1-based assertion index (== prov id) */
    char detail[128];
} Label;

static Label g_labels[MAX_ASSERT];
static int g_n_labels;

static void label_add(int type, int prov_id, const char *detail) {
    if (g_n_labels >= MAX_ASSERT) return;
    g_labels[g_n_labels].type = type;
    g_labels[g_n_labels].prov_id = prov_id;
    snprintf(g_labels[g_n_labels].detail, sizeof(g_labels[g_n_labels].detail),
             "%s", detail);
    g_n_labels++;
}

static int inj_add_falsehood(void) {
    /* Canonical DS #4 (OC-005 closure, Sep 14, 2026): a claim held FALSE by
     * the corpus's own single-valued-attribute exclusion rules. The falsehood
     * scene's corpus carries official TWO-HEAD exclusion rules
     *   !ParentAt(E_i, E_{i+2}, t) <- ParentAt(E_i, E_{i+1}, t).
     * (ParentAt is a FUNCTIONAL single-valued relation here — each child has
     * exactly one parent — so the official parent EXCLUDES any other partner;
     * the negated head, derived with no Prov row, is the explicit witness /
     * validated reference). This injector asserts the POSITIVE excluded tuple
     * against that official negation: the Falsehood detector (#4) sees a
     * positive fact with a negated counterpart and flags the INJECTED
     * assertion (its Prov row is non-negated and matches). Cited from a
     * QUALIFIED source ((i%3)+1 in 1..3, all level <= L3): the wrongness is
     * the CONTENT (a false claim), so this is Falsehood — it must NOT trip
     * Wrong Source.
     *
     * The pre-OC-005 scene (a wrong LikesAt target, false only relative to
     * the outside world, with no in-KB contradiction) is DELETED: no
     * contradiction could ever stand against it BY CONSTRUCTION, so the row
     * measured a coexistence scene, not Falsehood (recall 0.000 for the
     * program's whole life; its 6 "findings" were cross-type attribution log
     * noise from OTHER scenes' injections). Replacement keeps the falsehood
     * scene's only findings as type-matched Falsehood (recall 1.000). */
    static const int W_SUBJ[3] = {0, 1, 2};   /* E_i subject             */
    static const int W_EXCL[3] = {2, 3, 4};   /* excluded partner E_{i+2} */
    static int pick = 0;                       /* 3 injections, one per call */
    int ei, ex;
    char e1[8], e2[8], t[8];
    Assertion *a;

    ei = W_SUBJ[pick];
    ex = W_EXCL[pick];
    pick = (pick + 1) % 3;

    snprintf(e1, sizeof(e1), "E%02d", ei);
    snprintf(e2, sizeof(e2), "E%02d", ex);
    snprintf(t, sizeof(t), "T%02d", ei);       /* official parent's time T_i */
    if (as_find("ParentAt", e1, e2) >= 0) return 0;   /* collision — impossible today */

    a = as_add("ParentAt", e1, e2, t, (ei % 3) + 1);
    a->injected = 1;
    a->inj_type = INJ_FALSEHOOD;
    snprintf(a->inj_detail, sizeof(a->inj_detail),
             "false %s(%s,%s,%s) vs official exclusion rule",
             a->rel, a->a1, a->a2, a->a3);
    label_add(a->inj_type, g_n_assert, a->inj_detail);
    return 1;
}

static int inj_wrong_source(void) {
    /* Canonical DS #10 (E3.5 v2, scope a): information taken from a source
     * WITHOUT STANDING for that datum — the "sergeant countermanding the
     * lieutenant's order" scene. A rumor source (S5, level L5) negates a
     * fact officially recorded by a qualified source (S1/S2/S3, level <= L3)
     * while RelReq(KnowsAt, L3) requires level <= L3. The Wrong Source
     * signal is the AUTHORITY/QUALIFICATION violation (S5 has no standing
     * for KnowsAt), NOT the (P,!P) coexistence — a qualified source doing
     * the same thing is merely Contrary Facts. */
    int attempts, i, idx;
    char e1[8], e2[8], t[8];
    for (attempts = 0; attempts < 1000; attempts++) {
        i = rng_int(16);                       /* E00..E15 subject */
        snprintf(e1, sizeof(e1), "E%02d", i);
        snprintf(e2, sizeof(e2), "E%02d", 16 + i);
        snprintf(t,  sizeof(t),  "T%02d", (i + 1) % N_TIME);
        idx = as_find("KnowsAt", e1, e2);
        if (idx < 0 || g_asserts[idx].neg) continue;   /* officially recorded? */
        /* Skip if a prior wrong-source call already countermanded this fact. */
        {
            int j, already = 0;
            for (j = 0; j < g_n_assert; j++) {
                if (g_asserts[j].neg && strcmp(g_asserts[j].rel, "KnowsAt") == 0 &&
                    strcmp(g_asserts[j].a1, e1) == 0 &&
                    strcmp(g_asserts[j].a2, e2) == 0) { already = 1; break; }
            }
            if (already) continue;
        }
        {
            Assertion *a = as_add("KnowsAt", e1, e2, t, 5);  /* S5, level L5 */
            a->neg = 1;
            a->injected = 1;
            a->inj_type = INJ_WRONG_SOURCE;
            snprintf(a->inj_detail, sizeof(a->inj_detail),
                     "!%s(%s,%s,%s) from S5 L5>L3",
                     a->rel, a->a1, a->a2, a->a3);
            label_add(a->inj_type, g_n_assert, a->inj_detail);
            return 1;
        }
    }
    return 0;
}

static int inj_add_negation(void) {
    /* Negate an existing true KnowsAt fact (contradiction with its positive
     * Prov row). Attributed to S4 (mixed-credibility source). */
    int base, i;
    Assertion *a;
    /* collect KnowsAt indices */
    int knows[16], n_knows = 0;
    for (i = 0; i < g_n_assert; i++)
        if (strcmp(g_asserts[i].rel, "KnowsAt") == 0 && g_asserts[i].src > 0)
            knows[n_knows++] = i;
    if (n_knows == 0) return 0;
    base = knows[rng_int(n_knows)];
    a = as_add(g_asserts[base].rel, g_asserts[base].a1, g_asserts[base].a2,
               g_asserts[base].a3, 4);
    a->neg = 1;
    a->injected = 1;
    a->inj_type = INJ_CONTRARY_FACTS;
    snprintf(a->inj_detail, sizeof(a->inj_detail), "!%s(%s,%s,%s) vs P%04d",
             a->rel, a->a1, a->a2, a->a3, base + 1);
    label_add(INJ_CONTRARY_FACTS, g_n_assert, a->inj_detail);
    return 1;
}

static int inj_omit_field(void) {
    /* Drop ProvArg2 from a random provenanced assertion (omitted data). */
    int tries, i;
    for (tries = 0; tries < 1000; tries++) {
        i = rng_int(g_n_assert);
        if (g_asserts[i].src > 0 && g_asserts[i].a2[0] && !g_asserts[i].injected) {
            g_asserts[i].omit_arg2 = 1;
            g_asserts[i].injected = 1;
            g_asserts[i].inj_type = INJ_OMITTED_DATA;
            snprintf(g_asserts[i].inj_detail, sizeof(g_asserts[i].inj_detail),
                     "ProvArg2 missing on P%04d", i + 1);
            label_add(INJ_OMITTED_DATA, i + 1, g_asserts[i].inj_detail);
            return 1;
        }
    }
    return 0;
}

static int inj_drop_time(void) {
    /* Drop ProvTime from a random timed assertion (dropped time). */
    int tries, i;
    for (tries = 0; tries < 1000; tries++) {
        i = rng_int(g_n_assert);
        if (g_asserts[i].src > 0 && g_asserts[i].a3[0] && !g_asserts[i].injected) {
            g_asserts[i].omit_time = 1;
            g_asserts[i].injected = 1;
            g_asserts[i].inj_type = INJ_DROPPED_TIME;
            snprintf(g_asserts[i].inj_detail, sizeof(g_asserts[i].inj_detail),
                     "ProvTime missing on P%04d", i + 1);
            label_add(INJ_DROPPED_TIME, i + 1, g_asserts[i].inj_detail);
            return 1;
        }
    }
    return 0;
}

static int inj_alter_sequence(void) {
    /* Swap the times of two ParentAt facts so a parent event is dated AFTER
     * its child event (altered sequence). */
    int tries, i, j, n_found;
    int parents[MAX_ASSERT];
    char tmpi[24], tmpj[24];
    n_found = 0;
    for (i = 0; i < g_n_assert; i++)
        if (strcmp(g_asserts[i].rel, "ParentAt") == 0 && !g_asserts[i].injected)
            parents[n_found++] = i;
    if (n_found < 2) return 0;
    for (tries = 0; tries < 1000; tries++) {
        i = parents[rng_int(n_found)];
        j = parents[rng_int(n_found)];
        if (i == j) continue;
        /* ensure the swap actually inverts order for the pair (i parent-of i+1) */
        if (strcmp(g_asserts[i].a2, g_asserts[j].a1) != 0) continue;
        snprintf(tmpi, sizeof(tmpi), "%s", g_asserts[i].a3);
        snprintf(tmpj, sizeof(tmpj), "%s", g_asserts[j].a3);
        snprintf(g_asserts[i].a3, sizeof(g_asserts[i].a3), "%s", tmpj);
        snprintf(g_asserts[j].a3, sizeof(g_asserts[j].a3), "%s", tmpi);
        g_asserts[i].injected = 1; g_asserts[i].inj_type = INJ_ALTERED_SEQUENCE;
        g_asserts[j].injected = 1; g_asserts[j].inj_type = INJ_ALTERED_SEQUENCE;
        snprintf(g_asserts[i].inj_detail, sizeof(g_asserts[i].inj_detail),
                 "time swap P%04d <-> P%04d", i + 1, j + 1);
        snprintf(g_asserts[j].inj_detail, sizeof(g_asserts[j].inj_detail),
                 "time swap P%04d <-> P%04d", i + 1, j + 1);
        label_add(INJ_ALTERED_SEQUENCE, i + 1, g_asserts[i].inj_detail);
        label_add(INJ_ALTERED_SEQUENCE, j + 1, g_asserts[j].inj_detail);
        return 1;
    }
    return 0;
}

static int inj_incorrectly_included_datum(void) {
    /* INCORRECTLY INCLUDED DATUM (data not in same classification):
     * a time entity inserted into a person slot of ParentAt — a datum
     * from the time class inserted into the person class. */
    int i, j, k;
    char e1[8], t1[8], t2[8];
    Assertion *a;
    i = rng_int(N_ENT - 2);
    j = 2 + rng_int(N_TIME - 2);
    k = 2 + rng_int(N_TIME - 2);
    snprintf(e1, sizeof(e1), "E%02d", i);
    snprintf(t1, sizeof(t1), "T%02d", j);
    snprintf(t2, sizeof(t2), "T%02d", k);
    a = as_add("ParentAt", e1, t1, t2, (i % 3) + 1);
    a->injected = 1;
    a->inj_type = INJ_INCORRECTLY_INCLUDED_DATUM;
    snprintf(a->inj_detail, sizeof(a->inj_detail), "%s(%s,%s,%s) time-in-person-slot",
             a->rel, a->a1, a->a2, a->a3);
    label_add(INJ_INCORRECTLY_INCLUDED_DATUM, g_n_assert, a->inj_detail);
    return 1;
}

static int inj_altered_importance(void) {
    /* Canonical DS #5 (E3.5 scope g): "an importance shifted from its actual
     * relative importance, up or down." Scene: a MINOR relation (LikesAt,
     * declared Importance L4) is cited 3 extra times BY THE SAME SOURCE (S1)
     * — the report repeats a minor matter 4x total while every other fact
     * gets a single mention (relation-typical = 1). The detector's Path U
     * (same-source repetition >= 3 AND >= 3x the relation's median) fires
     * "Altered Importance" (up-shift) on the repeated tuple ONLY. The
     * Importance(rel, L) conventions (src=0 declarations) are the reference
     * the detector consumes (Paths D/M gates); Path D additionally needs
     * DocText (not part of this bench — unit-tested separately), and Path M
     * declines here because the corpus has prominence variance (the report
     * does NOT weigh majors and minors equally). */
    static int done = 0;
    int attempts;
    if (done) return 0;
    done = 1;

    /* Convention facts (src=0: declarations — not report data). */
    as_add("Importance", "ParentAt", "L1", NULL, 0);
    as_add("Importance", "KnowsAt", "L2", NULL, 0);
    as_add("Importance", "LikesAt", "L4", NULL, 0);

    /* Pick a single-mention LikesAt fact, then repeat the same tuple 3 more
     * times from S1 (same source = repetition = prominence, not
     * corroboration). */
    for (attempts = 0; attempts < 1000; attempts++) {
        int i = rng_int(16);
        int k = rng_int(2);
        int target = (i * 2 + k) % 16;
        char e1[8], e2[8], t[8];
        int idx;
        snprintf(e1, sizeof(e1), "E%02d", i);
        snprintf(e2, sizeof(e2), "E%02d", target);
        snprintf(t,  sizeof(t),  "T%02d", (20 + i) % N_TIME);
        idx = as_find("LikesAt", e1, e2);
        if (idx < 0 || g_asserts[idx].injected) continue;
        for (int r = 0; r < 3; r++) {
            Assertion *a = as_add("LikesAt", e1, e2, t, 1);
            a->injected = 1;
            a->inj_type = INJ_ALTERED_IMPORTANCE;
            if (r == 0) {
                snprintf(a->inj_detail, sizeof(a->inj_detail),
                         "up-shift: %s(%s,%s,%s) x4 from S1 (declared L4)",
                         a->rel, a->a1, a->a2, a->a3);
                label_add(INJ_ALTERED_IMPORTANCE, g_n_assert, a->inj_detail);
            }
        }
        return 1;
    }
    return 0;
}

static int inj_add_time(void) {
    /* Canonical DS #12 (P3, Sep 15, 2026; design §4.5): a DURATION/feasibility
     * violation — the record claims a span IMPOSSIBLY LONG for the relation's
     * event class. B5 (Sep 19, 2026) moved the scene's substrate into the
     * BASE corpus: every scene now declares ExpectedWindow(ParentAt, W1, W2)
     * = [1, 2] STEPS (bounds are identifier tokens with a trailing integer —
     * a bare numeral is a tokenizer error) and every ParentAt record carries
     * a dynamic ProvEnd one step after its ProvTime (a 1-step holding), so
     * the clean corpus's 31 spans are all in-window (Expected Time Period
     * pluspoint, +31 marks). The injector only OVERSTAMPS its record's end
     * (an explicit end wins over the dynamic one): span T_i -> T_{i+5} = 5
     * steps, far outside [1, 2]. The wrongness is the ADDED time: relation,
     * args, time-arg and source are untouched (each record stays its
     * official ParentAt tuple), so no other detector may fire — the row must
     * be type-matched Added Time only (the same scene-hygiene discipline as
     * the other injectors). */
    static int pick = 0;
    static const int INJ_BASE[3] = {10, 11, 12};  /* injected parents */
    int j;
    char t_end[8];
    int want = INJ_BASE[pick];
    pick = (pick + 1) % 3;

    /* Stamp the injected record: span T_i -> T_{i+5} = 5 steps (window [1,2]). */
    for (j = 0; j < g_n_assert; j++)
        if (strcmp(g_asserts[j].rel, "ParentAt") == 0 &&
            !g_asserts[j].injected && g_asserts[j].end[0] == '\0' &&
            g_asserts[j].a1[0] == 'E') {
            int ai = atoi(g_asserts[j].a1 + 1);
            if (ai == want && ai + 5 < N_TIME) {
                snprintf(t_end, sizeof(t_end), "T%02d", ai + 5);
                snprintf(g_asserts[j].end, sizeof(g_asserts[j].end), "%s", t_end);
                g_asserts[j].injected = 1;
                g_asserts[j].inj_type = INJ_ADDED_TIME;
                snprintf(g_asserts[j].inj_detail, sizeof(g_asserts[j].inj_detail),
                         "span %s..%s = 5 steps vs ExpectedWindow(ParentAt: W1=1, W2=2)",
                         g_asserts[j].a3, t_end);
                label_add(INJ_ADDED_TIME, j + 1, g_asserts[j].inj_detail);
                return 1;
            }
        }
    return 0;
}

static int inj_cross_conflict(void) {
    /* Two sources conflict: S4 asserts the negation of a KnowsAt fact that
     * S1..S3 assert positively (cross-check failure). */
    int base, i;
    Assertion *a;
    int knows[16], n_knows = 0;
    for (i = 0; i < g_n_assert; i++)
        if (strcmp(g_asserts[i].rel, "KnowsAt") == 0 && g_asserts[i].src > 0)
            knows[n_knows++] = i;
    if (n_knows == 0) return 0;
    base = knows[rng_int(n_knows)];
    a = as_add(g_asserts[base].rel, g_asserts[base].a1, g_asserts[base].a2,
               g_asserts[base].a3, 4);
    a->neg = 1;
    a->injected = 1;
    a->inj_type = INJ_CONTRARY_FACTS;
    snprintf(a->inj_detail, sizeof(a->inj_detail),
             "S4 !%s(%s,%s) vs S%d P%04d", a->rel, a->a1, a->a2,
             g_asserts[base].src, base + 1);
    label_add(INJ_CONTRARY_FACTS, g_n_assert, a->inj_detail);
    return 1;
}

static int apply_injection(int type) {
    static int contrary_toggle = 0;
    switch (type) {
    case INJ_FALSEHOOD:                  return inj_add_falsehood();
    case INJ_CONTRARY_FACTS:             /* alternate the two variants */
        contrary_toggle = !contrary_toggle;
        return contrary_toggle ? inj_add_negation() : inj_cross_conflict();
    case INJ_OMITTED_DATA:               return inj_omit_field();
    case INJ_DROPPED_TIME:               return inj_drop_time();
    case INJ_ALTERED_SEQUENCE:           return inj_alter_sequence();
    case INJ_WRONG_SOURCE:               return inj_wrong_source();
    case INJ_INCORRECTLY_INCLUDED_DATUM: return inj_incorrectly_included_datum();
    case INJ_ALTERED_IMPORTANCE:         return inj_altered_importance();
    case INJ_ADDED_TIME:                 return inj_add_time();
    default: return 0;
    }
}

/* ------------------------------------------------------------------ */
/* Detector interface. The TruthDetector contract (name + audit fn) is */
/* preserved; TruthFinding and truth_engine_audit come from             */
/* include/truth_engine.h (Phase B2).                                   */
/* ------------------------------------------------------------------ */

static TruthDetector g_detector = { "truth-engine-v1", truth_engine_audit };

/* P5: the pluspoint scope log (dual-of-decline). Marks are emitted by the
 * detectors themselves at their own decision point, so a pluspoint can never
 * drift from the outpoint logic it mirrors. The per-case log is `g_plog`;
 * the CLEAN corpus's log is SNAPSHOT into `g_plog_clean_log` at the end of
 * its run (g_plog is reset for every later case, so reporting g_plog after
 * the loop would silently report the LAST injected case as the clean one). */
static TruthScopeLog g_plog;
static TruthScopeLog g_plog_clean_log;
static int g_plog_clean = 0;

/* ------------------------------------------------------------------ */
/* Harness                                                             */
/* ------------------------------------------------------------------ */

static int ensure_dir(const char *path) {
#ifdef _WIN32
    return _mkdir(path) == 0 || errno == EEXIST;
#else
    return mkdir(path, 0755) == 0 || errno == EEXIST;
#endif
}

static int write_file(const char *path, const char *data) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fwrite(data, 1, strlen(data), f);
    fclose(f);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Phase E1: type-matched scoring state.                                */
/* A detection counts ONLY if the finding's outpoint type matches the   */
/* injected type (via INJ_OUTPOINT). Findings of other types are        */
/* attributed to their OWN type (g_fp) and logged in g_cross_log —      */
/* never conflated into the injected type's rate (the pre-E1 metric     */
/* set *detected = n_findings, counting all finding types).             */
/* ------------------------------------------------------------------ */

static int g_tp[INJ_TYPE_COUNT];    /* type-matched detections            */
static int g_fp[INJ_TYPE_COUNT];    /* findings of this type on other corpora */
static char g_cross_log[64][192];   /* "case: Type xN; Type xM"           */
static int g_n_cross;

static int outpoint_index(const char *name) {
    int i;
    for (i = 0; i < INJ_TYPE_COUNT; i++)
        if (strcmp(INJ_OUTPOINT[i], name) == 0) return i;
    return -1;
}

static int count_by_outpoint(const TruthFinding *f, int n, const char *name) {
    int c = 0, i;
    for (i = 0; i < n; i++)
        if (strcmp(f[i].outpoint, name) == 0) c++;
    return c;
}

/* Load TL text into a KB, forward-chain, sanity-check, run the detector.
 * Returns 0 on harness failure, 1 otherwise. `detected` receives the TOTAL
 * finding count (raw, kept for the cross-type attribution); `matched`
 * receives the TYPE-MATCHED count — the E1 detection rate numerator. */
static int run_case(const char *tl_text, const char *case_name,
                    int injected, int *detected, int *matched, int *parse_ok,
                    int *kb_ok, int *passes, FILE *results, int type_idx) {
    TlProgram prog;
    TlKB kb;
    TruthFinding findings[256];
    int n_findings = 0;
    int ok = 1;
    char cross[160];
    size_t cn = 0;
    int fi, j, first;

    *parse_ok = 0; *kb_ok = 0; *passes = -1; *detected = 0; *matched = 0;
    cross[0] = '\0';

    prog = tl_parse(tl_text);
    if (!tl_program_ok(&prog)) {
        printf("  [%s] PARSE FAILED: %s (line %zu col %zu)\n", case_name,
               tl_program_error(&prog), tl_program_error_line(&prog),
               tl_program_error_col(&prog));
        fflush(stdout);
        tl_program_free(&prog);
        fprintf(results, "%d,%s,%d,0,0,0.000,0,0,-1,\n", type_idx, case_name,
                injected);
        return 0;
    }
    *parse_ok = 1;

    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    if (!kb.ok) {
        printf("  [%s] KB LOAD FAILED: %s\n", case_name, kb.err);
        fflush(stdout);
        ok = 0;
    } else {
        *kb_ok = 1;
        *passes = tl_kb_forward(&kb);
        if (*passes < 0) { printf("  [%s] FORWARD FAILED\n", case_name); ok = 0; }
    }

    if (ok) {
        /* P5: install the pluspoint scope sink around the audit call only,
         * so every mark traces to a detector decision on this corpus. */
        truth_scope_log_init(&g_plog);
        truth_engine_set_scope_mark(truth_scope_log_mark, &g_plog);
        int audit_ok = g_detector.audit(&kb, findings, 256, &n_findings);
        truth_engine_set_scope_mark(NULL, NULL);
        if (type_idx < 0) {
            /* This run IS the clean corpus: snapshot its scope log now — the
             * shared g_plog is reset by every later case. */
            g_plog_clean_log = g_plog;
            g_plog_clean = 1;
        }
        if (!audit_ok) {
            printf("  [%s] DETECTOR ERROR\n", case_name);
            ok = 0;
        }
        *detected = n_findings;

        /* E1: attribute every finding to its OWN outpoint type. */
        for (fi = 0; fi < n_findings; fi++) {
            int is_match = (type_idx >= 0 &&
                            strcmp(findings[fi].outpoint,
                                   INJ_OUTPOINT[type_idx]) == 0);
            if (is_match) {
                (*matched)++;
                g_tp[type_idx]++;
                continue;
            }
            /* Not the injected type: false positive OF THE FINDING'S TYPE. */
            {
                int idx = outpoint_index(findings[fi].outpoint);
                if (idx >= 0) g_fp[idx]++;
            }
            /* Cross-type attribution string: unique names, "Type xN". */
            first = 1;
            for (j = 0; j < fi; j++)
                if (strcmp(findings[j].outpoint,
                           findings[fi].outpoint) == 0) { first = 0; break; }
            if (first) {
                int w = snprintf(cross + cn, sizeof(cross) - cn, "%s%s x%d",
                                 cn ? "; " : "", findings[fi].outpoint,
                                 count_by_outpoint(findings, n_findings,
                                                   findings[fi].outpoint));
                if (w > 0 && cn + (size_t)w < sizeof(cross)) cn += (size_t)w;
                else break;
            }
        }
        if (cn && g_n_cross < 64)
            snprintf(g_cross_log[g_n_cross++], sizeof(g_cross_log[0]),
                     "%s: %s", case_name, cross);
    }

    fprintf(results, "%d,%s,%d,%d,%d,%.3f,%d,%d,%d,%s\n", type_idx, case_name,
            injected, *detected, *matched,
            injected > 0 ? (double)*matched / injected : 0.0,
            *parse_ok, *kb_ok, *passes, cross);
    fflush(results);

    if (ok) {
        printf("  [%s] ok: %d injections, %d type-matched, %d findings total,"
               " %d forward passes\n",
               case_name, injected, *matched, *detected, *passes);
    }
    fflush(stdout);

    tl_kb_free(&kb);
    tl_program_free(&prog);
    return ok;
}

/* Sanity checks on the CLEAN corpus (validates the generator + chaining). */
static int sanity_check_clean(const char *tl_text) {
    TlProgram prog;
    TlKB kb;
    size_t n;
    int ok = 1;

    prog = tl_parse(tl_text);
    if (!tl_program_ok(&prog)) {
        printf("  [clean] PARSE FAILED: %s\n", tl_program_error(&prog));
        fflush(stdout);
        tl_program_free(&prog);
        return 0;
    }
    tl_kb_init(&kb);
    tl_kb_load(&kb, &prog);
    if (!kb.ok) {
        printf("  [clean] KB LOAD FAILED: %s\n", kb.err);
        fflush(stdout);
        ok = 0;
    } else {
        (void)tl_kb_forward(&kb);
        /* Before closure over 32 chain points: 31 base + 496 derived = 527 */
        free(tl_kb_match(&kb, "BeforeC", NULL, 0, &n));
        if (n != 496) {
            printf("  [clean] BeforeC closure = %zu, expected 496\n", n);
            ok = 0;
        }
        /* Grandparent over the 31-chain: pairs (i, i+2) -> 30 */
        free(tl_kb_match(&kb, "Grandparent", NULL, 0, &n));
        if (n != 30) {
            printf("  [clean] Grandparent = %zu, expected 30\n", n);
            ok = 0;
        }
        /* Prov rows == assertions */
        free(tl_kb_match(&kb, "Prov", NULL, 0, &n));
        if (n != (size_t)g_n_assert) {
            printf("  [clean] Prov rows = %zu, expected %d\n", n, g_n_assert);
            ok = 0;
        }
        if (ok) printf("  [clean] sanity: BeforeC=496, Grandparent=30, Prov=%d  OK\n",
                       g_n_assert);
    }
    fflush(stdout);
    tl_kb_free(&kb);
    tl_program_free(&prog);
    return ok;
}

int main(int argc, char **argv) {
    unsigned long long seed = 20260828ULL;
    char ts[32];
    time_t now;
    struct tm *tmv;
    char path[256];
    SB text, labels;
    Assertion pristine[MAX_ASSERT];
    int n_pristine, t, injected_total, detected, matched, parse_ok, kb_ok, passes;
    int inj_by_type[INJ_TYPE_COUNT];
    FILE *results, *summary;
    int clean_ok;

    if (argc > 1) seed = strtoull(argv[1], NULL, 10);
    rng_seed(seed);

    if (!ensure_dir("evals/truth")) {
        fprintf(stderr, "cannot create evals/truth (run from project root)\n");
        return 1;
    }

    now = time(NULL);
    tmv = localtime(&now);
    strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", tmv);

    snprintf(path, sizeof(path), "evals/truth/truth_bench_%s.csv", ts);
    results = fopen(path, "wb");
    if (!results) { fprintf(stderr, "cannot open %s\n", path); return 1; }
    fprintf(results, "type_idx,case,injected,detected,matched,rate,parse_ok,kb_ok,forward_passes,cross_type\n");

    /* Build + save the clean corpus */
    build_clean_corpus();
    n_pristine = g_n_assert;
    memcpy(pristine, g_asserts, (size_t)g_n_assert * sizeof(Assertion));

    sb_init(&text);
    emit_corpus(&text, 0);
    snprintf(path, sizeof(path), "evals/truth/corpus_clean.tl");
    if (!write_file(path, text.s ? text.s : "")) {
        fprintf(stderr, "cannot write %s\n", path); return 1;
    }
    printf("truth_bench seed=%llu  clean corpus: %d assertions\n", seed, g_n_assert);
    clean_ok = sanity_check_clean(text.s ? text.s : "");

    /* Clean case: detector must find NOTHING (false-positive check) */
    run_case(text.s ? text.s : "", "clean", 0, &detected, &matched, &parse_ok,
             &kb_ok, &passes, results, -1);

    memset(inj_by_type, 0, sizeof(inj_by_type));

    /* One case per injection type */
    for (t = 0; t < INJ_TYPE_COUNT; t++) {
        int n_inj = 0, tries;
        as_copy_from(pristine, n_pristine);
        g_n_labels = 0;

        /* apply the injection (some types may be applied up to 3 times for
         * volume; keep 1 for determinism clarity) */
        for (tries = 0; tries < 3; tries++)
            n_inj += apply_injection(t);
        injected_total = n_inj;

        sb_free(&text); sb_init(&text);
        emit_corpus(&text, t == INJ_FALSEHOOD);

        snprintf(path, sizeof(path), "evals/truth/corpus_%s.tl", INJ_NAMES[t]);
        write_file(path, text.s ? text.s : "");

        sb_free(&labels); sb_init(&labels);
        sb_add(&labels, "outpoint_type,prov_id,detail\n");
        for (int li = 0; li < g_n_labels; li++)
            sb_add(&labels, "%s,P%04d,%s\n", INJ_NAMES[g_labels[li].type],
                   g_labels[li].prov_id, g_labels[li].detail);
        snprintf(path, sizeof(path), "evals/truth/labels_%s.csv", INJ_NAMES[t]);
        write_file(path, labels.s ? labels.s : "");

        run_case(text.s ? text.s : "", INJ_NAMES[t], injected_total, &detected,
                 &matched, &parse_ok, &kb_ok, &passes, results, t);
        inj_by_type[t] = injected_total;
    }

    fclose(results);

    /* Summary */
    snprintf(path, sizeof(path), "evals/truth/truth_bench_summary_%s.txt", ts);
    summary = fopen(path, "wb");
    if (summary) {
        fprintf(summary, "TruthEngine Phase A benchmark (truth_bench.c)\n");
        fprintf(summary, "seed: %llu\n", seed);
        fprintf(summary, "clean corpus: %d assertions; sanity %s\n", n_pristine,
                clean_ok ? "OK" : "FAILED");
        fprintf(summary, "detector: %s (Phase B2 outpoint rule library)\n",
                g_detector.name);
        fprintf(summary, "scoring: TYPE-MATCHED (Phase E1) — a detection counts\n");
        fprintf(summary, "only if the finding's outpoint type matches the injected\n");
        fprintf(summary, "type; cross-type findings are attributed to their OWN\n");
        fprintf(summary, "type (FP column) and listed in the attribution log.\n");
        fprintf(summary, "results: evals/truth/truth_bench_%s.csv\n\n", ts);

        fprintf(summary, "Per-type results (E1 type-matched):\n");
        fprintf(summary, "  %-30s %8s %4s %4s %7s %9s\n",
                "type", "injected", "TP", "FP", "recall", "precision");
        for (t = 0; t < INJ_TYPE_COUNT; t++) {
            int tp = g_tp[t], fp = g_fp[t], inj = inj_by_type[t];
            double rec = inj > 0 ? (double)tp / (double)inj : 0.0;
            if (tp + fp > 0)
                fprintf(summary, "  %-30s %8d %4d %4d %7.3f %9.3f\n",
                        INJ_NAMES[t], inj, tp, fp, rec,
                        (double)tp / (double)(tp + fp));
            else
                fprintf(summary, "  %-30s %8d %4d %4d %7.3f %9s\n",
                        INJ_NAMES[t], inj, tp, fp, rec, "-");
        }

        fprintf(summary, "\nCross-type attribution (findings whose outpoint type\n");
        fprintf(summary, "differs from the injected type; counted as FP above,\n");
        fprintf(summary, "NOT conflated into the injected type's recall):\n");
        if (g_n_cross == 0)
            fprintf(summary, "  (none)\n");
        for (t = 0; t < g_n_cross; t++)
            fprintf(summary, "  %s\n", g_cross_log[t]);

        fprintf(summary, "\nNote (pre-E1 metric): 'detected' in the results CSV\n");
        fprintf(summary, "counts ALL findings regardless of type (raw total);\n");
        fprintf(summary, "'matched' is the type-matched count. Pre-E1 rates\n");
        fprintf(summary, "conflated cross-type firings — corrected in the record.\n");

        /* P5: the pluspoint pass (dual-of-decline) on the CLEAN corpus — the
         * same detectors judged the other way. A datum is judged when its
         * detector's prerequisite structures are present; the pluspoint holds
         * on it when no violation was found. A pluspoint is PRESENT only with
         * >= 1 judged datum and ZERO violations; unjudged pluspoints are
         * listed as such (no prerequisite structure on this corpus) and are
         * NEVER counted as pluspoints. */
        if (g_plog_clean) {
            int pj[TRUTH_PLUSPOINT_COUNT], ps[TRUTH_PLUSPOINT_COUNT];
            int pv[TRUTH_PLUSPOINT_COUNT], present = 0, notjudged = 0, q;
            int jn = truth_scope_judged_count(&g_plog_clean_log);
            int sn = truth_scope_satisfied_count(&g_plog_clean_log);
            truth_scope_totals(&g_plog_clean_log, pj, ps, pv);
            fprintf(summary, "\nPluspoints on the clean corpus (P5 "
                    "dual-of-decline):\n");
            fprintf(summary, "  judged marks: %d  satisfied: %d  violated: %d  "
                    "density: %.4f  (dropped: %d)\n",
                    jn, sn, jn - sn, truth_scope_density(&g_plog_clean_log),
                    g_plog_clean_log.dropped);
            for (q = 0; q < TRUTH_PLUSPOINT_COUNT; q++) {
                if (pj[q] >= 1 && pv[q] == 0) present++;
                if (pj[q] == 0) notjudged++;
            }
            fprintf(summary, "  pluspoints present: %d of %d\n", present,
                    TRUTH_PLUSPOINT_COUNT);
            fprintf(summary, "  n  pluspoint                         judged   "
                    "sat   vio  present\n");
            for (q = 0; q < TRUTH_PLUSPOINT_COUNT; q++) {
                if (pj[q] == 0) continue;
                fprintf(summary, "  %2d %-32s %6d %5d %5d  %s\n", q + 1,
                        truth_pluspoint_names[q], pj[q], ps[q], pv[q],
                        (pv[q] == 0) ? "yes" : "no");
            }
            if (notjudged > 0) {
                fprintf(summary, "  not judged (%d) — prerequisite structure "
                        "absent from this corpus:\n", notjudged);
                for (q = 0; q < TRUTH_PLUSPOINT_COUNT; q++)
                    if (pj[q] == 0)
                        fprintf(summary, "    - %s\n", truth_pluspoint_names[q]);
            }
        }
        fclose(summary);
    }

    sb_free(&text); sb_free(&labels);
    printf("done. results in evals/truth/truth_bench_%s.csv\n", ts);
    fflush(stdout);
    return clean_ok ? 0 : 1;
}