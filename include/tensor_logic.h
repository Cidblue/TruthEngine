/*
 * tensor_logic.h — Tensor Logic Framework (Domingos, arXiv:2510.12269)
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04
 *
 * Single-header C/C++ library implementing the validated Tensor Logic
 * primitives from src/tensor_logic_eval.c (Exps 6-11, Aug 2026). This is
 * the productionized form of the dense-core-tensor design direction
 * (D4 in docs/Memory_Design_Exploration.md).
 *
 * Core construction (paper Section 5):
 *   EmbR[i,j]   = R(x,y) · Emb[x,i] · Emb[y,j]      (rank-2 dense core)
 *   EmbR[i,j,k] = R(x,y,z) · Emb[x,i]·Emb[y,j]·Emb[z,k]  (rank-3, n-ary)
 *   D[A,B]      = EmbR[i,j] · Emb[A,i] · Emb[B,j]   (bilinear fact check)
 *   D[A,j]      = EmbR[i,j] · Emb[A,i]              (filler superposition)
 *   EmbAnc[i,j] = EmbP[i,k] · EmbP[k,j]             (rule = einsum over cores)
 *
 * Design decisions encoded (D1-D6):
 *   D1  No ledger — the tensor store IS reversible exact storage.
 *   D2  Temperature knob: T->0 deductive (argmax), T>0 analogical (softmax).
 *   D4  Dense rank-2/3 core tensor on the flat-buffer/stride foundation.
 *   D5  Hybrid: einsum composition + program-structured learning (Exp 11).
 *   D6  Embeddings = keys (d-dim factor matrices); exact raw storage separate.
 *
 * The dense core is a REGULAR tensor (flat float buffer + strides), NOT
 * holovec convolution. This header is self-contained (no holovec dependency);
 * trivial vector helpers (random, normalize, cosine sim) are included.
 *
 * Usage:
 *   #define TENSOR_LOGIC_IMPLEMENTATION
 *   #include "tensor_logic.h"
 *   (define the implementation macro in exactly ONE translation unit)
 *
 * C/C++ compatible. C11 / C++17 clean with -Wall -Wextra.
 */

#ifndef TENSOR_LOGIC_H
#define TENSOR_LOGIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 * Tensor (flat buffer + strides) — the Exp 6 foundation
 * ======================================================================== */

typedef struct {
    float *data;    /* flat row-major buffer */
    int    rank;    /* number of axes */
    int   *shape;   /* rank ints: extent per axis */
    int   *strides; /* rank ints: element offset per axis step */
} TL_Tensor;

/* Create a tensor with the given shape (row-major strides). data is zeroed. */
TL_Tensor tl_tensor_create(int rank, const int *shape);
void      tl_tensor_free(TL_Tensor *t);
size_t    tl_tensor_size(const TL_Tensor *t);
float     tl_tensor_get(const TL_Tensor *t, const int *idx);
void      tl_tensor_set(TL_Tensor *t, const int *idx, float v);
void      tl_tensor_zero(TL_Tensor *t);
void      tl_tensor_fill(TL_Tensor *t, float v);

/* ========================================================================
 * Embeddings (factor matrices, D6: embeddings = keys)
 * ======================================================================== */

/* Allocate a D-float embedding vector (zeroed). */
float *tl_emb_alloc(int D);
void   tl_emb_free(float *e);

/* Fill with random values in [-1,1] (deterministic given seed), then
 * normalize to unit length. */
void tl_emb_random(float *e, int D, unsigned *seed);

void  tl_emb_normalize(float *e, int D);
float tl_vec_dot(const float *a, const float *b, int D);
/* TRUE cosine similarity (normalizes both vectors). For unit vectors this
 * equals the dot product; for raw superposition buffers (query_set output)
 * normalization is required — matches holovec's holo_vec_cosine_sim. */
float tl_vec_cosine_sim(const float *a, const float *b, int D);

/* ========================================================================
 * Dense core embedding (Exp 7) — the paper's primitive
 * ======================================================================== */

/* EmbR[i,j] = sum over tuples (x,y) of Emb[x,i]·Emb[y,j]  (rank-2 core).
 * C must be D*D floats. Unnormalized: D[A,B] ~ 1 for in-facts, ~0 otherwise. */
void tl_core_embed(float *C, float *const *Emb,
                   const int *tx, const int *ty, int nt, int D);

/* EmbR[i,j,k] = sum over tuples (x,y,z) of Emb[x,i]·Emb[y,j]·Emb[z,k]
 * (rank-3 core for n-ary relations, Exp 10). C must be D*D*D floats. */
void tl_core_embed3(float *C, float *const *Emb,
                    const int *tx, const int *ty, const int *tz, int nt, int D);

/* D[A,B] = EmbA[i]·EmbR[i,j]·EmbB[j]  (bilinear fact check) */
float tl_query_pair(const float *C, const float *EmbA, const float *EmbB, int D);

/* S[j] = EmbA[i]·EmbR[i,j]  (superposition of fillers of A) */
void tl_query_set(float *S, const float *C, const float *EmbA, int D);

/* D[A,B,k] = EmbR[i,j,k]·Emb[A,i]·Emb[B,j]  (fix subject+recipient -> object) */
void tl_query_ternary_ab(float *S, const float *C, const float *EmbA,
                         const float *EmbB, int D);

/* D[A,j,k] = EmbR[i,j,k]·Emb[A,i]  (fix subject only -> (recipient,object)) */
void tl_query_ternary_a(float *S, const float *C, const float *EmbA, int D);

/* ========================================================================
 * Einsum rules (Exp 7) — Datalog joins over cores
 * ======================================================================== */

/* J[i,j] = A[i,k]·B[k,j]  (rule einsum, join on shared axis k) */
void tl_compose(float *J, const float *A, const float *B, int D);

/* Boolean matrix multiply with step threshold: C[i,j] = H(sum_k A[i,k]·B[k,j]).
 * Transitive inference = matrix powers (Exp 6). */
void tl_matmul_bool(const float *A, const float *B, float *C, int N);

