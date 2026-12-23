/*
 * sem_synonymy_test.c — unit tests for the semantic-synonymy service.
 *
 * Build:
 *   gcc -O2 -Wall -Wextra -Iinclude -o bin_sem_synonymy_test.exe src/sem_synonymy_test.c -lm
 *
 * Exit 0 if all tests pass.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04 */

#include "sem_synonymy.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define CHECK(cond, msg) do { \
    if (!(cond)) { fprintf(stderr, "FAIL: %s\n", msg); failures++; } \
    else { printf("PASS: %s\n", msg); } \
} while (0)

int main(void) {
    int failures = 0;

    printf("=== SemSynonymy unit tests ===\n\n");

    /* Train on the generated data. */
    SemSynonymy *sm = sem_synonymy_create();
    CHECK(sm != NULL, "create model");

    int rc = sem_synonymy_train(sm, "evals/truth/sem_synonymy_data.tsv",
                                 128, 500, 0.10f, 0.20f, 20260908u);
    CHECK(rc == 0, "train on data");
    printf("  vocabulary: %d terms\n", sem_synonymy_n_terms(sm));
    CHECK(sem_synonymy_n_terms(sm) > 100, "vocabulary has >100 terms");

    /* --- Synonym pairs should score HIGH --- */
    printf("\n--- Synonym pairs (expect HIGH) ---\n");
    float s1 = sem_synonymy_similarity(sm, "person", "man");
    float s2 = sem_synonymy_similarity(sm, "tool", "instrument");
    float s3 = sem_synonymy_similarity(sm, "automobile", "car");
    float s4 = sem_synonymy_similarity(sm, "physician", "doctor");
    float s5 = sem_synonymy_similarity(sm, "sledgehammer", "hammer");
    float s6 = sem_synonymy_similarity(sm, "enormous", "big");
    float s7 = sem_synonymy_similarity(sm, "rapid", "fast");
    float s8 = sem_synonymy_similarity(sm, "joyful", "happy");
    printf("  person~man:        %.4f\n", s1);
    printf("  tool~instrument:   %.4f\n", s2);
    printf("  automobile~car:    %.4f\n", s3);
    printf("  physician~doctor:  %.4f\n", s4);
    printf("  sledgehammer~hammer: %.4f\n", s5);
    printf("  enormous~big:      %.4f\n", s6);
    printf("  rapid~fast:        %.4f\n", s7);
    printf("  joyful~happy:      %.4f\n", s8);
    CHECK(s1 > 0.5f, "person~man > 0.5");
    CHECK(s2 > 0.5f, "tool~instrument > 0.5");
    CHECK(s3 > 0.5f, "automobile~car > 0.5");
    CHECK(s4 > 0.5f, "physician~doctor > 0.5");
    CHECK(s5 > 0.5f, "sledgehammer~hammer > 0.5");
    CHECK(s6 > 0.5f, "enormous~big > 0.5");
    CHECK(s7 > 0.5f, "rapid~fast > 0.5");
    CHECK(s8 > 0.5f, "joyful~happy > 0.5");

    /* --- Non-synonym pairs should score LOW --- */
    printf("\n--- Non-synonym pairs (expect LOW) ---\n");
    float n1 = sem_synonymy_similarity(sm, "person", "tool");
    float n2 = sem_synonymy_similarity(sm, "car", "emotion");
    float n3 = sem_synonymy_similarity(sm, "food", "journey");
    float n4 = sem_synonymy_similarity(sm, "cat", "automobile");
    float n5 = sem_synonymy_similarity(sm, "happy", "small");
    float n6 = sem_synonymy_similarity(sm, "fast", "beautiful");
    float n7 = sem_synonymy_similarity(sm, "doctor", "car");
    float n8 = sem_synonymy_similarity(sm, "house", "feeling");
    printf("  person~tool:       %.4f\n", n1);
    printf("  car~emotion:       %.4f\n", n2);
    printf("  food~journey:      %.4f\n", n3);
    printf("  cat~automobile:    %.4f\n", n4);
    printf("  happy~small:       %.4f\n", n5);
    printf("  fast~beautiful:    %.4f\n", n6);
    printf("  doctor~car:        %.4f\n", n7);
    printf("  house~feeling:     %.4f\n", n8);
    CHECK(n1 < 0.4f, "person~tool < 0.4");
    CHECK(n2 < 0.4f, "car~emotion < 0.4");
    CHECK(n3 < 0.4f, "food~journey < 0.4");
    CHECK(n4 < 0.4f, "cat~automobile < 0.4");
    CHECK(n5 < 0.4f, "happy~small < 0.4");
    CHECK(n6 < 0.4f, "fast~beautiful < 0.4");
    CHECK(n7 < 0.4f, "doctor~car < 0.4");
    CHECK(n8 < 0.4f, "house~feeling < 0.4");
    /* Also verify the synonym/non-synonym gap is large enough for a
     * detector to threshold cleanly. */
    CHECK((s1 - n1) > 0.4f, "person~man vs person~tool gap > 0.4");

    /* --- Synonym avg should be well above non-synonym avg --- */
    float syn_avg = (s1+s2+s3+s4+s5+s6+s7+s8) / 8.0f;
    float nonsyn_avg = (n1+n2+n3+n4+n5+n6+n7+n8) / 8.0f;
    printf("\n--- Averages ---\n");
    printf("  synonym avg:     %.4f\n", syn_avg);
    printf("  non-synonym avg: %.4f\n", nonsyn_avg);
    printf("  separation:      %.4f\n", syn_avg - nonsyn_avg);
    CHECK(syn_avg > nonsyn_avg + 0.4f, "synonym avg > non-synonym avg + 0.4");

    /* --- Edge cases --- */
    printf("\n--- Edge cases ---\n");
    float self_sim = sem_synonymy_similarity(sm, "person", "person");
    printf("  person~person: %.4f\n", self_sim);
    CHECK(self_sim == 1.0f, "identical term = 1.0");

    float unknown = sem_synonymy_similarity(sm, "person", "xyzzy_unknown");
    printf("  person~unknown: %.4f\n", unknown);
    CHECK(unknown == 0.0f, "unknown term = 0.0 (no signal)");

    float both_unknown = sem_synonymy_similarity(sm, "foo", "bar");
    printf("  foo~bar (both unknown): %.4f\n", both_unknown);
    CHECK(both_unknown == 0.0f, "both unknown = 0.0");

    /* --- Persistence --- */
    printf("\n--- Persistence ---\n");
    rc = sem_synonymy_save(sm, "evals/truth/sem_synonymy_model.bin");
    CHECK(rc == 0, "save model");

    SemSynonymy *sm2 = sem_synonymy_load("evals/truth/sem_synonymy_model.bin");
    CHECK(sm2 != NULL, "load model");
    if (sm2) {
        CHECK(sem_synonymy_n_terms(sm2) == sem_synonymy_n_terms(sm),
              "loaded model has same vocab size");
        float s1_loaded = sem_synonymy_similarity(sm2, "person", "man");
        printf("  person~man (loaded): %.4f (was %.4f)\n", s1_loaded, s1);
        CHECK(fabsf(s1_loaded - s1) < 1e-5f, "loaded model gives same similarity");
        sem_synonymy_free(sm2);
    }

    sem_synonymy_free(sm);

    printf("\n=== %d failures ===\n", failures);
    return failures == 0 ? 0 : 1;
}
