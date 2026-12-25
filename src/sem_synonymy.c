
/*
 * sem_synonymy.c — General semantic-synonymy service implementation.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04
 */
#define SEM_SYNONYMY_IMPLEMENTATION
#include "sem_synonymy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEFAULT_DIM 128
#define DEFAULT_EPOCHS 200
#define DEFAULT_LR 0.10f
#define DEFAULT_MARGIN 0.30f
#define MAX_LINE 1024
#define MAX_TERM 256
#define HASH_LOAD_NUM 3
#define HASH_LOAD_DEN 4

typedef struct { int index; char term[MAX_TERM]; } HashEntry;

struct SemSynonymy {
    HashEntry *ht; int ht_cap; int ht_used;
    float *emb; int dim; int n_terms;
    int *pair_a; int *pair_b; int *pair_label;
    int n_pairs; int pair_cap;
    unsigned long long rng;
};

static unsigned long long hash_string(const char *s) {
    unsigned long long h = 14695981039346656037ULL;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= (unsigned long long)*p; h *= 1099511628211ULL; }
    return h;
}

static int ht_lookup(const HashEntry *ht, int cap, const char *term) {
    int mask = cap - 1, idx = (int)(hash_string(term) & (unsigned long long)mask);
    while (ht[idx].index >= 0) {
        if (strcmp(ht[idx].term, term) == 0) return idx;
        idx = (idx + 1) & mask; }
    return -1;
}

static int ht_find_or_insert(HashEntry *ht, int cap, const char *term) {
    int mask = cap - 1, idx = (int)(hash_string(term) & (unsigned long long)mask);
    while (ht[idx].index >= 0) {
        if (strcmp(ht[idx].term, term) == 0) return idx;
        idx = (idx + 1) & mask; }
    memcpy(ht[idx].term, term, strlen(term) + 1);
    ht[idx].index = -2; return idx;
}

static void ht_clear(HashEntry *ht, int cap) {
    for (int i = 0; i < cap; i++) { ht[i].index = -1; ht[i].term[0] = '\0'; }
}