/* ========================================================================
 * Sparse Boolean relations (paper §6 minimal form) — Target 8
 * ========================================================================
 * A relation is a SORTED SET of (subject, object) index tuples. The join
 * iterates over TUPLES and never materializes a dense N×N buffer: the
 * sparse path handles large N (e.g. a 256-entity chain) using O(|A|·log|B|)
 * work per join and O(#tuples) memory, versus O(N^3) time / O(N^2) memory
 * for the dense tl_matmul_bool path. Facts stay sparse (§3.1); dense cores
 * remain available on demand (§6 sparse→dense via embedding).
 */

typedef struct {
    uint32_t *s;     /* subject indices; tuples sorted ascending by (s,o) */
    uint32_t *o;     /* object indices (parallel array to s)              */
    size_t    n;     /* number of tuples                                  */
    size_t    cap;   /* allocated capacity (power-of-two growth)          */
} TlSparseRel;

void   tl_sp_init(TlSparseRel *r);
void   tl_sp_free(TlSparseRel *r);
/* Insert a tuple (deduplicated). Returns 1 if added, 0 if already present,
 * -1 on allocation failure. */
int    tl_sp_add(TlSparseRel *r, uint32_t s, uint32_t o);
/* Membership test (binary search). Returns 1/0. */
int    tl_sp_has(const TlSparseRel *r, uint32_t s, uint32_t o);
/* Path join: out(x,z) = A(x,y) · B(y,z)  (Datalog body A, B sharing y).
 * Deduplicates into the sorted set `out`. Returns |out|. */
size_t tl_sp_join(const TlSparseRel *A, const TlSparseRel *B, TlSparseRel *out);

/* ========================================================================
 * Decoding + temperature (Exp 7) — D2
 * ======================================================================== */

/* T->0 argmax decoder: nearest embedding to S. If sims != NULL, fills
 * sims[0..N-1] with the cosine similarities. Returns best index or -1. */
int tl_decode_argmax(float *sims, const float *S, float *const *Emb, int N, int D);

/* Temperature-scaled sigmoid: T->0 crisp (deductive), T>0 soft (analogical). */
float tl_sigmoid_temp(float x, float T);

/* Paper 5.3 denoising: extract (T->0 argmax per row), keep only genuine
 * facts (is_fact_cb), re-embed a clean core. Returns number kept. */
typedef int (*tl_fact_check_fn)(int, int, void *);
int tl_denoise_reeembed(float *clean, const float *J, float *const *Emb,
                        int N, int D, tl_fact_check_fn is_fact_cb, void *ud,
                        int *fx, int *fy, int *n_out, int *n_spurious);

/* ========================================================================
 * Program-structured learning (Exp 11) — paper 3.3 Tucker decomposition
 * ======================================================================== */

/* Forward: Recon[r,x,y] = sum_{i,j} EmbR[r,i,j]·Emb[x,i]·Emb[y,j].
 * Recon must be R*N*N floats; EmbR must be R*D*D floats. */
void tl_prog_forward(float *Recon, const float *EmbR, float *const *Emb,
                     int R, int N, int D);

/* Backward: gradients of Loss = sum (DB - Recon)^2 w.r.t. Emb and EmbR.
 * dEmbR must be R*D*D floats; dEmb is N pointers to D-float buffers. */
void tl_prog_backward(float *dEmbR, float **dEmb, const float *EmbR,
                      float *const *Emb, const float *DB, const float *Recon,
                      int R, int N, int D);

/* D[A,B] = EmbR[r,i,j]·Emb[A,i]·Emb[B,j]  (bilinear query on learned core) */
float tl_prog_query(const float *EmbR, int r, const float *EmbA,
                    const float *EmbB, int D);

/* Optional progress callback: (epoch, loss, userdata). Return 0 to continue,
 * nonzero to stop early. */
typedef int (*tl_progress_fn)(int epoch, float loss, void *ud);

/* Train the program-structured model (Tucker decomposition of the whole DB).
 * Loss = sum (DB - Recon)^2 over ALL triples + optional similarity bias
 * (paper 5.1 Gram: pull sim(Emb[x],Emb[y]) toward 1 for the given pairs).
 * Emb kept on the unit sphere (projected GD); EmbR unconstrained. */
void tl_train_program(float **Emb, float *EmbR, const float *DB,
                      int R, int N, int D,
                      const int *sx, const int *sy, int ns,
                      int epochs, float lr, float sim_w,
                       tl_progress_fn progress, void *ud);

/* ========================================================================
 * Embedding-Space Reasoning Engine (paper Section 5, complete)
 * ========================================================================
 *
 * Realizes the paper's full §5 embedding-space reasoning: the whole
 * database as a SINGLE rank-3 tensor whose first axis is the
 * RELATION-SYMBOL-embedding space. Relation symbols, subjects and objects
 * are each embedded as D-dim unit vectors (entities are "keys" per D6):
 *
 *   DB[i,j,k] = sum_{(R,x,y)} EmbRel[R][i] * Emb[x][j] * Emb[y][k]
 *
 * A relation's dense rank-2 core is the slice EmbRel[r][i]*DB[i,j,k]; it is
 * extracted by projecting the DB onto EmbRel[r], which recovers
 * tl_core_embed of that relation's facts. Composed cores via tl_compose
 * give embedded-rule chaining (validated exact in Exp 7/12).
 *
 * Query (r,x,y) ~ tl_query_pair(Core[r], Emb[x], Emb[y]) (bilinear):
 * ~1 for in-facts, ~0 for non-facts. Per-rule temperature (§5 σ(x,T))
 * selects T->0 deductive (argmax) vs T>0 analogical (soft distribution).
 * ======================================================================== */

typedef struct {
    int    R, N, D;
    float *Emb;      /* N*D  entity embeddings (unit)  — keys (D6)        */
    float *EmbRel;   /* R*D  relation-SYMBOL embeddings (unit)          */
    float *Core;     /* R*D*D per-relation dense rank-2 cores            */
    float *DB;       /* D*D*D whole-DB rank-3 tensor (materialized)      */
    char   *DB_valid;/* 1 if DB cube is up to date                       */
    unsigned long long rng; /* per-instance SplitMix64 stream (determinism:
                              embeddings must not depend on global call order) */
} TlDB3;

