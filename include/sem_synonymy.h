/*
 * sem_synonymy.h — General semantic-synonymy service.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04
 *
 * A standalone engine that learns term embeddings from labeled synonym pairs,
 * then answers "how semantically similar are these two terms?" queries.
 *
 * GENERAL BY CONSTRUCTION: the training data is a TSV file (term_a, term_b,
 * label), not hardcoded pairs. Adding synonyms = appending rows. The examples
 * (person/man, tool/sledgehammer) are training instances, not the whole set.
 *
 * The service maintains a global term -> unit-vector embedding space trained
 * with a contrastive loss: synonym pairs are pulled together, non-synonym
 * pairs pushed apart (with a margin). Similarity = cosine similarity of the
 * trained embeddings.
 *
 * Layer 2 compliant: includes only C stdlib. No dependency on tensor_logic.h,
 * truth_engine.h, or any project-specific header. Self-contained.
 *
 * Build (standalone test):
 *   gcc -O2 -Wall -Wextra -Iinclude -o bin_sem_synonymy_test.exe \
 *       src/sem_synonymy_test.c src/sem_synonymy.c -lm
 */

#ifndef SEM_SYNONYMY_H
#define SEM_SYNONYMY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

/* Opaque model handle. */
typedef struct SemSynonymy SemSynonymy;

/* ---- lifecycle -------------------------------------------------------- */

/* Create an empty model (no terms, no embeddings). */
SemSynonymy *sem_synonymy_create(void);

/* Free a model and all associated memory. */
void sem_synonymy_free(SemSynonymy *sm);

/* ---- training --------------------------------------------------------- */

/* Train on labeled pairs from a TSV file (header + rows of term_a<TAB>term_b<TAB>label).
 * dim: embedding dimension (power of 2 recommended, e.g. 64-256).
 * epochs: number of full passes over the data.
 * lr: learning rate (e.g. 0.05-0.20).
 * margin: contrastive margin for negative pairs (e.g. 0.20-0.50). Negative
 *         pairs with similarity below the margin incur no loss.
 * seed: RNG seed for reproducible initialization.
 * Returns 0 on success, -1 on file error. */
int sem_synonymy_train(SemSynonymy *sm, const char *data_path,
                        int dim, int epochs, float lr, float margin,
                        unsigned seed);

/* ---- query ------------------------------------------------------------ */

/* Semantic similarity between two terms.
 * Returns cosine similarity in [-1, 1]. Returns 0.0f if either term is unknown
 * (not present in the training data) — 0 is the "no signal" value for
 * unit-sphere embeddings (random vectors have expected similarity 0). */
float sem_synonymy_similarity(SemSynonymy *sm, const char *term_a, const char *term_b);

/* Number of terms in the model's vocabulary. */
int sem_synonymy_n_terms(const SemSynonymy *sm);

/* ---- persistence ------------------------------------------------------ */

/* Save a trained model to a binary file. Returns 0 on success, -1 on error. */
int sem_synonymy_save(const SemSynonymy *sm, const char *path);

/* Load a model from a binary file. Returns NULL on error. */
SemSynonymy *sem_synonymy_load(const char *path);

#ifdef __cplusplus
}
#endif

#endif /* SEM_SYNONYMY_H */