static unsigned long long rng_next(SemSynonymy *sm) {
    unsigned long long z = (sm->rng += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
static float rng_unit(SemSynonymy *sm) {
    /* Map [0, 0x7fffffff] -> [-1.0, 1.0].  The old code mapped to [-1, 0],
     * stranding every initial vector in the negative orthant and inflating
     * mean initial cosine to ~0.75 instead of ~0.0 (see sem_synonymy.h). */
    unsigned long long v = rng_next(sm) >> 33;  /* 0 to 0x7fffffff */
    return (float)((double)v / (double)0x7fffffff * 2.0 - 1.0);
}
static void vec_normalize(float *v, int d) {
    double ss = 0.0f;
    for (int i = 0; i < d; i++) ss += (double)v[i] * (double)v[i];
    float norm = (float)sqrt(ss);
    if (norm > 1e-8f) { float inv = 1.0f / norm; for (int i = 0; i < d; i++) v[i] *= inv; }
}
static float vec_dot(const float *a, const float *b, int d) {
    double s = 0.0; for (int i = 0; i < d; i++) s += (double)a[i] * (double)b[i]; return (float)s;
}
static float *emb_row(SemSynonymy *sm, int idx) { return sm->emb + (size_t)idx * sm->dim; }

SemSynonymy *sem_synonymy_create(void) {
    SemSynonymy *sm = (SemSynonymy *)calloc(1, sizeof(SemSynonymy));
    if (!sm) return NULL;
    sm->ht_cap = 64; sm->ht = (HashEntry *)calloc((size_t)sm->ht_cap, sizeof(HashEntry));
    if (!sm->ht) { free(sm); return NULL; }
    ht_clear(sm->ht, sm->ht_cap); return sm;
}
void sem_synonymy_free(SemSynonymy *sm) {
    if (!sm) return;
    free(sm->ht); free(sm->emb); free(sm->pair_a); free(sm->pair_b); free(sm->pair_label); free(sm);
}

static int vocab_reserve(SemSynonymy *sm, int needed) {
    int cap = sm->ht_cap;
    while (cap * HASH_LOAD_NUM / HASH_LOAD_DEN < needed) cap *= 2;
    if (cap == sm->ht_cap) return 0;
    HashEntry *nht = (HashEntry *)calloc((size_t)cap, sizeof(HashEntry));
    if (!nht) return -1; ht_clear(nht, cap);
    for (int i = 0; i < sm->ht_cap; i++) {
        if (sm->ht[i].index < 0) continue;
        int idx = ht_find_or_insert(nht, cap, sm->ht[i].term);
        nht[idx].index = sm->ht[i].index; }
    free(sm->ht); sm->ht = nht; sm->ht_cap = cap; return 0;
}
static int vocab_add(SemSynonymy *sm, const char *term) {
    int idx = ht_lookup(sm->ht, sm->ht_cap, term);
    if (idx >= 0) return sm->ht[idx].index;
    if (vocab_reserve(sm, sm->ht_used + 1) < 0) return -1;
    idx = ht_find_or_insert(sm->ht, sm->ht_cap, term);
    if (idx < 0) return -1;
    sm->ht[idx].index = sm->n_terms; sm->ht_used++; return sm->n_terms++;
}
static int vocab_find(SemSynonymy *sm, const char *term) {
    int idx = ht_lookup(sm->ht, sm->ht_cap, term);
    return idx < 0 ? -1 : sm->ht[idx].index;
}
static int pair_add(SemSynonymy *sm, int a, int b, int label) {
    if (sm->n_pairs >= sm->pair_cap) {
        int cap = sm->pair_cap == 0 ? 256 : sm->pair_cap * 2;
        int *na = (int *)realloc(sm->pair_a, (size_t)cap * sizeof(int));
        int *nb = (int *)realloc(sm->pair_b, (size_t)cap * sizeof(int));
        int *nl = (int *)realloc(sm->pair_label, (size_t)cap * sizeof(int));
        if (!na || !nb || !nl) return -1;
        sm->pair_a = na; sm->pair_b = nb; sm->pair_label = nl; sm->pair_cap = cap; }
    sm->pair_a[sm->n_pairs] = a; sm->pair_b[sm->n_pairs] = b;
    sm->pair_label[sm->n_pairs] = label; sm->n_pairs++; return 0;
}
static void strip(char *s) {
    int n = (int)strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t')) s[--n] = '\0';
}
static int parse_line(char *line, char *ta, char *tb, int *label) {
    if (line[0] == '\0' || line[0] == '#') return -1;
    /* Skip TSV header row: term_a<TAB>term_b<TAB>label */
    if (strncmp(line, "term_a\tterm_b\tlabel", 21) == 0) return -1;
    char *p = line; int i = 0;
    while (*p && *p != '\t' && i < MAX_TERM - 1) ta[i++] = *p++; ta[i] = '\0';
    if (*p != '\t') return -1; p++; i = 0;
    while (*p && *p != '\t' && i < MAX_TERM - 1) tb[i++] = *p++; tb[i] = '\0';
    if (*p != '\t') return -1; p++; *label = (int)strtol(p, NULL, 10); return 0;
}

int sem_synonymy_train(SemSynonymy *sm, const char *data_path,
                        int dim, int epochs, float lr, float margin, unsigned seed) {
    char line[MAX_LINE], ta[MAX_TERM], tb[MAX_TERM]; int label;
    FILE *f = fopen(data_path, "r");
    if (!f) return -1;
    while (fgets(line, sizeof(line), f)) {
        strip(line);
        if (parse_line(line, ta, tb, &label) < 0) continue;
        vocab_add(sm, ta); vocab_add(sm, tb); }
    if (sm->n_terms == 0) { fclose(f); return -1; }
    sm->dim = dim;
    sm->emb = (float *)calloc((size_t)sm->n_terms * (size_t)dim, sizeof(float));
    if (!sm->emb) { fclose(f); return -1; }
    sm->rng = (unsigned long long)seed;
    for (int i = 0; i < sm->n_terms; i++) {
        float *row = emb_row(sm, i);
        for (int j = 0; j < dim; j++) row[j] = rng_unit(sm);
        vec_normalize(row, dim); }
    rewind(f);
    while (fgets(line, sizeof(line), f)) {
        strip(line);
        if (parse_line(line, ta, tb, &label) < 0) continue;
        int a = vocab_find(sm, ta); int b = vocab_find(sm, tb);
        if (a < 0 || b < 0) continue;
        pair_add(sm, a, b, label); }
    fclose(f);
    float *ga = (float *)malloc((size_t)dim * sizeof(float));
    float *gb = (float *)malloc((size_t)dim * sizeof(float));
    if (!ga || !gb) { free(ga); free(gb); return -1; }
    for (int ep = 0; ep < epochs; ep++) {
        for (int p = 0; p < sm->n_pairs; p++) {
            int a = sm->pair_a[p], b = sm->pair_b[p], lab = sm->pair_label[p];
            float *ea = emb_row(sm, a), *eb = emb_row(sm, b);
            float sim = vec_dot(ea, eb, dim), scale;
            if (lab == 1) { scale = -2.0f * (1.0f - sim); }
            else { if (sim <= margin) continue; scale = 2.0f * (sim - margin); }
            for (int i = 0; i < dim; i++) { ga[i] = scale * eb[i]; gb[i] = scale * ea[i]; }
            for (int i = 0; i < dim; i++) { ea[i] -= lr * ga[i]; eb[i] -= lr * gb[i]; }
            vec_normalize(ea, dim); vec_normalize(eb, dim); } }
    free(ga); free(gb); return 0;
}

float sem_synonymy_similarity(SemSynonymy *sm, const char *ta, const char *tb) {
    if (!sm || sm->n_terms == 0) return 0.0f;
    int a = vocab_find(sm, ta), b = vocab_find(sm, tb);
    if (a < 0 || b < 0) return 0.0f;
    if (a == b) return 1.0f;
    return vec_dot(emb_row(sm, a), emb_row(sm, b), sm->dim);
}
int sem_synonymy_n_terms(const SemSynonymy *sm) { return sm ? sm->n_terms : 0; }

/* Save: write (index, len, term) tuples so load can restore the exact
 * term->index mapping (hash iteration order is not deterministic). */
int sem_synonymy_save(const SemSynonymy *sm, const char *path) {
    if (!sm) return -1;
    FILE *f = fopen(path, "wb"); if (!f) return -1;
    unsigned hdr[4] = { 0x53454D53u, 2u, (unsigned)sm->n_terms, (unsigned)sm->dim };
    fwrite(hdr, sizeof(unsigned), 4, f);
    fwrite(sm->emb, sizeof(float), (size_t)sm->n_terms * (size_t)sm->dim, f);
    for (int i = 0; i < sm->ht_cap; i++) {
        if (sm->ht[i].index < 0) continue;
        int ti = sm->ht[i].index;
        unsigned char len = (unsigned char)strlen(sm->ht[i].term);
        fwrite(&ti, sizeof(int), 1, f);
        fwrite(&len, 1, 1, f); fwrite(sm->ht[i].term, 1, len, f); }
    fclose(f); return 0;
}
SemSynonymy *sem_synonymy_load(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    unsigned hdr[4];
    if (fread(hdr, sizeof(unsigned), 4, f) != 4) { fclose(f); return NULL; }
    if (hdr[0] != 0x53454D53u || (hdr[1] != 1u && hdr[1] != 2u)) { fclose(f); return NULL; }
    SemSynonymy *sm = sem_synonymy_create();
    if (!sm) { fclose(f); return NULL; }
    sm->n_terms = (int)hdr[2]; sm->dim = (int)hdr[3];
    sm->emb = (float *)calloc((size_t)sm->n_terms * (size_t)sm->dim, sizeof(float));
    if (!sm->emb) { sem_synonymy_free(sm); fclose(f); return NULL; }
    if (fread(sm->emb, sizeof(float), (size_t)sm->n_terms * (size_t)sm->dim, f)
        != (size_t)sm->n_terms * (size_t)sm->dim) { sem_synonymy_free(sm); fclose(f); return NULL; }
    vocab_reserve(sm, sm->n_terms);
    if (hdr[1] == 2u) {
        /* v2: (index, len, term) tuples � restore exact mapping. */
        for (int i = 0; i < sm->n_terms; i++) {
            int ti; unsigned char len; char term[MAX_TERM];
            if (fread(&ti, sizeof(int), 1, f) != 1) break;
            if (fread(&len, 1, 1, f) != 1) break;
            if (fread(term, 1, len, f) != len) break;
            term[len] = '\0';
            int idx = ht_find_or_insert(sm->ht, sm->ht_cap, term);
            sm->ht[idx].index = ti; sm->ht_used++; }
    } else {
        /* v1: (len, term) tuples � sequential index assignment. */
        for (int i = 0; i < sm->n_terms; i++) {
            unsigned char len; char term[MAX_TERM];
            if (fread(&len, 1, 1, f) != 1) break;
            if (fread(term, 1, len, f) != len) break;
            term[len] = '\0';
            int idx = ht_find_or_insert(sm->ht, sm->ht_cap, term);
            sm->ht[idx].index = i; sm->ht_used++; }
    }
    fclose(f); return sm;
}