/* Allocate an engine for R relations, N entities, D-dim embeddings.
 * Entity and relation-symbol embeddings are random unit vectors. */
TlDB3 *tl_db_create(int R, int N, int D, unsigned seed);

/* Free an engine allocated with tl_db_create. */
void   tl_db_free(TlDB3 *db);

/* Deposit fact (r,x,y): Core[r] += Emb[x] outer Emb[y]. Invalidates cube. */
void tl_db_add_fact(TlDB3 *db, int r, int x, int y);

/* Build all cores from nt triples (rel[t],subj[t],obj[t]) at once. */
void tl_db_build(TlDB3 *db, const int *rel, const int *subj,
                 const int *obj, int nt);

/* Materialize the whole-DB rank-3 tensor DB[i,j,k]=sum_r EmbRel[r][i]*Core[r][j,k]. */
void tl_db_materialize(TlDB3 *db);

/* Bilinear whole-DB fact check (§5 D[A,B]): ~1 in-fact, ~0 non-fact.
 * Equal to the trilinear cube query DB[i,j,k]*EmbRel[r][i]*Emb[x][j]*Emb[y][k]
 * (the relation symbol's embedding addresses its core). */
float tl_db_query(const TlDB3 *db, int r, int x, int y);

/* Trilinear query directly over the materialized rank-3 cube.
 * Materializes first if needed. */
float tl_db_query_cube(const TlDB3 *db, int r, int x, int y);

/* Score every object for (relation r, subject x): out[N] (bilinear). */
void tl_db_score_objects(const TlDB3 *db, int r, int x, float *out_scores);

/* Copy relation src's core into dst (base rule: cons <- ant base facts). */
void tl_db_copy_relation(TlDB3 *db, int src_r, int dst_r);

/* Copy relation r's dense core into out_core (D*D floats). */
void tl_db_core(const TlDB3 *db, int r, float *out_core);

/* Reduce an n-ary fact (arity>=2) to (relation,arg,value) triples using the
 * auxiliary relation r_chain. Emits (rel,args[0],args[1]), then
 * (r_chain,args[1],args[2]), ..., (r_chain,args[arity-2],args[arity-1]).
 * Returns the triple count. Output arrays must hold >= arity slots. */
int tl_db_reduce_arity(int rel, const int *args, int arity, int r_chain,
                       int *out_rel, int *out_subj, int *out_obj);

/* Decode relation `core` for subject x. Fills out_scores[N] with the
 * cosine-similarity of each candidate object's embedding to the
 * superposition core*Emb[x]. Returns the argmax index (best object), or -1.
 * T <= 0: raw cosine sims (T->0 deductive). T > 0: out_scores is the
 * analogical soft distribution (sigmoid-temperature over sims, normalized);
 * in both cases the argmax ranks true pairs highest (separation > 0). */
int tl_db_decode(const TlDB3 *db, const float *core, int x, float T,
                 float *out_scores);

/* An embedded rule: consequent <- ant1 ; ant2  (binary join = compose).
 * T = per-rule temperature (0 = deductive exact, >0 = analogical). */
typedef struct { int cons, ant1, ant2; float T; } TlEmbRule;

/* Embedded-rule chaining to a fixpoint over per-relation cores.
 * Each rule: cand = tl_compose(Core[ant1], Core[ant2]); paper 5.3
 * extract-threshold-reembed denoises the candidate (greedy support +
 * joint least-squares refinement, re-embedded cleanly); then a bilinear
 * membership test (> 0.5) adds every derivable pair not already present.
 * Stops when a pass adds no new facts. denoise_every is accepted for API
 * compatibility: candidate denoising runs before EVERY union, which
 * subsumes interval denoising. Returns the number of passes. */
int tl_db_chain(TlDB3 *db, const TlEmbRule *rules, int n_rules,
                int denoise_every, int max_iter);

#ifdef __cplusplus
}
#endif

/* ========================================================================
 * Implementation
 * ======================================================================== */
#ifdef TENSOR_LOGIC_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ---------------- Tensor ---------------- */

TL_Tensor tl_tensor_create(int rank, const int *shape) {
    TL_Tensor t;
    t.rank = rank;
    t.shape = (int*)malloc(sizeof(int) * (size_t)rank);
    t.strides = (int*)malloc(sizeof(int) * (size_t)rank);
    size_t total = 1;
    for (int i = 0; i < rank; i++) {
        t.shape[i] = shape[i];
        total *= (size_t)shape[i];
    }
    /* row-major strides: stride[rank-1] = 1, stride[i] = stride[i+1]*shape[i+1] */
    int acc = 1;
    for (int i = rank - 1; i >= 0; i--) {
        t.strides[i] = acc;
        acc *= shape[i];
    }
    t.data = (float*)calloc(total, sizeof(float));
    return t;
}

void tl_tensor_free(TL_Tensor *t) {
    if (!t) return;
    free(t->data);
    free(t->shape);
    free(t->strides);
    t->data = NULL;
    t->shape = NULL;
    t->strides = NULL;
    t->rank = 0;
}

size_t tl_tensor_size(const TL_Tensor *t) {
    size_t total = 1;
    for (int i = 0; i < t->rank; i++) total *= (size_t)t->shape[i];
    return total;
}

float tl_tensor_get(const TL_Tensor *t, const int *idx) {
    size_t off = 0;
    for (int i = 0; i < t->rank; i++) off += (size_t)idx[i] * (size_t)t->strides[i];
    return t->data[off];
}

void tl_tensor_set(TL_Tensor *t, const int *idx, float v) {
    size_t off = 0;
    for (int i = 0; i < t->rank; i++) off += (size_t)idx[i] * (size_t)t->strides[i];
    t->data[off] = v;
}

void tl_tensor_zero(TL_Tensor *t) {
    memset(t->data, 0, tl_tensor_size(t) * sizeof(float));
}

void tl_tensor_fill(TL_Tensor *t, float v) {
    size_t n = tl_tensor_size(t);
    for (size_t i = 0; i < n; i++) t->data[i] = v;
}

/* ---------------- Embeddings ---------------- */

