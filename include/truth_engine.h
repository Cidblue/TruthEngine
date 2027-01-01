/*
 * truth_engine.h — TruthEngine Phase B2: outpoint rule library + audit API.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04
 *
 * Implements the Data Series outpoint checks (skills/01) over a TL fact KB
 * with provenance, per docs/TruthEngine_Design.md section 4.4.
 *
 * Layer 2 program (design doc §2): includes ONLY tl_lang.h (-> tensor_logic.h)
 * + C stdlib. NEVER holovec.h, NN.h, raylib, slot_arena, holo_bam.
 */

#ifndef TRUTH_ENGINE_H
#define TRUTH_ENGINE_H

#include "tl_lang.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

typedef struct {
    char outpoint[40];
    char location[160];
    float confidence;
    char relation[48];
    char args[4][64];
    int  n_args;
    char time[64];
    char source[64];
    int  negated;
} TruthFinding;

typedef struct {
    char id[64];
    char relation[48];
    char args[4][64];
    int  n_args;
    char time[64];
    char source[64];
    int  negated;
    int  functional;
} TruthClaim;

int truth_engine_audit(const TlKB *kb, TruthFinding *out, int cap, int *n_out);

/* Target 11 — leave-one-out detector mask (evaluation only).
 * truth_engine_disable_detector(name) disables every detector that emits a
 * finding named `name`; truth_engine_clear_disabled_detectors() restores all. */
void truth_engine_disable_detector(const char *outpoint_name);
void truth_engine_clear_disabled_detectors(void);

int truth_engine_audit_claim(const TlKB *kb, const TruthClaim *claim,
                             TruthFinding *out, int cap, int *n_out);

int truth_engine_derive_verdict(const TlKB *kb, const TruthClaim *claim,
                                const char *structural_verdict,
                                const TruthFinding *findings, int n_findings,
                                char *out_verdict, int out_cap);

typedef struct {
    char verdict[16];
    char basis[32];
    char detail[192];
    int  findings_judged;
    int  changed;
} TruthVerdictDerivation;

int truth_engine_derive_verdict_ex(const TlKB *kb, const TruthClaim *claim,
                                   const char *structural_verdict,
                                   const char *structural_reason,
                                   const TruthFinding *findings, int n_findings,
                                   TruthVerdictDerivation *out);

typedef struct {
    const char *name;
    int (*audit)(const TlKB *kb, TruthFinding *out, int cap, int *n_out);
} TruthDetector;

int audit_omitted_data(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_dropped_time(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_added_time(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_altered_sequence(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_contrary_facts(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_wrong_source(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_incorrectly_included_datum(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_falsehood(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_ungrounded_assertion(const TlKB *kb, TruthFinding *out, int cap, int *n);

int audit_claim_contrary_facts(const TlKB *kb, const TruthClaim *claim,
                               TruthFinding *out, int cap, int *n);
int audit_value_exclusive(const TlKB *kb, const TruthClaim *claim,
                          TruthFinding *out, int cap, int *n);
int audit_claim_falsehood(const TlKB *kb, const TruthClaim *claim,
                          TruthFinding *out, int cap, int *n);
int audit_claim_omitted_data(const TlKB *kb, const TruthClaim *claim,
                             TruthFinding *out, int cap, int *n);

int audit_provenance_chain(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_fact_time(const TlKB *kb, TruthFinding *out, int cap, int *n);
int audit_nested_provenance(const TlKB *kb, TruthFinding *out, int cap, int *n);

#define TRUTH_PLUSPOINT_COUNT   14
#define TRUTH_SCOPE_MARKS_CAP   2048
#define TRUTH_SCOPE_DATUM_CAP   64

typedef enum {
    PLP_RELATED_FACTS_KNOWN = 0,
    PLP_ADEQUATE_DATA,
    PLP_EVENTS_IN_CORRECT_SEQUENCE,
    PLP_TIME_NOTED,
    PLP_DATA_PROVEN_FACTUAL,
    PLP_CORRECT_RELATIVE_IMPORTANCE,
    PLP_IDENTITIES_ARE_IDENTICAL,
    PLP_SIMILARITIES_ARE_SIMILAR,
    PLP_DIFFERENCES_ARE_DIFFERENT,
    PLP_CORRECT_TARGET,
    PLP_CORRECT_SOURCE,
    PLP_EXPECTED_TIME_PERIOD,
    PLP_APPLICABLE_DATA,
    PLP_DATA_IN_SAME_CLASSIFICATION
} TruthPluspointId;

extern const char *const truth_pluspoint_names[TRUTH_PLUSPOINT_COUNT];

typedef struct {
    int  pluspoint;
    char datum[TRUTH_SCOPE_DATUM_CAP];
    int  satisfied;
} TruthScopeMark;

typedef struct {
    TruthScopeMark m[TRUTH_SCOPE_MARKS_CAP];
    int n;
    int dropped;
} TruthScopeLog;

void truth_engine_set_scope_mark(void (*fn)(void *, int, const char *,
                                                    int), void *ctx);
void truth_scope_mark(int pluspoint, const char *datum, int satisfied);
void truth_scope_log_init(TruthScopeLog *log);
void truth_scope_log_mark(void *ctx, int pluspoint, const char *datum,
                                 int satisfied);
void truth_scope_totals(const TruthScopeLog *log, int *judged,
                               int *satisfied, int *violated);
int  truth_scope_pluspoints_present(const TruthScopeLog *log);
int  truth_scope_judged_count(const TruthScopeLog *log);
int  truth_scope_satisfied_count(const TruthScopeLog *log);
float truth_scope_density(const TruthScopeLog *log);
int  truth_scope_is_satisfied(const TruthScopeLog *log, int pluspoint,
                                     const char *datum);

typedef float (*TruthTokSim)(const char *tok_a, const char *tok_b, void *ctx);

#define GROUND_TOK_CAP  4096
#define GROUND_THRESH   0.50f

typedef struct {
    char tok[GROUND_TOK_CAP][24];
    int  n;
    int  dropped;
} TokBag;

float mention_sim_dice(const char *a, const char *b);

typedef struct {
    char surface[64];   /* the claim's argument surface text */
    char entity_id[64]; /* matched KB entity id (from MentionText arg0) */
    float sim;          /* mention_sim_dice(score) between surface and MentionText arg1 */
} TruthEntityMatch;

int truth_claim_bridge(const TlKB *kb, const TruthClaim *claim,
                       TruthEntityMatch *bridges, int cap, float min_sim);

int prov_val(const TlKB *kb, const char *rel, const char *pid, char *out, size_t cap);
void truth_engine_set_tok_sim(TruthTokSim fn, void *ctx, float threshold);
void bag_add(TokBag *b, const char *t);
int bag_covers_sem(const TokBag *b, const char *t);

#endif /* TRUTH_ENGINE_H */