float *tl_emb_alloc(int D) {
    return (float*)calloc((size_t)D, sizeof(float));
}

void tl_emb_free(float *e) {
    free(e);
}

/* SplitMix64: successive states are NOT linearly related (unlike LCG and
 * xorshift, whose GF(2)-linearity makes consecutive draws correlated and
 * inflates entity-Gram entries far beyond 1/sqrt(D)). Top 24 bits used. */
static float tl_rand_unit(unsigned long long *st) {
    unsigned long long z = (*st += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= (z >> 31);
    return (float)((double)(z >> 40) / 8388608.0) - 1.0f; /* top 24 bits */
}

/* One CONTINUOUS SplitMix64 stream: reseeding per call via
 * state = CONST ^ seed hit fixed points (high32(CONST^s) == s), making
 * successive vectors identical. The stream is seeded once from *seed and
 * then simply advances; deterministic for a given first seed. */
static unsigned long long tl_rng_state = 0;

void tl_emb_random(float *e, int D, unsigned *seed) {
    if (tl_rng_state == 0)
        tl_rng_state = 0x2545F4914F6CDD1DULL
                     ^ ((unsigned long long)*seed * 0x9E3779B97F4A7C15ULL);
    for (int i = 0; i < D; i++)
        e[i] = tl_rand_unit(&tl_rng_state);
    (void)seed;
    tl_emb_normalize(e, D);
}

/* Per-instance variant: fill from an explicit stream. TlDB3 owns its RNG so
 * engine embeddings are deterministic regardless of global call order
 * (a shared static stream made test outcomes depend on preceding tests). */
static void tl_rand_fill(float *e, int D, unsigned long long *st) {
    for (int i = 0; i < D; i++)
        e[i] = tl_rand_unit(st);
    tl_emb_normalize(e, D);
}

void tl_emb_normalize(float *e, int D) {
    double n = 0.0;
    for (int i = 0; i < D; i++) n += (double)e[i] * (double)e[i];
    n = sqrt(n);
    if (n > 1e-12) {
        float inv = (float)(1.0 / n);
        for (int i = 0; i < D; i++) e[i] *= inv;
    }
}

float tl_vec_dot(const float *a, const float *b, int D) {
    double acc = 0.0;
    for (int i = 0; i < D; i++) acc += (double)a[i] * (double)b[i];
    return (float)acc;
}

float tl_vec_cosine_sim(const float *a, const float *b, int D) {
    double na = 0.0, nb = 0.0, acc = 0.0;
    for (int i = 0; i < D; i++) {
        na += (double)a[i] * (double)a[i];
        nb += (double)b[i] * (double)b[i];
        acc += (double)a[i] * (double)b[i];
    }
    na = sqrt(na); nb = sqrt(nb);
    if (na < 1e-12 || nb < 1e-12) return 0.0f;
    return (float)(acc / (na * nb));
}

/* ---------------- Dense core embedding ---------------- */

void tl_core_embed(float *C, float *const *Emb,
                   const int *tx, const int *ty, int nt, int D) {
    memset(C, 0, sizeof(float) * (size_t)D * (size_t)D);
    for (int t = 0; t < nt; t++) {
        const float *ex = Emb[tx[t]];
        const float *ey = Emb[ty[t]];
        for (int i = 0; i < D; i++)
            for (int j = 0; j < D; j++)
                C[(size_t)i*D + j] += ex[i] * ey[j];
    }
}

void tl_core_embed3(float *C, float *const *Emb,
                    const int *tx, const int *ty, const int *tz, int nt, int D) {
    memset(C, 0, sizeof(float) * (size_t)D * (size_t)D * (size_t)D);
    for (int t = 0; t < nt; t++) {
        const float *ex = Emb[tx[t]];
        const float *ey = Emb[ty[t]];
        const float *ez = Emb[tz[t]];
        for (int i = 0; i < D; i++)
            for (int j = 0; j < D; j++)
                for (int k = 0; k < D; k++)
                    C[((size_t)i*D + j)*D + k] += ex[i] * ey[j] * ez[k];
    }
}

float tl_query_pair(const float *C, const float *EmbA, const float *EmbB, int D) {
    double acc = 0.0;
    for (int i = 0; i < D; i++) {
        double row = 0.0;
        for (int j = 0; j < D; j++) row += (double)C[(size_t)i*D + j] * EmbB[j];
        acc += (double)EmbA[i] * row;
    }
    return (float)acc;
}

void tl_query_set(float *S, const float *C, const float *EmbA, int D) {
    for (int j = 0; j < D; j++) {
        double acc = 0.0;
        for (int i = 0; i < D; i++) acc += (double)C[(size_t)i*D + j] * EmbA[i];
        S[j] = (float)acc;
    }
}

void tl_query_ternary_ab(float *S, const float *C, const float *EmbA,
                         const float *EmbB, int D) {
    for (int k = 0; k < D; k++) {
        double acc = 0.0;
        for (int i = 0; i < D; i++)
            for (int j = 0; j < D; j++)
                acc += (double)C[((size_t)i*D + j)*D + k] * EmbA[i] * EmbB[j];
        S[k] = (float)acc;
    }
}

void tl_query_ternary_a(float *S, const float *C, const float *EmbA, int D) {
    for (int j = 0; j < D; j++)
        for (int k = 0; k < D; k++) {
            double acc = 0.0;
            for (int i = 0; i < D; i++)
                acc += (double)C[((size_t)i*D + j)*D + k] * EmbA[i];
            S[(size_t)j*D + k] = (float)acc;
        }
}

/* ---------------- Einsum rules ---------------- */

void tl_compose(float *J, const float *A, const float *B, int D) {
    for (int i = 0; i < D; i++)
        for (int j = 0; j < D; j++) {
            double acc = 0.0;
            for (int k = 0; k < D; k++)
                acc += (double)A[(size_t)i*D + k] * B[(size_t)k*D + j];
            J[(size_t)i*D + j] = (float)acc;
        }
}

void tl_matmul_bool(const float *A, const float *B, float *C, int N) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            double acc = 0.0;
            for (int k = 0; k < N; k++)
                acc += (double)A[(size_t)i*N + k] * B[(size_t)k*N + j];
            C[(size_t)i*N + j] = (acc > 0.5) ? 1.0f : 0.0f;
        }
}

/* ---------------- Sparse Boolean relations (§6 minimal form) -------- */

void tl_sp_init(TlSparseRel *r) {
    r->s = NULL; r->o = NULL; r->n = 0; r->cap = 0;
}

void tl_sp_free(TlSparseRel *r) {
    if (!r) return;
    free(r->s); free(r->o);
    r->s = NULL; r->o = NULL; r->n = 0; r->cap = 0;
}

/* First index whose (s,o) tuple is >= the key (tuples sorted ascending). */
static size_t tl_sp_lower(const TlSparseRel *r, uint32_t s, uint32_t o) {
    size_t lo = 0, hi = r->n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (r->s[mid] < s || (r->s[mid] == s && r->o[mid] < o)) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

static int tl_sp_grow(TlSparseRel *r) {
    size_t ncap = r->cap ? r->cap * 2 : 16;
    uint32_t *ns = (uint32_t*)realloc(r->s, ncap * sizeof(uint32_t));
    if (!ns) return 0;
    uint32_t *no = (uint32_t*)realloc(r->o, ncap * sizeof(uint32_t));
    if (!no) { r->s = ns; return 0; }
    r->s = ns; r->o = no; r->cap = ncap;
    return 1;
}

int tl_sp_add(TlSparseRel *r, uint32_t s, uint32_t o) {
    size_t pos = tl_sp_lower(r, s, o);
    if (pos < r->n && r->s[pos] == s && r->o[pos] == o) return 0;
    if (r->n == r->cap && !tl_sp_grow(r)) return -1;
    memmove(r->s + pos + 1, r->s + pos, (r->n - pos) * sizeof(uint32_t));
    memmove(r->o + pos + 1, r->o + pos, (r->n - pos) * sizeof(uint32_t));
    r->s[pos] = s; r->o[pos] = o; r->n++;
    return 1;
}

int tl_sp_has(const TlSparseRel *r, uint32_t s, uint32_t o) {
    size_t pos = tl_sp_lower(r, s, o);
    return (pos < r->n && r->s[pos] == s && r->o[pos] == o) ? 1 : 0;
}

size_t tl_sp_join(const TlSparseRel *A, const TlSparseRel *B, TlSparseRel *out) {
    /* For each A-tuple (x,y), all B-tuples with subject y form a contiguous
     * run (sorted by (s,o)) — binary-search its start and scan it. */
    for (size_t i = 0; i < A->n; i++) {
        uint32_t x = A->s[i], y = A->o[i];
        size_t lo = tl_sp_lower(B, y, 0);
        while (lo < B->n && B->s[lo] == y) {
            tl_sp_add(out, x, B->o[lo]);
            lo++;
        }
    }
    return out->n;
}

/* ---------------- Decoding + temperature ---------------- */

int tl_decode_argmax(float *sims, const float *S, float *const *Emb, int N, int D) {
    int best = -1;
    float bs = -2.0f;
    for (int o = 0; o < N; o++) {
        float s = tl_vec_cosine_sim(S, Emb[o], D);
        if (sims) sims[o] = s;
        if (s > bs) { bs = s; best = o; }
    }
    return best;
}

float tl_sigmoid_temp(float x, float T) {
    float z = (T > 1e-9f) ? x / T : x * 1e9f;
    if (z >  50.0f) return 1.0f;
    if (z < -50.0f) return 0.0f;
    return 1.0f / (1.0f + expf(-z));
}

int tl_denoise_reeembed(float *clean, const float *J, float *const *Emb,
                        int N, int D, tl_fact_check_fn is_fact_cb, void *ud,
                        int *fx, int *fy, int *n_out, int *n_spurious) {
    float *S = (float*)malloc(sizeof(float) * (size_t)D);
    int nf = 0, nsp = 0;
    for (int i = 0; i < N; i++) {
        tl_query_set(S, J, Emb[i], D);
        int b = tl_decode_argmax(NULL, S, Emb, N, D);
        if (is_fact_cb(i, b, ud)) { fx[nf] = i; fy[nf] = b; nf++; }
        else nsp++;
    }
    tl_core_embed(clean, Emb, fx, fy, nf, D);
    *n_out = nf; *n_spurious = nsp;
    free(S);
    return nf;
}

/* ---------------- Program-structured learning ---------------- */

void tl_prog_forward(float *Recon, const float *EmbR, float *const *Emb,
                     int R, int N, int D) {
    for (int r = 0; r < R; r++) {
        const float *Cr = EmbR + (size_t)r * D * D;
        float *Rec = Recon + (size_t)r * N * N;
        for (int x = 0; x < N; x++)
            for (int y = 0; y < N; y++) {
                double acc = 0.0;
                for (int i = 0; i < D; i++) {
                    double row = 0.0;
                    for (int j = 0; j < D; j++)
                        row += (double)Cr[(size_t)i*D + j] * Emb[y][j];
                    acc += (double)Emb[x][i] * row;
                }
                Rec[(size_t)x*N + y] = (float)acc;
            }
    }
}

void tl_prog_backward(float *dEmbR, float **dEmb, const float *EmbR,
                      float *const *Emb, const float *DB, const float *Recon,
                      int R, int N, int D) {
    memset(dEmbR, 0, sizeof(float) * (size_t)R * D * D);
    for (int x = 0; x < N; x++) memset(dEmb[x], 0, sizeof(float) * (size_t)D);

    for (int r = 0; r < R; r++) {
        const float *Cr = EmbR + (size_t)r * D * D;
        float *dCr = dEmbR + (size_t)r * D * D;
        const float *DBr = DB + (size_t)r * N * N;
        const float *Recr = Recon + (size_t)r * N * N;
        for (int x = 0; x < N; x++)
            for (int y = 0; y < N; y++) {
                float err = -2.0f * (DBr[(size_t)x*N + y] - Recr[(size_t)x*N + y]);
                if (err == 0.0f) continue;
                for (int i = 0; i < D; i++) {
                    float exi = Emb[x][i];
                    if (exi == 0.0f) continue;
                    for (int j = 0; j < D; j++)
                        dCr[(size_t)i*D + j] += err * exi * Emb[y][j];
                }
                for (int i = 0; i < D; i++) {
                    double row = 0.0;
                    for (int j = 0; j < D; j++)
                        row += (double)Cr[(size_t)i*D + j] * Emb[y][j];
                    dEmb[x][i] += err * (float)row;
                }
                for (int j = 0; j < D; j++) {
                    double col = 0.0;
                    for (int i = 0; i < D; i++)
                        col += (double)Cr[(size_t)i*D + j] * Emb[x][i];
                    dEmb[y][j] += err * (float)col;
                }
            }
    }
}

float tl_prog_query(const float *EmbR, int r, const float *EmbA,
                    const float *EmbB, int D) {
    const float *Cr = EmbR + (size_t)r * D * D;
    double acc = 0.0;
    for (int i = 0; i < D; i++) {
        double row = 0.0;
        for (int j = 0; j < D; j++) row += (double)Cr[(size_t)i*D + j] * EmbB[j];
        acc += (double)EmbA[i] * row;
    }
    return (float)acc;
}

void tl_train_program(float **Emb, float *EmbR, const float *DB,
                      int R, int N, int D,
                      const int *sx, const int *sy, int ns,
                      int epochs, float lr, float sim_w,
                      tl_progress_fn progress, void *ud) {
    float **dEmb = (float**)malloc(sizeof(float*) * (size_t)N);
    for (int x = 0; x < N; x++) dEmb[x] = (float*)calloc((size_t)D, sizeof(float));
    float *dEmbR = (float*)calloc((size_t)R * D * D, sizeof(float));
    float *Recon = (float*)malloc(sizeof(float) * (size_t)R * N * N);

    for (int ep = 1; ep <= epochs; ep++) {
        tl_prog_forward(Recon, EmbR, Emb, R, N, D);
        tl_prog_backward(dEmbR, dEmb, EmbR, Emb, DB, Recon, R, N, D);

        /* similarity bias (paper 5.1 Gram): pull sim toward 1 */
        if (sim_w > 0.0f) {
            for (int t = 0; t < ns; t++) {
                int x = sx[t], y = sy[t];
                float sim = tl_vec_cosine_sim(Emb[x], Emb[y], D);
                float e = 1.0f - sim;
                for (int k = 0; k < D; k++) {
                    dEmb[x][k] += -2.0f * sim_w * e * Emb[y][k];
                    dEmb[y][k] += -2.0f * sim_w * e * Emb[x][k];
                }
            }
        }

        /* update EmbR (content, unconstrained) */
        for (int r = 0; r < R; r++)
            for (int i = 0; i < D; i++)
                for (int j = 0; j < D; j++)
                    EmbR[(size_t)r*D*D + (size_t)i*D + j] -= lr * dEmbR[(size_t)r*D*D + (size_t)i*D + j];

        /* update Emb (keys, projected gradient descent on the sphere) */
        for (int x = 0; x < N; x++) {
            for (int k = 0; k < D; k++) Emb[x][k] -= lr * dEmb[x][k];
            tl_emb_normalize(Emb[x], D);
        }

        if (progress) {
            double loss = 0.0;
            for (int r = 0; r < R; r++)
                for (int x = 0; x < N; x++)
                    for (int y = 0; y < N; y++) {
                        double e = DB[(size_t)r*N*N + (size_t)x*N + y] - Recon[(size_t)r*N*N + (size_t)x*N + y];
                        loss += e * e;
                    }
            if (progress(ep, (float)loss, ud)) break;
        }
    }

    for (int x = 0; x < N; x++) free(dEmb[x]);
    free(dEmb); free(dEmbR); free(Recon);
}

/* ---------------- Embedding-Space Reasoning Engine (Target 6) -------- */

TlDB3 *tl_db_create(int R, int N, int D, unsigned seed) {
    TlDB3 *db = (TlDB3*)calloc(1, sizeof(TlDB3));
    if (!db) return NULL;
    db->R = R; db->N = N; db->D = D;
    db->Emb      = (float*)calloc((size_t)N * D, sizeof(float));
    db->EmbRel   = (float*)calloc((size_t)R * D, sizeof(float));
    db->Core     = (float*)calloc((size_t)R * D * D, sizeof(float));
    db->DB       = (float*)calloc((size_t)D * D * D, sizeof(float));
    db->DB_valid = (char*)calloc(1, 1);
    if (!db->Emb || !db->EmbRel || !db->Core || !db->DB || !db->DB_valid) {
        tl_db_free(db);
        return NULL;
    }
    db->rng = 0x2545F4914F6CDD1DULL
            ^ ((unsigned long long)seed * 0x9E3779B97F4A7C15ULL);
    for (int x = 0; x < N; x++)
        tl_rand_fill(db->Emb + (size_t)x * D, D, &db->rng);
    for (int r = 0; r < R; r++)
        tl_rand_fill(db->EmbRel + (size_t)r * D, D, &db->rng);
    return db;
}

void tl_db_free(TlDB3 *db) {
    if (!db) return;
    free(db->Emb); free(db->EmbRel); free(db->Core);
    free(db->DB); free(db->DB_valid);
    free(db);
}

void tl_db_add_fact(TlDB3 *db, int r, int x, int y) {
    int D = db->D;
    const float *ex = db->Emb + (size_t)x * D;
    const float *ey = db->Emb + (size_t)y * D;
    float *C = db->Core + (size_t)r * D * D;
    for (int i = 0; i < D; i++)
        for (int j = 0; j < D; j++)
            C[(size_t)i*D + j] += ex[i] * ey[j];
    *db->DB_valid = 0;
}

void tl_db_build(TlDB3 *db, const int *rel, const int *subj,
                 const int *obj, int nt) {
    memset(db->Core, 0, sizeof(float) * (size_t)db->R * db->D * db->D);
    for (int t = 0; t < nt; t++)
        tl_db_add_fact(db, rel[t], subj[t], obj[t]);
}

void tl_db_materialize(TlDB3 *db) {
    int R = db->R, D = db->D;
    memset(db->DB, 0, sizeof(float) * (size_t)D * D * D);
    for (int r = 0; r < R; r++) {
        const float *er = db->EmbRel + (size_t)r * D;
        const float *C  = db->Core + (size_t)r * D * D;
        for (int i = 0; i < D; i++) {
            float eri = er[i];
            if (eri == 0.0f) continue;
            for (int j = 0; j < D; j++)
                for (int k = 0; k < D; k++)
                    db->DB[((size_t)i*D + j)*D + k] += eri * C[(size_t)j*D + k];
        }
    }
    *db->DB_valid = 1;
}

float tl_db_query(const TlDB3 *db, int r, int x, int y) {
    int D = db->D;
    return tl_query_pair(db->Core + (size_t)r * D * D,
                         db->Emb + (size_t)x * D,
                         db->Emb + (size_t)y * D, D);
}

float tl_db_query_cube(const TlDB3 *db, int r, int x, int y) {
    int D = db->D;
    if (!*db->DB_valid) tl_db_materialize((TlDB3*)db);
    const float *er = db->EmbRel + (size_t)r * D;
    const float *ex = db->Emb + (size_t)x * D;
    const float *ey = db->Emb + (size_t)y * D;
    double acc = 0.0;
    for (int i = 0; i < D; i++) {
        double row = 0.0;
        for (int j = 0; j < D; j++) {
            double col = 0.0;
            for (int k = 0; k < D; k++)
                col += (double)db->DB[((size_t)i*D + j)*D + k] * ey[k];
            row += col * ex[j];
        }
        acc += row * er[i];
    }
    return (float)acc;
}

void tl_db_score_objects(const TlDB3 *db, int r, int x, float *out_scores) {
    int D = db->D;
    float *S = (float*)malloc(sizeof(float) * (size_t)D);
    tl_query_set(S, db->Core + (size_t)r * D * D, db->Emb + (size_t)x * D, D);
    for (int y = 0; y < db->N; y++)
        out_scores[y] = tl_vec_cosine_sim(S, db->Emb + (size_t)y * D, D);
    free(S);
}

void tl_db_copy_relation(TlDB3 *db, int src_r, int dst_r) {
    memcpy(db->Core + (size_t)dst_r * db->D * db->D,
           db->Core + (size_t)src_r * db->D * db->D,
           sizeof(float) * (size_t)db->D * db->D);
    *db->DB_valid = 0;
}

void tl_db_core(const TlDB3 *db, int r, float *out_core) {
    memcpy(out_core, db->Core + (size_t)r * db->D * db->D,
           sizeof(float) * (size_t)db->D * db->D);
}

int tl_db_reduce_arity(int rel, const int *args, int arity, int r_chain,
                       int *out_rel, int *out_subj, int *out_obj) {
    if (arity < 2) return 0;
    int nt = 0;
    out_rel[nt] = rel; out_subj[nt] = args[0]; out_obj[nt] = args[1]; nt++;
    for (int a = 2; a < arity; a++) {
        out_rel[nt] = r_chain; out_subj[nt] = args[a-1]; out_obj[nt] = args[a]; nt++;
    }
    return nt;
}

int tl_db_decode(const TlDB3 *db, const float *core, int x, float T,
                 float *out_scores) {
    int D = db->D, N = db->N;
    float *S = (float*)malloc(sizeof(float) * (size_t)D);
    float **E = (float**)malloc(sizeof(float*) * (size_t)N);
    for (int e = 0; e < N; e++) E[e] = db->Emb + (size_t)e * D;
    tl_query_set(S, core, db->Emb + (size_t)x * D, D);
    int best = tl_decode_argmax(out_scores, S, E, N, D);
    if (T > 1e-6f && best >= 0) {
        /* analogical: sigmoid-temperature soft distribution over sims */
        float mx = out_scores[best];
        double sum = 0.0;
        for (int y = 0; y < N; y++) {
            out_scores[y] = tl_sigmoid_temp(out_scores[y] - mx, T);
            sum += out_scores[y];
        }
        if (sum > 1e-12)
            for (int y = 0; y < N; y++) out_scores[y] = (float)(out_scores[y] / sum);
    }
    free(S); free(E);
    return best;
}

/* Multi-extract of one superposition row: greedy support selection
 * followed by JOINT LEAST-SQUARES weight refinement. Plain matching
 * pursuit subtracts each component with its raw correlation, and the
 * sequential overshoot (each subtraction carries the other components'
 * Gram cross-talk) attenuates later components below any fixed bar.
 * Solving the Gram normal equations G c = d on the selected support
 * recovers the exact coefficients (~1 for true components, +-0.1 for
 * noise) independent of extraction order. Returns the extracted count;
 * out_y/out_w hold up to N entries. scratch is a D-float work buffer. */
static int tl_extract_objects(const float *S, float *const *Emb, int N, int D,
                              float tau, int *out_y, float *out_w,
                              float *scratch) {
    float d[64];      /* correlations S . e_y */
    int   sel[64];    /* candidate support */
    float G[64*64];   /* Gram of selected embeddings */
    float rhs[64], cw[64];
    int ns = 0;

    for (int y = 0; y < N; y++)
        d[y] = tl_vec_dot(S, Emb[y], D);

    /* generous greedy pre-selection: bar LOW (0.1) so no true component
     * is ever missed even under heavy interference; the LS solve below
     * does the discrimination (noise -> ~0, true -> ~1).
     * CRITICAL: subtract the ACTUAL correlation of the chosen component
     * (not the threshold) so each pick fully removes it from the residual
     * and the support advances to the next component. */
    memcpy(scratch, S, sizeof(float) * (size_t)D);
    for (int it = 0; it < N; it++) {
        int best = -1;
        float bd = 0.1f;
        for (int y = 0; y < N; y++) {
            float dd = tl_vec_dot(scratch, Emb[y], D);
            if (dd > bd) { bd = dd; best = y; }
        }
        if (best < 0) break;
        sel[ns++] = best;
        /* subtract the ACTUAL dot of the chosen component (bd holds it) */
        for (int j = 0; j < D; j++)
            scratch[j] -= bd * Emb[best][j];
    }
    if (ns == 0) return 0;

    /* joint least squares on the support: G c = rhs */
    for (int i = 0; i < ns; i++) {
        rhs[i] = d[sel[i]];
        for (int j = 0; j < ns; j++)
            G[(size_t)i*ns + j] = tl_vec_dot(Emb[sel[i]], Emb[sel[j]], D);
    }
    /* Gaussian elimination with partial pivoting */
    for (int col = 0; col < ns; col++) {
        int piv = col;
        for (int r = col + 1; r < ns; r++)
            if (fabs(G[(size_t)r*ns + col]) > fabs(G[(size_t)piv*ns + col]))
                piv = r;
        if (fabs(G[(size_t)piv*ns + col]) < 1e-9f) continue; /* singular col */
        if (piv != col) {
            for (int j = 0; j < ns; j++) {
                float t = G[(size_t)col*ns + j];
                G[(size_t)col*ns + j] = G[(size_t)piv*ns + j];
                G[(size_t)piv*ns + j] = t;
            }
            float t = rhs[col]; rhs[col] = rhs[piv]; rhs[piv] = t;
        }
        for (int r = col + 1; r < ns; r++) {
            float f = G[(size_t)r*ns + col] / G[(size_t)col*ns + col];
            for (int j = col; j < ns; j++)
                G[(size_t)r*ns + j] -= f * G[(size_t)col*ns + j];
            rhs[r] -= f * rhs[col];
        }
    }
    for (int i = ns - 1; i >= 0; i--) {
        float acc = rhs[i];
        for (int j = i + 1; j < ns; j++)
            acc -= G[(size_t)i*ns + j] * cw[j];
        cw[i] = (fabs(G[(size_t)i*ns + i]) > 1e-9f)
              ? acc / G[(size_t)i*ns + i] : 0.0f;
    }

    int cnt = 0;
    for (int i = 0; i < ns; i++) {
        if (cw[i] > tau) {
            out_y[cnt] = sel[i];
            out_w[cnt] = cw[i];
            cnt++;
        }
    }
    return cnt;
}

int tl_db_chain(TlDB3 *db, const TlEmbRule *rules, int n_rules,
                int denoise_every, int max_iter) {
    int R = db->R, N = db->N, D = db->D;
    /* denoise_every is accepted for API compatibility: candidate
     * extract-reembed now runs before EVERY union (see below), which
     * subsumes interval denoising. */
    (void)denoise_every;
    char  *seen   = (char*)calloc((size_t)R * N * N, 1);
    float *cand   = (float*)malloc(sizeof(float) * (size_t)D * D);
    float *clean  = (float*)malloc(sizeof(float) * (size_t)D * D);
    float *S      = (float*)malloc(sizeof(float) * (size_t)D);
    float *scores = (float*)malloc(sizeof(float) * (size_t)N);
    float **E     = (float**)malloc(sizeof(float*) * (size_t)N);
    /* multi-extract can keep up to N*N pairs per denoise pass */
    int   *fx     = (int*)malloc(sizeof(int) * (size_t)N * N);
    int   *fy     = (int*)malloc(sizeof(int) * (size_t)N * N);
    for (int e = 0; e < N; e++) E[e] = db->Emb + (size_t)e * D;

    /* seed the seen-set from the existing cores (known facts) via
     * matching-pursuit extraction (see tl_extract_objects). */
    for (int r = 0; r < R; r++)
        for (int x = 0; x < N; x++) {
            tl_query_set(S, db->Core + (size_t)r*D*D, db->Emb + (size_t)x*D, D);
            int ne = tl_extract_objects(S, E, N, D, 0.5f, fx, scores, S);
            for (int t = 0; t < ne; t++)
                seen[(size_t)r*N*N + (size_t)x*N + fx[t]] = 1;
        }

    int passes = 0;
    for (int pass = 1; pass <= max_iter; pass++) {
        int added = 0;
        for (int ri = 0; ri < n_rules; ri++) {
            const TlEmbRule *ru = &rules[ri];
            if (ru->T > 0.0f) continue; /* soft rule: analogical answers only */
            tl_compose(cand,
                       db->Core + (size_t)ru->ant1 * D * D,
                       db->Core + (size_t)ru->ant2 * D * D, D);
            /* Paper 5.3 extract-threshold-reembed: denoise the composed
             * candidate FIRST. The raw composition carries Gram-interference
             * noise that suppresses deep entries below any membership bar;
             * re-embedding the LS-refined support restores clean unit-weight
             * entries (~1.0) for every derivable pair. */
            {
                int nf = 0;
                for (int x = 0; x < N; x++) {
                    tl_query_set(S, cand, E[x], D);
                    int ne = tl_extract_objects(S, E, N, D, 0.5f,
                                                fy + nf, scores, clean);
                    for (int t = 0; t < ne; t++) {
                        fx[nf] = x; nf++;
                    }
                }
                tl_core_embed(cand, E, fx, fy, nf, D);
            }
            /* Direct BILINEAR membership test on the DENOISED candidate
             * (paper 5.3 extract step, D[A,B] fact check): e_x^T.cand.e_y
             * measures actual core content along (x,y) — ~1 for any
             * derivable pair, ~0.3 for a residual-noise artifact. */
            for (int x = 0; x < N; x++) {
                for (int y = 0; y < N; y++) {
                    if (seen[(size_t)ru->cons*N*N + (size_t)x*N + y])
                        continue;
                    if (tl_query_pair(cand, E[x], E[y], D) > 0.5f) {
                        tl_db_add_fact(db, ru->cons, x, y);
                        seen[(size_t)ru->cons*N*N + (size_t)x*N + y] = 1;
                        added = 1;
                    }
                }
            }
        }
        passes = pass;
        if (!added) break;
    }

    *db->DB_valid = 0;
    free(seen); free(cand); free(clean); free(S);
    free(scores); free(E); free(fx); free(fy);
    return passes;
}

#endif /* TENSOR_LOGIC_IMPLEMENTATION */

#endif /* TENSOR_LOGIC_H */