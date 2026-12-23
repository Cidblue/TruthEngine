/*
 * tl_lang_test.c — TL Language acceptance tests (Targets 1-7).
 * Build: gcc -O2 -Wall -Wextra -Isrc -Iinclude -o bin_tl_lang_test.exe src/tl_lang_test.c -lm
 * Exit 0 if all tests pass.
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04 */
#define TENSOR_LOGIC_IMPLEMENTATION
#define TL_LANG_IMPLEMENTATION
#include "tl_lang.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(name, cond) do { \
    if (cond) { g_pass++; printf("  PASS  %s\n", name); } \
    else      { g_fail++; printf("  FAIL  %s\n", name); } \
} while (0)

static void test_tokenizer(void) {
    printf("Test 1: tokenizer\n");
    TlToken *toks = NULL; int n = 0; char err[256];
    int rc = tl_lex("Parent(Bob, Charlie).", &toks, &n, err, sizeof(err));
    CHECK("lex ok", rc == 0);
    CHECK("token count 8", n == 8);
    if (rc == 0) {
        CHECK("tok0 IDENT", toks[0].kind == TL_TOK_IDENT);
        CHECK("tok1 LPAREN", toks[1].kind == TL_TOK_LPAREN);
        CHECK("tok5 RPAREN", toks[5].kind == TL_TOK_RPAREN);
        CHECK("tok6 DOT", toks[6].kind == TL_TOK_DOT);
        free(toks);
    }
    rc = tl_lex("Y[i+1] <- step(X)", &toks, &n, err, sizeof(err));
    CHECK("lex expr ok", rc == 0);
    if (rc == 0) free(toks);
    rc = tl_lex("a @ b", &toks, &n, err, sizeof(err));
    CHECK("lex rejects @", rc < 0);
}

static void test_fact(void) {
    printf("Test 2: fact parse\n");
    TlProgram p = tl_parse("Parent(Bob, Charlie).");
    CHECK("fact ok", tl_program_ok(&p) && p.n_stmts == 1);
    if (p.n_stmts == 1) {
        CHECK("fact kind", p.stmts[0].kind == TL_STMT_FACT);
        CHECK("fact name", strcmp(p.stmts[0].name, "Parent") == 0);
        CHECK("fact 2 args", p.stmts[0].n_args == 2);
        CHECK("fact arg0", p.stmts[0].n_args >= 1 &&
              strcmp(p.stmts[0].args[0].name, "Bob") == 0);
        CHECK("fact arg1", p.stmts[0].n_args >= 2 &&
              strcmp(p.stmts[0].args[1].name, "Charlie") == 0);
    }
    tl_program_free(&p);
}

static void test_rule(void) {
    printf("Test 3: rule parse\n");
    TlProgram p = tl_parse("Ancestor(x, z) <- Ancestor(x, y), Parent(y, z).");
    CHECK("rule ok", tl_program_ok(&p) && p.n_stmts == 1);
    if (p.n_stmts == 1) {
        CHECK("rule kind", p.stmts[0].kind == TL_STMT_RULE);
        CHECK("rule head", strcmp(p.stmts[0].name, "Ancestor") == 0);
        CHECK("rule 2 body", p.stmts[0].n_body == 2);
        CHECK("body0", p.stmts[0].n_body >= 1 &&
              strcmp(p.stmts[0].body[0].name, "Ancestor") == 0);
        CHECK("body1", p.stmts[0].n_body >= 2 &&
              strcmp(p.stmts[0].body[1].name, "Parent") == 0);
    }
    tl_program_free(&p);
}

static void test_equation_bracket(void) {
    printf("Test 4: bracketed equation with step\n");
    TlProgram p = tl_parse("Y[i] = step(W[i] X[i]).");
    CHECK("eq ok", tl_program_ok(&p) && p.n_stmts == 1);
    if (p.n_stmts == 1) {
        CHECK("eq kind", p.stmts[0].kind == TL_STMT_EQUATION);
        CHECK("lhs Y", strcmp(p.stmts[0].lhs_name, "Y") == 0);
        CHECK("rhs func", p.stmts[0].rhs && p.stmts[0].rhs->kind == 3);
        if (p.stmts[0].rhs && p.stmts[0].rhs->kind == 3)
            CHECK("func step", strcmp(p.stmts[0].rhs->u.call.name, "step") == 0);
    }
    tl_program_free(&p);
}

static void test_query(void) {
    printf("Test 5: query\n");
    TlProgram p = tl_parse("Ancestor(Alice, x)?");
    CHECK("query ok", tl_program_ok(&p) && p.n_stmts == 1);
    if (p.n_stmts == 1) {
        CHECK("query kind", p.stmts[0].kind == TL_STMT_QUERY);
        CHECK("query name", strcmp(p.stmts[0].name, "Ancestor") == 0);
        CHECK("query 2 args", p.stmts[0].n_args == 2);
    }
    tl_program_free(&p);
}

static void test_program(void) {
    printf("Test 6: multi-statement program\n");
    TlProgram p = tl_parse(
        "Parent(Bob, Charlie).\n"
        "Parent(Charlie, Dana).\n"
        "Ancestor(x, z) <- Ancestor(x, y), Parent(y, z).\n"
        "Ancestor(x, y) <- Parent(x, y).\n"
        "Ancestor(Alice, x)?\n");
    CHECK("program ok", tl_program_ok(&p) && p.n_stmts == 5);
    if (p.n_stmts == 5) {
        CHECK("stmt0 fact", p.stmts[0].kind == TL_STMT_FACT);
        CHECK("stmt2 rule", p.stmts[2].kind == TL_STMT_RULE);
        CHECK("stmt4 query", p.stmts[4].kind == TL_STMT_QUERY);
    }
    tl_program_free(&p);
}

static void test_errors(void) {
    printf("Test 7: error handling\n");
    TlProgram p = tl_parse("Parent(Bob, Charlie)");
    CHECK("missing dot fails", !tl_program_ok(&p));
    tl_program_free(&p);
    p = tl_parse("Parent(Bob, @).");
    CHECK("bad token fails", !tl_program_ok(&p));
    tl_program_free(&p);
}

static void test_file_io(void) {
    printf("Test 8: tensor file I/O round-trip\n");
    int shape[2] = {3, 2};
    TL_Tensor t = tl_tensor_create(2, shape);
    t.data[0] = 1.0f; t.data[3] = 5.5f; t.data[5] = -2.0f;
    CHECK("write ok", tl_tensor_write_file("_tl_test_tensor.txt", &t) == 1);
    TL_Tensor r;
    int okr = tl_tensor_read_file("_tl_test_tensor.txt", &r);
    CHECK("read ok", okr == 1);
    if (okr) {
        CHECK("read shape", r.rank == 2 && r.shape[0] == 3 && r.shape[1] == 2);
        CHECK("read data", r.data[0] == 1.0f && r.data[3] == 5.5f && r.data[5] == -2.0f);
        tl_tensor_free(&r);
    }
    tl_tensor_free(&t);
}

static void test_text_bool(void) {
    printf("Test 9: text -> Boolean matrix\n");
    FILE *f = fopen("_tmp_text.txt", "w");
    fputs("Alice loves Bob", f);
    fclose(f);
    TL_Tensor m;
    CHECK("text->bool ok", tl_text_to_bool_tensor("_tmp_text.txt", &m) == 1);
    if (m.data) {
        CHECK("shape 3x3", m.rank == 2 && m.shape[0] == 3 && m.shape[1] == 3);
        int idx[2];
        idx[0]=0; idx[1]=0; CHECK("M(0,Alice)", tl_tensor_get(&m, idx) == 1.0f);
        idx[0]=1; idx[1]=1; CHECK("M(1,loves)", tl_tensor_get(&m, idx) == 1.0f);
        idx[0]=2; idx[1]=2; CHECK("M(2,Bob)", tl_tensor_get(&m, idx) == 1.0f);
        tl_tensor_free(&m);
    }
}

static int fact_has(const TlFact *const *facts, size_t n,
                    const char *a0, const char *a1) {
    for (size_t i = 0; i < n; i++)
        if (facts[i]->n_args == 2 &&
            strcmp(facts[i]->args[0], a0) == 0 &&
            strcmp(facts[i]->args[1], a1) == 0) return 1;
    return 0;
}

static void test_kb_forward_ancestor(void) {
    printf("Test 10: forward chaining full deductive closure\n");
    TlProgram p = tl_parse(
        "Parent(Alice, Bob).\n"
        "Parent(Bob, Charlie).\n"
        "Parent(Charlie, Dana).\n"
        "Ancestor(x, y) <- Parent(x, y).\n"
        "Ancestor(x, z) <- Ancestor(x, y), Ancestor(y, z).\n");
    CHECK("ancestor program parses", tl_program_ok(&p));
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &p);
    CHECK("kb load ok", kb.ok);
    int passes = tl_kb_forward(&kb);
    CHECK("forward terminates", passes > 0);

    const char *pat[2] = {"Alice", NULL};
    size_t n;
    const TlFact **res = tl_kb_match(&kb, "Ancestor", pat, 2, &n);
    CHECK("Alice ancestors = 3", n == 3);
    if (n == 3) {
        CHECK("has Bob", fact_has(res, n, "Alice", "Bob"));
        CHECK("has Charlie", fact_has(res, n, "Alice", "Charlie"));
        CHECK("has Dana", fact_has(res, n, "Alice", "Dana"));
    }
    free((void*)res);

    const char *pat2[2] = {"Charlie", NULL};
    res = tl_kb_match(&kb, "Ancestor", pat2, 2, &n);
    CHECK("Charlie ancestor count", n == 1);
    if (n == 1) CHECK("Charlie -> Dana", fact_has(res, n, "Charlie", "Dana"));
    free((void*)res);

    res = tl_kb_match(&kb, "Parent", NULL, 0, &n);
    CHECK("parent facts 3", n == 3);
    free((void*)res);

    tl_kb_free(&kb);
    tl_program_free(&p);
}

static void test_kb_cyclic_terminates(void) {
    printf("Test 11. cyclic rules reach fixpoint\n");
    TlProgram p = tl_parse(
        "Edge(A, B).\n"
        "Edge(B, A).\n"
        "Path(x, y) <- Edge(x, y).\n"
        "Path(x, z) <- Path(x, y), Edge(y, z).\n");
    CHECK("cyclic program parses", tl_program_ok(&p));
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &p);
    CHECK("cyclic load ok", kb.ok);
    int passes = tl_kb_forward(&kb);
    CHECK("cyclic fixpoint terminates", passes >= 0);
    size_t n;
    const TlFact **res = tl_kb_match(&kb, "Path", NULL, 0, &n);
    CHECK("Path closure has 4 facts", n == 4);
    if (n == 4) {
        CHECK("has A->B", fact_has(res, n, "A", "B"));
        CHECK("has B->A", fact_has(res, n, "B", "A"));
        CHECK("has A->A", fact_has(res, n, "A", "A"));
        CHECK("has B->B", fact_has(res, n, "B", "B"));
    }
    free((void*)res);
    tl_kb_free(&kb);
    tl_program_free(&p);
}

static void test_kb_scale_chain(void) {
    printf("Test 12. forward chaining at scale (N=8 chain, directionality)\n");
    TlProgram p = tl_parse(
        "Parent(P0, P1). Parent(P1, P2). Parent(P2, P3). Parent(P3, P4).\n"
        "Parent(P4, P5). Parent(P5, P6). Parent(P6, P7).\n"
        "Ancestor(x, y) <- Parent(x, y).\n"
        "Ancestor(x, z) <- Ancestor(x, y), Ancestor(y, z).\n");
    CHECK("scale program parses", tl_program_ok(&p));
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &p);
    CHECK("scale load ok", kb.ok);
    int passes = tl_kb_forward(&kb);
    CHECK("scale terminates", passes >= 0);

    size_t n;
    const char *pat[2] = {"P0", NULL};
    const TlFact **res = tl_kb_match(&kb, "Ancestor", pat, 2, &n);
    CHECK("P0 has 7 ancestors", n == 7);
    if (n == 7) {
        CHECK("has P0->P7", fact_has(res, n, "P0", "P7"));
        CHECK("direction: no P7->P0 reverse leak",
              !fact_has(res, n, "P7", "P0"));
    }
    free((void*)res);

    /* Full closure count: 8 entities, transitive closure = 8*7/2 = 28 */
    res = tl_kb_match(&kb, "Ancestor", NULL, 0, &n);
    CHECK("full Ancestor closure 28", n == 28);
    free((void*)res);

    /* Deduplication: re-running forward chaining adds nothing */
    int passes2 = tl_kb_forward(&kb);
    CHECK("second forward is no-op", passes2 == 0);
    tl_kb_free(&kb);
    tl_program_free(&p);
}

/* ---- Target 3: Backward chaining ---- */

static int answer_has(const TlQueryResult *r, const char *a0, const char *a1) {
    for (size_t i = 0; i < r->n_answers; i++)
        if (r->answers[i].n_args == 2 &&
            strcmp(r->answers[i].args[0], a0) == 0 &&
            strcmp(r->answers[i].args[1], a1) == 0) return 1;
    return 0;
}

static void test_backward_ancestor(void) {
    printf("Test 13. backward chaining: Ancestor(Alice, x) and ground query\n");
    TlProgram p = tl_parse(
        "Parent(Alice, Bob).\n"
        "Parent(Bob, Charlie).\n"
        "Parent(Charlie, Dana).\n"
        "Ancestor(x, y) <- Parent(x, y).\n"
        "Ancestor(x, z) <- Ancestor(x, y), Ancestor(y, z).\n");
    CHECK("backward program parses", tl_program_ok(&p));
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &p);
    CHECK("backward load ok", kb.ok);

    /* Ancestor(Alice, x) -> {Bob, Charlie, Dana} */
    const char *pat[2] = {"Alice", NULL};
    TlQueryResult r = tl_kb_query(&kb, "Ancestor", pat, 2);
    CHECK("query ok", r.ok);
    CHECK("Alice ancestors = 3", r.n_answers == 3);
    if (r.n_answers == 3) {
        CHECK("has Bob", answer_has(&r, "Alice", "Bob"));
        CHECK("has Charlie", answer_has(&r, "Alice", "Charlie"));
        CHECK("has Dana", answer_has(&r, "Alice", "Dana"));
    }
    tl_query_result_free(&r);

    const char *pat2[2] = {"Alice", "Charlie"};
    CHECK("ground query true", tl_kb_query_bool(&kb, "Ancestor", pat2, 2));
    const char *pat3[2] = {"Alice", "Dana"};
    CHECK("ground query true 2", tl_kb_query_bool(&kb, "Ancestor", pat3, 2));
    const char *pat4[2] = {"Dana", "Alice"};
    CHECK("ground query false (direction)", !tl_kb_query_bool(&kb, "Ancestor", pat4, 2));

    tl_kb_free(&kb);
    tl_program_free(&p);
}

static void test_backward_no_match(void) {
    printf("Test 14. backward chaining: no matching facts/rules\n");
    TlProgram p = tl_parse(
        "Parent(Alice, Bob).\n"
        "Ancestor(x, y) <- Parent(x, y).\n");
    CHECK("nomatch program parses", tl_program_ok(&p));
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &p);
    CHECK("nomatch load ok", kb.ok);

    const char *pat[2] = {"Alice", NULL};
    TlQueryResult r = tl_kb_query(&kb, "Sibling", pat, 2);
    CHECK("unknown relation ok (not error)", r.ok);
    CHECK("unknown relation empty", r.n_answers == 0);
    tl_query_result_free(&r);

    const char *pat2[2] = {"Zed", NULL};
    r = tl_kb_query(&kb, "Parent", pat2, 2);
    CHECK("no matching fact ok", r.ok);
    CHECK("no matching fact empty", r.n_answers == 0);
    tl_query_result_free(&r);

    tl_kb_free(&kb);
    tl_program_free(&p);
}

static void test_backward_agrees_forward(void) {
    printf("Test 15. backward chaining agrees with forward chaining\n");
    TlProgram p = tl_parse(
        "Parent(Alice, Bob).\n"
        "Parent(Bob, Charlie).\n"
        "Parent(Charlie, Dana).\n"
        "Ancestor(x, y) <- Parent(x, y).\n"
        "Ancestor(x, z) <- Ancestor(x, y), Ancestor(y, z).\n");
    CHECK("agree program parses", tl_program_ok(&p));

    TlKB fkb;
    tl_kb_init(&fkb);
    tl_kb_load(&fkb, &p);
    tl_kb_forward(&fkb);
    size_t nf;
    const TlFact **fres = tl_kb_match(&fkb, "Ancestor", NULL, 0, &nf);
    CHECK("forward closure 6", nf == 6);
    free((void*)fres);

    TlKB bkb;
    tl_kb_init(&bkb);
    tl_kb_load(&bkb, &p);
    const char *pat[2] = {"Alice", NULL};
    TlQueryResult r = tl_kb_query(&bkb, "Ancestor", pat, 2);
    CHECK("backward Alice = 3", r.ok && r.n_answers == 3);
    tl_query_result_free(&r);

    const char *pairs[][2] = {
        {"Alice","Bob"}, {"Alice","Charlie"}, {"Alice","Dana"},
        {"Bob","Charlie"}, {"Bob","Dana"}, {"Charlie","Dana"}
    };
    int all_true = 1;
    for (size_t i = 0; i < 6; i++) {
        const char *g[2] = {pairs[i][0], pairs[i][1]};
        if (!tl_kb_query_bool(&bkb, "Ancestor", g, 2)) { all_true = 0; break; }
    }
    CHECK("all forward facts answerable backward", all_true);

    tl_kb_free(&bkb);
    tl_kb_free(&fkb);
    tl_program_free(&p);
}

/* ---- Target 4: Autodiff engine (Section 3.3) ---- */

static void test_ad_elementwise_deriv(void) {
    printf("Test 16. autodiff: Y[i] = W[i] X[i]  ->  dY/dW = X\n");
    TlAD ad; tl_ad_init(&ad);
    int s1[1] = {4};
    int wv = tl_ad_add_var(&ad, "W", 1, s1, 1);
    int xv = tl_ad_add_var(&ad, "X", 1, s1, 0);
    int yv = tl_ad_add_var(&ad, "Y", 1, s1, 0);
    CHECK("add vars", wv == 0 && xv == 1 && yv == 2);
    float Wd[4] = {1, 2, 3, 4};
    float Xd[4] = {5, 6, 7, 8};
    memcpy(ad.vars[wv].val.data, Wd, sizeof(Wd));
    memcpy(ad.vars[xv].val.data, Xd, sizeof(Xd));
    /* The acceptance equation is Y[i] = W[i] X[i] (elementwise, no contraction,
     * since i appears on the LHS — paper 3.1). */
    TlProgram p = tl_parse("Y[i] = W[i] X[i].");
    CHECK("elementwise program parses", tl_program_ok(&p));
    CHECK("load equations", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("forward", tl_ad_forward(&ad));
    /* Y[i] = W[i]*X[i] = {5,12,21,32} */
    int ok = fabsf(ad.vars[yv].val.data[0] - 5.0f) < 1e-5f &&
             fabsf(ad.vars[yv].val.data[1] - 12.0f) < 1e-5f &&
             fabsf(ad.vars[yv].val.data[2] - 21.0f) < 1e-5f &&
             fabsf(ad.vars[yv].val.data[3] - 32.0f) < 1e-5f;
    CHECK("Y == W*X", ok);
    CHECK("backward", tl_ad_backward(&ad, "Y"));
    ok = 1;
    for (int i = 0; i < 4; i++)
        if (fabsf(ad.vars[wv].grad.data[i] - Xd[i]) > 1e-5f) ok = 0;
    CHECK("dL/dW == X", ok);
    ok = 1;
    for (int i = 0; i < 4; i++)
        if (fabsf(ad.vars[xv].grad.data[i] - Wd[i]) > 1e-5f) ok = 0;
    CHECK("dL/dX == W", ok);
    tl_ad_free(&ad);
}

static void test_ad_matmul_deriv(void) {
    printf("Test 17. autodiff: Y[i,j] = M[i,k] X[k,j]\n");
    TlAD ad; tl_ad_init(&ad);
    int sM[2] = {2, 3}, sX[2] = {3, 2}, sY[2] = {2, 2};
    int mv = tl_ad_add_var(&ad, "M", 2, sM, 1);
    int xv = tl_ad_add_var(&ad, "X", 2, sX, 0);
    int yv = tl_ad_add_var(&ad, "Y", 2, sY, 0);
    for (int i = 0; i < 2; i++)
        for (int k = 0; k < 3; k++)
            ad.vars[mv].val.data[i * 3 + k] = (float)i + 0.5f * k;
    for (int k = 0; k < 3; k++)
        for (int j = 0; j < 2; j++)
            ad.vars[xv].val.data[k * 2 + j] = (float)(2 * k + j);
    TlProgram p = tl_parse("Y[i,j] = M[i,k] X[k,j].");
    CHECK("matmul program parses", tl_program_ok(&p));
    CHECK("matmul load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("matmul forward", tl_ad_forward(&ad));
    float ye[4] = {5.0f, 6.5f, 11.0f, 15.5f};
    int ok = 1;
    for (int i = 0; i < 4; i++)
        if (fabsf(ad.vars[yv].val.data[i] - ye[i]) > 1e-4f) ok = 0;
    CHECK("Y == M*X", ok);
    CHECK("matmul backward", tl_ad_backward(&ad, "Y"));
    /* loss = sum Y  =>  dL/dM[i,k] = sum_j X[k,j] = {1,5,9} */
    float xs[3] = {1.0f, 5.0f, 9.0f};
    ok = 1;
    for (int i = 0; i < 2; i++)
        for (int k = 0; k < 3; k++)
            if (fabsf(ad.vars[mv].grad.data[i * 3 + k] - xs[k]) > 1e-4f) ok = 0;
    CHECK("dL/dM[i,k] = sum_j X[k,j]", ok);
    tl_ad_free(&ad);
}

static void test_ad_tucker_gradient(void) {
    printf("Test 18. autodiff Tucker program vs tl_prog_backward\n");
    int R = 2, N = 4, D = 3;
    TlAD ad; tl_ad_init(&ad);
    (void)R; (void)N; (void)D;
    int sR[3], sRN[3], sE[2];
    sR[0] = R; sR[1] = D; sR[2] = D;
    sRN[0] = R; sRN[1] = N; sRN[2] = N;
    sE[0] = N; sE[1] = D;
    int er = tl_ad_add_var(&ad, "EmbR", 3, sR, 1);
    int ev = tl_ad_add_var(&ad, "Emb", 2, sE, 1);
    int db = tl_ad_add_var(&ad, "DB", 3, sRN, 0);
    int rc = tl_ad_add_var(&ad, "Recon", 3, sRN, 0);
    int ls = tl_ad_add_var(&ad, "Loss", 3, sRN, 0);
    CHECK("tucker vars", er == 0 && ev == 1 && db == 2 && rc == 3 && ls == 4);

    /* Deterministic, non-trivial values so every gradient is nonzero.
     * NOTE: use int arithmetic — (size_t)((i % 7) - 3) would wrap unsigned
     * to a huge value and corrupt the buffers with inf/nan. */
    size_t nr = (size_t)R * D * D;
    for (size_t i = 0; i < nr; i++)
        ad.vars[er].val.data[i] = (float)((int)(i % 7) - 3) * 0.3f;
    nr = (size_t)N * D;
    for (size_t i = 0; i < nr; i++)
        ad.vars[ev].val.data[i] = (float)((int)(i % 5) - 2) * 0.4f;
    nr = (size_t)R * N * N;
    for (size_t i = 0; i < nr; i++)
        ad.vars[db].val.data[i] = (float)(int)(i % 3) * 0.2f;

    TlProgram p = tl_parse(
        "Recon[r,x,y] = EmbR[r,i,j] Emb[x,i] Emb[y,j].\n"
        "Loss[r,x,y] = (Recon[r,x,y] - DB[r,x,y]) * (Recon[r,x,y] - DB[r,x,y]).\n");
    CHECK("tucker program parses", tl_program_ok(&p));
    CHECK("tucker load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("tucker forward", tl_ad_forward(&ad));

    /* Reference forward. */
    float *EmbRf = ad.vars[er].val.data;
    float *EmbF  = ad.vars[ev].val.data;
    float *DBf   = ad.vars[db].val.data;
    float *ReconTL = (float*)malloc(sizeof(float) * (size_t)R * N * N);
    float *EmbD2[4];
    for (int x = 0; x < N; x++) EmbD2[x] = EmbF + x * D;
    tl_prog_forward(ReconTL, EmbRf, EmbD2, R, N, D);
    double num = 0, den = 0;
    for (size_t i = 0; i < (size_t)R * N * N; i++) {
        num += fabs((double)ad.vars[rc].val.data[i] - ReconTL[i]);
        den += fabs((double)ReconTL[i]);
    }
    CHECK("AD Recon ~ tl_prog_forward (<1e-4)", den > 0 && num / den < 1e-4);

    CHECK("tucker backward", tl_ad_backward(&ad, "Loss"));

    /* Reference backward (same squared loss). */
    float *dEmbR = (float*)calloc((size_t)R * D * D, sizeof(float));
    float *dEmbB[4];
    for (int x = 0; x < N; x++) dEmbB[x] = (float*)calloc((size_t)D, sizeof(float));
    tl_prog_backward(dEmbR, dEmbB, EmbRf, EmbD2, DBf, ReconTL, R, N, D);

    num = 0; den = 0;
    for (size_t i = 0; i < (size_t)R * D * D; i++) {
        num += fabs((double)ad.vars[er].grad.data[i] - dEmbR[i]);
        den += fabs((double)dEmbR[i]);
    }
    CHECK("AD dEmbR matches tl_prog_backward (<1e-4)", den > 0 && num / den < 1e-4);

    num = 0; den = 0;
    for (int x = 0; x < N; x++)
        for (int i = 0; i < D; i++) {
            num += fabs((double)ad.vars[ev].grad.data[x * D + i] - dEmbB[x][i]);
            den += fabs((double)dEmbB[x][i]);
        }
    CHECK("AD dEmb matches tl_prog_backward (<1e-4)", den > 0 && num / den < 1e-4);

    free(ReconTL);
    free(dEmbR);
    for (int x = 0; x < N; x++) free(dEmbB[x]);
    tl_ad_free(&ad);
}

static void test_ad_perceptron_and(void) {
    printf("Test 19. parsed loss trains a 1-layer perceptron (AND)\n");
    TlAD ad; tl_ad_init(&ad);
    int wv1 = tl_ad_add_var(&ad, "W1", 0, NULL, 1);
    int wv2 = tl_ad_add_var(&ad, "W2", 0, NULL, 1);
    int bv  = tl_ad_add_var(&ad, "B", 0, NULL, 1);
    int v1  = tl_ad_add_var(&ad, "V1", 0, NULL, 0);
    int v2  = tl_ad_add_var(&ad, "V2", 0, NULL, 0);
    int t   = tl_ad_add_var(&ad, "T", 0, NULL, 0);
    int z   = tl_ad_add_var(&ad, "Z", 0, NULL, 0);
    int o   = tl_ad_add_var(&ad, "Out", 0, NULL, 0);
    int lov = tl_ad_add_var(&ad, "Loss", 0, NULL, 0);
    CHECK("perceptron vars", wv1==0&&wv2==1&&bv==2&&v1==3&&v2==4&&t==5&&z==6&&o==7&&lov==8);
    ad.vars[wv1].val.data[0] = 0.1f;
    ad.vars[wv2].val.data[0] = 0.1f;
    ad.vars[bv ].val.data[0] = 0.0f;
    TlProgram p = tl_parse(
        "Z = W1 V1 + W2 V2 + B.\n"
        "Out = sigmoid(Z).\n"
        "Loss = (Out - T) * (Out - T).\n");
    CHECK("perceptron program parses", tl_program_ok(&p));
    CHECK("perceptron load", tl_ad_load(&ad, &p));
    tl_program_free(&p);

    static const float X[4][2] = {{0,0},{0,1},{1,0},{1,1}};
    static const float Y[4] = {0,0,0,1};
    int epochs = 400;
    for (int ep = 0; ep < epochs; ep++) {
        for (int s = 0; s < 4; s++) {
            ad.vars[v1].val.data[0] = X[s][0];
            ad.vars[v2].val.data[0] = X[s][1];
            ad.vars[t ].val.data[0] = Y[s];
            tl_ad_forward(&ad);
            tl_ad_backward(&ad, "Loss");
            tl_ad_sgd_step(&ad, 2.0f);
        }
    }
    /* After training, sigmoid outcomes (1,1)->~1, others ->~0. */
    int correct = 1;
    for (int s = 0; s < 4; s++) {
        ad.vars[v1].val.data[0] = X[s][0];
        ad.vars[v2].val.data[0] = X[s][1];
        tl_ad_forward(&ad);
        float out = ad.vars[o].val.data[0];
        if (Y[s] && out < 0.5f) correct = 0;
        if (!Y[s] && out >= 0.5f) correct = 0;
    }
    CHECK("AND learned (accuracy >= 3/4)", correct);
    CHECK("final loss small", ad.vars[lov].val.data[0] < 0.1f);
    tl_ad_free(&ad);
}

/* ---- Target 5: Learning engine (Section 3.3) ---- */

static void test_learn_unset_weight(void) {
    printf("Test 20. TL program with unset weight tensor learns it from data\n");
    /* A 1-layer linear regression: Y = W X + B, with W and B unset (requires_grad).
     * The data is Y = 2*X + 1. After training, W -> 2, B -> 1, loss -> 0. */
    TlAD ad; tl_ad_init(&ad);
    int wv = tl_ad_add_var(&ad, "W", 0, NULL, 1);
    int bv = tl_ad_add_var(&ad, "B", 0, NULL, 1);
    int xv = tl_ad_add_var(&ad, "X", 0, NULL, 0);
    int tv = tl_ad_add_var(&ad, "T", 0, NULL, 0);
    int yv = tl_ad_add_var(&ad, "Y", 0, NULL, 0);
    int lov = tl_ad_add_var(&ad, "Loss", 0, NULL, 0);
    CHECK("linear vars", wv==0&&bv==1&&xv==2&&tv==3&&yv==4&&lov==5);
    ad.vars[wv].val.data[0] = 0.0f;
    ad.vars[bv].val.data[0] = 0.0f;
    TlProgram p = tl_parse(
        "Y = W X + B.\n"
        "Loss = (Y - T) * (Y - T).\n");
    CHECK("linear program parses", tl_program_ok(&p));
    CHECK("linear load", tl_ad_load(&ad, &p));
    tl_program_free(&p);

    /* Training data: y = 2x + 1 */
    static const float Xd[5] = {0.0f, 1.0f, 2.0f, 3.0f, 4.0f};
    static const float Td[5] = {1.0f, 3.0f, 5.0f, 7.0f, 9.0f};
    int epochs = 2000;
    for (int ep = 0; ep < epochs; ep++) {
        for (int s = 0; s < 5; s++) {
            ad.vars[xv].val.data[0] = Xd[s];
            ad.vars[tv].val.data[0] = Td[s];
            tl_ad_forward(&ad);
            tl_ad_backward(&ad, "Loss");
            tl_ad_sgd_step(&ad, 0.01f);
        }
    }
    /* After training, W -> 2, B -> 1, loss -> 0. */
    CHECK("W learned ~2", fabsf(ad.vars[wv].val.data[0] - 2.0f) < 0.1f);
    CHECK("B learned ~1", fabsf(ad.vars[bv].val.data[0] - 1.0f) < 0.1f);
    CHECK("loss -> 0", ad.vars[lov].val.data[0] < 0.01f);
    tl_ad_free(&ad);
}

static void test_predicate_invention(void) {
    printf("Test 21. predicate invention: thresholded Tucker factors recover hidden relation\n");
    /* Build a small KB with a hidden relation: Parent(A,B), Parent(B,C), Parent(C,D).
     * Learn the Tucker decomposition (EmbR, Emb) via tl_train_program, then
     * threshold the reconstruction to recover the Boolean Parent matrix. */
    int N = 4, D = 8, R = 1;
    /* The Boolean data tensor: Parent(x,y) = 1 iff y = x+1 (a chain). */
    int sDB[3] = {R, N, N};
    TL_Tensor DB = tl_tensor_create(3, sDB);
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            int idx[3] = {0, x, y};
            tl_tensor_set(&DB, idx, (y == x + 1) ? 1.0f : 0.0f);
        }
    /* Train the Tucker decomposition. */
    int sR[3] = {R, D, D};
    int sE[2] = {N, D};
    TL_Tensor EmbR = tl_tensor_create(3, sR);
    TL_Tensor Emb = tl_tensor_create(2, sE);
    /* Random init. */
    for (size_t i = 0; i < (size_t)R*D*D; i++) EmbR.data[i] = ((float)(i % 7) - 3.0f) * 0.1f;
    for (size_t i = 0; i < (size_t)N*D; i++) Emb.data[i] = ((float)(i % 5) - 2.0f) * 0.1f;
    /* Run tl_train_program (the validated learning backend). */
    float *EmbD2[4];
    for (int x = 0; x < N; x++) EmbD2[x] = Emb.data + x * D;
    tl_train_program(EmbD2, EmbR.data, DB.data, R, N, D,
                     NULL, NULL, 0, 2000, 0.01f, 0.0f, NULL, NULL);
    /* Threshold the reconstruction. */
    TL_Tensor pred = tl_predicate_invent(&EmbR, &Emb, 0.5f);
    CHECK("predicate shape", pred.rank == 3 && pred.shape[0] == R && pred.shape[1] == N && pred.shape[2] == N);
    /* Agreement: count matching entries. */
    int agree = 0, total = N*N;
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            int idx[3] = {0, x, y};
            float want = tl_tensor_get(&DB, idx);
            float got = tl_tensor_get(&pred, idx);
            if ((want > 0.5f) == (got > 0.5f)) agree++;
        }
    CHECK("predicate agreement >= 90%", (float)agree / total >= 0.9f);
    tl_tensor_free(&pred);
    tl_tensor_free(&EmbR);
    tl_tensor_free(&Emb);
    tl_tensor_free(&DB);
}

static void test_backprop_through_structure(void) {
    printf("Test 22. backprop through structure: different examples use different equations\n");
    /* Two equations with separate LHS tensors. Each example's loss is dominated
     * by the equation whose target is active; the other equation's target is 0.
     * This exercises backprop through a multi-equation program where different
     * examples route gradients to different parameters. */
    TlAD ad; tl_ad_init(&ad);
    int w1 = tl_ad_add_var(&ad, "W1", 0, NULL, 1);
    int b1 = tl_ad_add_var(&ad, "B1", 0, NULL, 1);
    int w2 = tl_ad_add_var(&ad, "W2", 0, NULL, 1);
    int b2 = tl_ad_add_var(&ad, "B2", 0, NULL, 1);
    int xv = tl_ad_add_var(&ad, "X", 0, NULL, 0);
    int t1v = tl_ad_add_var(&ad, "T1", 0, NULL, 0);
    int t2v = tl_ad_add_var(&ad, "T2", 0, NULL, 0);
    int m1v = tl_ad_add_var(&ad, "M1", 0, NULL, 0);
    int m2v = tl_ad_add_var(&ad, "M2", 0, NULL, 0);
    int y1v = tl_ad_add_var(&ad, "Y1", 0, NULL, 0);
    int y2v = tl_ad_add_var(&ad, "Y2", 0, NULL, 0);
    int l1v = tl_ad_add_var(&ad, "Loss1", 0, NULL, 0);
    int l2v = tl_ad_add_var(&ad, "Loss2", 0, NULL, 0);
    int lov = tl_ad_add_var(&ad, "Loss", 0, NULL, 0);
    CHECK("struct vars", w1==0&&b1==1&&w2==2&&b2==3&&xv==4&&t1v==5&&t2v==6&&m1v==7&&m2v==8&&y1v==9&&y2v==10&&l1v==11&&l2v==12&&lov==13);
    ad.vars[w1].val.data[0] = 0.0f;
    ad.vars[b1].val.data[0] = 0.0f;
    ad.vars[w2].val.data[0] = 0.0f;
    ad.vars[b2].val.data[0] = 0.0f;
    /* Two equations with separate LHS, and a combined loss.
     * Each example uses a MASK (M1/M2) that routes the gradient to ONE model:
     * when M1=1/M2=0, only W1/B1 learn; when M1=0/M2=1, only W2/B2 learn.
     * This is "backprop through structure" — different examples activate
     * different equations. NOTE: flat parser has no operator precedence, so
     * MASK * (Y-T)*(Y-T) parses correctly as ((MASK*(Y-T))*(Y-T)). */
    TlProgram p = tl_parse(
        "Y1 = W1 X + B1.\n"
        "Y2 = W2 X + B2.\n"
        "Loss1 = M1 * (Y1 - T1) * (Y1 - T1).\n"
        "Loss2 = M2 * (Y2 - T2) * (Y2 - T2).\n"
        "Loss = Loss1 + Loss2.\n");
    CHECK("struct program parses", tl_program_ok(&p));
    CHECK("struct load", tl_ad_load(&ad, &p));
    tl_program_free(&p);

    /* Training data: examples 0,1 route to model A (M1=1,M2=0);
     * examples 2,3 route to model B (M1=0,M2=1).
     * Model A fits y = 2x+1; model B fits y = 3x-1. */
    static const float Xd[4] = {0.0f, 1.0f, 2.0f, 3.0f};
    static const float T1d[4] = {1.0f, 3.0f, 0.0f, 0.0f};
    static const float T2d[4] = {0.0f, 0.0f, 5.0f, 8.0f};
    static const float M1d[4] = {1.0f, 1.0f, 0.0f, 0.0f};
    static const float M2d[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    int epochs = 2000;
    for (int ep = 0; ep < epochs; ep++) {
        for (int s = 0; s < 4; s++) {
            ad.vars[xv].val.data[0] = Xd[s];
            ad.vars[t1v].val.data[0] = T1d[s];
            ad.vars[t2v].val.data[0] = T2d[s];
            ad.vars[m1v].val.data[0] = M1d[s];
            ad.vars[m2v].val.data[0] = M2d[s];
            tl_ad_forward(&ad);
            tl_ad_backward(&ad, "Loss");
            tl_ad_sgd_step(&ad, 0.01f);
        }
    }
    /* After training, W1 -> 2, B1 -> 1, W2 -> 3, B2 -> -1. */
    CHECK("struct W1 learned ~2", fabsf(ad.vars[w1].val.data[0] - 2.0f) < 0.2f);
    CHECK("struct B1 learned ~1", fabsf(ad.vars[b1].val.data[0] - 1.0f) < 0.2f);
    CHECK("struct W2 learned ~3", fabsf(ad.vars[w2].val.data[0] - 3.0f) < 0.2f);
    CHECK("struct B2 learned ~-1", fabsf(ad.vars[b2].val.data[0] + 1.0f) < 0.2f);
    CHECK("struct loss small", ad.vars[lov].val.data[0] < 0.1f);
    tl_ad_free(&ad);
}

/* ==================== Target 6: Embedding-Space Reasoning Engine ===== */

static void test_engine_whole_db(void) {
    printf("Test 23. engine: whole DB as ONE rank-3 tensor (relation-symbol axis)\n");
    enum { R = 2, N = 8, D = 128 };
    TlDB3 *db = tl_db_create(R, N, D, 42u);
    CHECK("engine create", db != NULL);
    if (!db) return;
    /* Parent chain 0->1->...->7 plus three Likes pairs */
    int pr = 0, lr = 1;
    int rel[32], sx[32], sy[32];
    int nt = 0;
    for (int i = 0; i + 1 < N; i++) { rel[nt]=pr; sx[nt]=i; sy[nt]=i+1; nt++; }
    rel[nt]=lr; sx[nt]=0; sy[nt]=3; nt++;
    rel[nt]=lr; sx[nt]=2; sy[nt]=5; nt++;
    rel[nt]=lr; sx[nt]=5; sy[nt]=1; nt++;
    tl_db_build(db, rel, sx, sy, nt);

    /* bilinear fact checks: in-facts high, non-facts low */
    float min_in = 1e9f, max_out = -1e9f;
    for (int t = 0; t < nt; t++) {
        float s = tl_db_query(db, rel[t], sx[t], sy[t]);
        if (s < min_in) min_in = s;
    }
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            int is_fact = 0;
            for (int t = 0; t < nt; t++)
                if (rel[t]==pr && sx[t]==x && sy[t]==y) is_fact = 1;
            if (!is_fact) {
                float s = tl_db_query(db, pr, x, y);
                if (s > max_out) max_out = s;
            }
        }
    CHECK("in-fact score high", min_in > 0.8f);
    CHECK("non-fact score low", max_out < 0.3f);
    CHECK("fact/non-fact separated", min_in - max_out > 0.4f);

    /* trilinear cube query agrees with the bilinear core query */
    tl_db_materialize(db);
    double max_diff = 0.0;
    for (int t = 0; t < nt; t++) {
        float qb = tl_db_query(db, rel[t], sx[t], sy[t]);
        float qc = tl_db_query_cube(db, rel[t], sx[t], sy[t]);
        double d = fabs((double)qb - (double)qc);
        if (d > max_diff) max_diff = d;
    }
    /* cross-relation leakage is O(1/sqrt(D)) by design (relation-symbol
     * embeddings are random unit vectors, sim ~ +-1/sqrt(D)); measured
     * ~0.007 at D=128 with R=2. */
    CHECK("cube query == bilinear query", max_diff < 0.05f);

    /* score_objects argmax recovers the true object for every fact */
    int ok_argmax = 1;
    for (int t = 0; t < nt; t++) {
        float sc[N];
        tl_db_score_objects(db, rel[t], sx[t], sc);
        int best = 0;
        for (int y = 1; y < N; y++) if (sc[y] > sc[best]) best = y;
        if (best != sy[t]) ok_argmax = 0;
    }
    CHECK("score_objects argmax exact", ok_argmax);
    tl_db_free(db);
}

static void test_engine_reduce_arity(void) {
    printf("Test 24. engine: n-ary fact reduced to (relation,arg,value) triples\n");
    enum { R = 3, N = 8, D = 128 };
    TlDB3 *db = tl_db_create(R, N, D, 7u);
    CHECK("engine create 24", db != NULL);
    if (!db) return;
    int gives = 0, chainr = 1;
    int args[4] = {2, 5, 0, 7};   /* Gives(2,5,0,7) — a 4-ary fact */
    int orel[8], osx[8], osy[8];
    int nt = tl_db_reduce_arity(gives, args, 4, chainr, orel, osx, osy);
    CHECK("reduce emits arity-1 triples", nt == 3);
    CHECK("reduce triple 0", orel[0]==gives  && osx[0]==2 && osy[0]==5);
    CHECK("reduce triple 1", orel[1]==chainr && osx[1]==5 && osy[1]==0);
    CHECK("reduce triple 2", orel[2]==chainr && osx[2]==0 && osy[2]==7);
    tl_db_build(db, orel, osx, osy, nt);
    /* sequential decode recovers the full tuple */
    float sc[N];
    int a1 = tl_db_decode(db, db->Core + (size_t)gives*D*D,  args[0], 0.0f, sc);
    int a2 = tl_db_decode(db, db->Core + (size_t)chainr*D*D, a1,    0.0f, sc);
    int a3 = tl_db_decode(db, db->Core + (size_t)chainr*D*D, a2,    0.0f, sc);
    CHECK("decode step 1", a1 == args[1]);
    CHECK("decode step 2", a2 == args[2]);
    CHECK("decode step 3", a3 == args[3]);
    tl_db_free(db);
}

static void test_engine_rule_chaining(void) {
    printf("Test 25. engine: embedded-rule chaining reaches Boolean-closure fixpoint\n");
    enum { N = 8, D = 128 };
    TlDB3 *db = tl_db_create(2, N, D, 11u);
    CHECK("engine create 25", db != NULL);
    if (!db) return;
    int parent = 0, anc = 1;
    int rel[8], sx[8], sy[8];
    int nt = 0;
    for (int i = 0; i + 1 < N; i++) { rel[nt]=parent; sx[nt]=i; sy[nt]=i+1; nt++; }
    tl_db_build(db, rel, sx, sy, nt);
    tl_db_copy_relation(db, parent, anc);   /* base rule: Ancestor = Parent */

    TlEmbRule rules[1] = { { anc, anc, parent, 0.0f } };
    int passes = tl_db_chain(db, rules, 1, 2, 24);
    CHECK("chain ran to fixpoint", passes >= 2);

    /* Boolean reference closure via iterated thresholded matmul */
    float P[N*N], C[N*N], Tmp[N*N];
    memset(P, 0, sizeof P); memset(C, 0, sizeof C);
    for (int i = 0; i + 1 < N; i++) P[(size_t)i*N + (i+1)] = 1.0f;
    memcpy(C, P, sizeof P);
    for (int it = 0; it < N; it++) {
        tl_matmul_bool(C, P, Tmp, N);
        int changed = 0;
        for (int i = 0; i < N*N; i++)
            if (Tmp[i] > 0.5f && C[i] < 0.5f) { C[i] = 1.0f; changed = 1; }
        if (!changed) break;
    }
    int bool_pairs = 0;
    for (int i = 0; i < N*N; i++) if (C[i] > 0.5f) bool_pairs++;

    int mismatch = 0;
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            float s = tl_db_query(db, anc, x, y);
            int emb = (s > 0.5f);
            int boo = (C[(size_t)x*N + y] > 0.5f);
            if (emb != boo) mismatch++;
        }
    CHECK("boolean closure is 28 pairs", bool_pairs == N*(N-1)/2);
    CHECK("embedded closure == boolean closure", mismatch == 0);
    tl_db_free(db);
}

static void test_engine_temperature(void) {
    printf("Test 26. engine: per-rule temperature — deductive T=0 vs analogical T>0\n");
    enum { N = 8, D = 128 };
    TlDB3 *db = tl_db_create(1, N, D, 99u);
    CHECK("engine create 26", db != NULL);
    if (!db) return;
    int rel[8], sx[8], sy[8];
    int nt = 0;
    for (int i = 0; i + 1 < N; i++) { rel[nt]=0; sx[nt]=i; sy[nt]=i+1; nt++; }
    tl_db_build(db, rel, sx, sy, nt);

    /* T=0: raw cosine sims, argmax exact for every fact */
    int ok = 1;
    float sc[N];
    for (int t = 0; t < nt; t++) {
        int b = tl_db_decode(db, db->Core, sx[t], 0.0f, sc);
        if (b != sy[t]) ok = 0;
    }
    CHECK("T=0 deductive argmax exact", ok);

    /* analogical separation: mean sim(true pairs) - mean sim(non-pairs) > 0 */
    double sum_in = 0, sum_out = 0;
    int nin = 0, nout = 0;
    for (int x = 0; x < N; x++) {
        tl_db_score_objects(db, 0, x, sc);
        for (int y = 0; y < N; y++) {
            int isf = (x + 1 < N && y == x + 1);
            if (isf) { sum_in += sc[y]; nin++; }
            else     { sum_out += sc[y]; nout++; }
        }
    }
    double sep = (sum_in / nin) - (sum_out / nout);
    CHECK("analogical separation > 0", sep > 0.0);

    /* T>0: normalized soft distribution that still ranks truth highest */
    int b = tl_db_decode(db, db->Core, 3, 0.35f, sc);
    CHECK("T>0 argmax still true", b == 4);
    double sum = 0.0;
    int bmax = 0;
    for (int y = 0; y < N; y++) {
        sum += sc[y];
        if (sc[y] > sc[bmax]) bmax = y;
    }
    CHECK("T>0 distribution normalized", fabs(sum - 1.0) < 1e-3);
    CHECK("T>0 truth carries max mass", bmax == 4);
    tl_db_free(db);
}

static void test_engine_denoise_depth(void) {
    printf("Test 27. engine: interval denoising keeps deep chaining exact\n");
    enum { N = 8, D = 128 };
    TlDB3 *db = tl_db_create(2, N, D, 123u);
    CHECK("engine create 27", db != NULL);
    if (!db) return;
    int parent = 0, anc = 1;
    int rel[8], sx[8], sy[8];
    int nt = 0;
    for (int i = 0; i + 1 < N; i++) { rel[nt]=parent; sx[nt]=i; sy[nt]=i+1; nt++; }
    tl_db_build(db, rel, sx, sy, nt);
    tl_db_copy_relation(db, parent, anc);
    TlEmbRule rules[1] = { { anc, anc, parent, 0.0f } };
    tl_db_chain(db, rules, 1, 1, 24);   /* denoise EVERY pass */

    int missing = 0, spurious = 0;
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            float s = tl_db_query(db, anc, x, y);
            if (x < y) { if (s <= 0.5f) missing++; }
            else       { if (s >  0.5f) spurious++; }
        }
    CHECK("depth-7 closure complete", missing == 0);
    CHECK("no spurious pairs", spurious == 0);
    tl_db_free(db);
}

/* ---- Target 7: AI Paradigm Implementations (Section 4) ---- */

/* Deterministic hash noise in [-0.5, 0.5] (no RNG state shared across tests). */
static float t7_hash_noise(int i) {
    float h = sinf((float)i * 12.9898f) * 43758.5453f;
    return h - floorf(h) - 0.5f;
}

static void test_mlp_two_layer(void) {
    printf("Test 28. paradigm MLP: 2-layer perceptron learns AND (paper 4.1)\n");
    /* Paper 4.1: X[l] = sig(W[l] X[l-1]). Two layers with sigmoid, trained by
     * the Target 4 autodiff engine on the AND truth table. Softmax-free. */
    enum { NH = 2 };
    TlAD ad; tl_ad_init(&ad);
    int s1[2] = {NH, 2};
    int w1  = tl_ad_add_var(&ad, "W1", 2, s1, 1);
    int b1v = tl_ad_add_var(&ad, "B1", 1, s1, 1);
    int s2[2] = {1, NH};
    int w2  = tl_ad_add_var(&ad, "W2", 2, s2, 1);
    int so[1] = {1};
    int b2v = tl_ad_add_var(&ad, "B2", 1, so, 1);
    int sx[1] = {2};
    int xv  = tl_ad_add_var(&ad, "X", 1, sx, 0);
    int tv  = tl_ad_add_var(&ad, "T", 0, NULL, 0);
    int hv  = tl_ad_add_var(&ad, "H", 1, s1, 0);
    int yv  = tl_ad_add_var(&ad, "Y", 1, so, 0);
    int lov = tl_ad_add_var(&ad, "Loss", 0, NULL, 0);
    CHECK("mlp vars", w1>=0 && b1v>=0 && w2>=0 && b2v>=0 && xv>=0 &&
          tv>=0 && hv>=0 && yv>=0 && lov>=0);
    /* Asymmetric init (breaks hidden-unit symmetry; W2 nonzero so layer-1
     * gradients flow). */
    for (int n = 0; n < NH; n++)
        for (int j = 0; j < 2; j++)
            ad.vars[w1].val.data[(size_t)n*2 + j] = (((n*2+j) % 5) - 2) * 0.5f;
    ad.vars[w2].val.data[0] =  0.5f;
    ad.vars[w2].val.data[1] = -0.5f;

    TlProgram p = tl_parse(
        "H[n] = sigmoid(W1[n,i] X[i] + B1[n]).\n"
        "Y[m] = sigmoid(W2[m,n] H[n] + B2[m]).\n"
        "Loss = (Y[0] - T) * (Y[0] - T).\n");
    CHECK("mlp program parses", tl_program_ok(&p));
    CHECK("mlp load", tl_ad_load(&ad, &p));
    tl_program_free(&p);

    static const float XD[4][2] = {{0,0},{0,1},{1,0},{1,1}};
    static const float TD[4] = {0,0,0,1};
    for (int ep = 0; ep < 1500; ep++) {
        for (int s = 0; s < 4; s++) {
            ad.vars[xv].val.data[0] = XD[s][0];
            ad.vars[xv].val.data[1] = XD[s][1];
            ad.vars[tv].val.data[0] = TD[s];
            tl_ad_forward(&ad);
            tl_ad_backward(&ad, "Loss");
            tl_ad_sgd_step(&ad, 2.0f);
        }
    }
    int correct = 1;
    for (int s = 0; s < 4; s++) {
        ad.vars[xv].val.data[0] = XD[s][0];
        ad.vars[xv].val.data[1] = XD[s][1];
        tl_ad_forward(&ad);
        float out = ad.vars[yv].val.data[0];
        if (TD[s] && out < 0.5f) correct = 0;
        if (!TD[s] && out >= 0.5f) correct = 0;
    }
    CHECK("MLP learns AND (accuracy 4/4)", correct);
    tl_ad_forward(&ad);
    ad.vars[xv].val.data[0] = 1; ad.vars[xv].val.data[1] = 1;
    ad.vars[tv].val.data[0] = 1;
    tl_ad_forward(&ad);
    CHECK("final loss small", ad.vars[lov].val.data[0] < 0.1f);
    tl_ad_free(&ad);
}

static void test_gnn_node_classification(void) {
    printf("Test 29. paradigm GNN: message passing + node classification (paper Table 1)\n");
    /* Paper Table 1: Agg[n,l,d] = Neig(n,n') Z[n',l,d]. One message-passing
     * layer aggregates neighbor features; a learned linear head classifies.
     * Two 5-node communities (cliques + self-loops, one bridge edge) with
     * community-correlated features -> separable after aggregation. */
    enum { GN = 10, GD = 2 };
    TlAD ad; tl_ad_init(&ad);
    int snn[2] = {GN, GN};
    int nv   = tl_ad_add_var(&ad, "Neig", 2, snn, 0);
    int sf[2] = {GN, GD};
    int fv   = tl_ad_add_var(&ad, "F", 2, sf, 0);
    int sw[1] = {GD};
    int wv   = tl_ad_add_var(&ad, "W", 1, sw, 1);
    int bv   = tl_ad_add_var(&ad, "B", 0, NULL, 1);
    int sa[2] = {GN, GD};
    int aggv = tl_ad_add_var(&ad, "Agg", 2, sa, 0);
    int ss[1] = {GN};
    int sv   = tl_ad_add_var(&ad, "S", 1, ss, 0);
    int pv   = tl_ad_add_var(&ad, "P", 1, ss, 0);
    int tv   = tl_ad_add_var(&ad, "T", 1, ss, 0);
    int lov  = tl_ad_add_var(&ad, "Loss", 1, ss, 0);
    CHECK("gnn vars", nv>=0 && fv>=0 && wv>=0 && bv>=0 && aggv>=0 &&
          sv>=0 && pv>=0 && tv>=0 && lov>=0);

    for (int i = 0; i < GN; i++) {
        int ci = i / 5;
        for (int j = 0; j < GN; j++) {
            int cj = j / 5;
            int edge = (ci == cj) || (i == 4 && j == 5) || (i == 5 && j == 4);
            ad.vars[nv].val.data[(size_t)i*GN + j] = edge ? 1.0f : 0.0f;
        }
        float nz = t7_hash_noise(i) * 0.3f;
        ad.vars[fv].val.data[(size_t)i*GD + 0] = (ci == 0) ? 1.0f + nz : nz;
        ad.vars[fv].val.data[(size_t)i*GD + 1] = (ci == 1) ? 1.0f + nz : nz;
        ad.vars[tv].val.data[i] = (float)ci;
    }

    TlProgram p = tl_parse(
        "Agg[n,d] = Neig[n,m] F[m,d].\n"
        "S[n] = W[d] Agg[n,d] + B.\n"
        "P[n] = sigmoid(S[n]).\n"
        "Loss[n] = (P[n] - T[n]) * (P[n] - T[n]).\n");
    CHECK("gnn program parses", tl_program_ok(&p));
    CHECK("gnn load", tl_ad_load(&ad, &p));
    tl_program_free(&p);

    for (int ep = 0; ep < 800; ep++) {
        tl_ad_forward(&ad);
        tl_ad_backward(&ad, "Loss");
        tl_ad_sgd_step(&ad, 0.5f);
    }
    tl_ad_forward(&ad);
    int correct = 0;
    for (int i = 0; i < GN; i++) {
        float pr = ad.vars[pv].val.data[i];
        int pred = pr > 0.5f;
        if (pred == (int)ad.vars[tv].val.data[i]) correct++;
    }
    CHECK("GNN node classification >= 90%", correct * 10 >= GN * 9);
    tl_ad_free(&ad);
}

static void test_attention_softmax(void) {
    printf("Test 30. paradigm attention: softmax(QK^T/sqrt(dk))V forward pass (paper Table 2)\n");
    /* Paper Table 2: Comp[p,p'] = softmax(Query[p,dk] Key[p',dk]/sqrt(Dk)),
     * Attn[p,dv] = Comp[p,p'] Val[p',dv]. Softmax decomposes into pure TL
     * equations (exp -> sum-by-contraction -> divide), closing the T7 gap
     * with no engine change: E = exp(S); Z[p] = E[p,r]; C = E / Z. */
    enum { P = 4, DK = 4, DV = 4 };
    TlAD ad; tl_ad_init(&ad);
    int sd[2] = {P, DK};
    int qv = tl_ad_add_var(&ad, "Q", 2, sd, 0);
    int kv = tl_ad_add_var(&ad, "K", 2, sd, 0);
    int sv2[2] = {P, DV};
    int vv = tl_ad_add_var(&ad, "V", 2, sv2, 0);
    int scv = tl_ad_add_var(&ad, "Sc", 2, sd, 0);
    int ev  = tl_ad_add_var(&ad, "E", 2, sd, 0);
    int cv  = tl_ad_add_var(&ad, "Cm", 2, sd, 0);
    int sz[1] = {P};
    int zv  = tl_ad_add_var(&ad, "Zp", 1, sz, 0);
    int av  = tl_ad_add_var(&ad, "Ao", 2, sv2, 0);
    CHECK("attn vars", qv>=0 && kv>=0 && vv>=0 && scv>=0 && ev>=0 &&
          cv>=0 && zv>=0 && av>=0);

    for (int i = 0; i < P; i++)
        for (int k = 0; k < DK; k++) {
            ad.vars[qv].val.data[(size_t)i*DK+k] = sinf((float)i*1.3f + (float)k*0.7f);
            ad.vars[kv].val.data[(size_t)i*DK+k] = cosf((float)i*0.9f + (float)k*1.1f);
        }
    for (int i = 0; i < P; i++)
        for (int v = 0; v < DV; v++)
            ad.vars[vv].val.data[(size_t)i*DV+v] = sinf((float)i*0.5f + (float)v*0.8f);

    TlProgram p = tl_parse(
        "Sc[p,r] = Q[p,k] K[r,k] / 2.\n"
        "E[p,r] = exp(Sc[p,r]).\n"
        "Zp[p] = E[p,r].\n"
        "Cm[p,r] = E[p,r] / Zp[p].\n"
        "Ao[p,v] = Cm[p,r] V[r,v].\n");
    CHECK("attention program parses", tl_program_ok(&p));
    CHECK("attention load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("attention forward", tl_ad_forward(&ad));

    /* Hand-computed reference: S = QK^T/2, row softmax, C.V */
    float Sref[P][P], Cref[P][P], Aref[P][DV];
    for (int i = 0; i < P; i++)
        for (int j = 0; j < P; j++) {
            float d = 0;
            for (int k = 0; k < DK; k++)
                d += ad.vars[qv].val.data[(size_t)i*DK+k] *
                     ad.vars[kv].val.data[(size_t)j*DK+k];
            Sref[i][j] = d / 2.0f;
        }
    for (int i = 0; i < P; i++) {
        float mx = Sref[i][0], sum = 0;
        for (int j = 0; j < P; j++) if (Sref[i][j] > mx) mx = Sref[i][j];
        for (int j = 0; j < P; j++) { Cref[i][j] = expf(Sref[i][j]-mx); sum += Cref[i][j]; }
        for (int j = 0; j < P; j++) Cref[i][j] /= sum;
    }
    for (int i = 0; i < P; i++)
        for (int v = 0; v < DV; v++) {
            float d = 0;
            for (int j = 0; j < P; j++)
                d += Cref[i][j] * ad.vars[vv].val.data[(size_t)j*DV+v];
            Aref[i][v] = d;
        }

    int rows_ok = 1, c_ok = 1, a_ok = 1;
    for (int i = 0; i < P; i++) {
        float sum = 0;
        for (int j = 0; j < P; j++) {
            sum += ad.vars[cv].val.data[(size_t)i*P+j];
            if (fabsf(ad.vars[cv].val.data[(size_t)i*P+j] - Cref[i][j]) > 1e-4f) c_ok = 0;
        }
        if (fabsf(sum - 1.0f) > 1e-4f) rows_ok = 0;
    }
    for (int i = 0; i < P; i++)
        for (int v = 0; v < DV; v++)
            if (fabsf(ad.vars[av].val.data[(size_t)i*DV+v] - Aref[i][v]) > 1e-4f) a_ok = 0;
    CHECK("softmax rows sum to 1", rows_ok);
    CHECK("Comp matches hand-computed softmax", c_ok);
    CHECK("Attn output matches hand-computed", a_ok);
    tl_ad_free(&ad);
}

static void test_kernel_machine(void) {
    printf("Test 31. paradigm kernel machine: polynomial kernel classification (paper 4.3)\n");
    /* Paper 4.3: Y[Q] = f(A[i] Y[i] K[Q,i] + B). Dual form with a degree-2
     * polynomial kernel K(q,i) = (x_q . x_i + c)^2 built from pure TL
     * equations; kernel logistic regression trained by the AD engine on an
     * XOR-shaped 2D dataset (not linearly separable in input space). */
    enum { M = 16 };
    TlAD ad; tl_ad_init(&ad);
    int sx[2] = {M, 2};
    int xv  = tl_ad_add_var(&ad, "X", 2, sx, 0);
    int scv = tl_ad_add_var(&ad, "Cc", 0, NULL, 0);
    int sp2[2] = {M, M};
    int p2v = tl_ad_add_var(&ad, "P2", 2, sp2, 0);
    int skv = tl_ad_add_var(&ad, "K", 2, sp2, 0);
    int sav[1] = {M};
    int av  = tl_ad_add_var(&ad, "A", 1, sav, 1);
    int bv  = tl_ad_add_var(&ad, "Bs", 0, NULL, 1);
    int ssv[1] = {M};
    int sv  = tl_ad_add_var(&ad, "S", 1, ssv, 0);
    int prv = tl_ad_add_var(&ad, "Pr", 1, ssv, 0);
    int tv  = tl_ad_add_var(&ad, "T", 1, ssv, 0);
    int lov = tl_ad_add_var(&ad, "Loss", 1, ssv, 0);
    CHECK("kernel vars", xv>=0 && scv>=0 && p2v>=0 && skv>=0 && av>=0 &&
          bv>=0 && sv>=0 && prv>=0 && tv>=0 && lov>=0);

    ad.vars[scv].val.data[0] = 1.0f;
    for (int i = 0; i < M; i++) {
        float x = ((i & 1) ? 1.0f : -1.0f) + t7_hash_noise(i * 3 + 1) * 0.5f;
        float y = ((i & 2) ? 1.0f : -1.0f) + t7_hash_noise(i * 3 + 2) * 0.5f;
        ad.vars[xv].val.data[(size_t)i*2+0] = x;
        ad.vars[xv].val.data[(size_t)i*2+1] = y;
        ad.vars[tv].val.data[i] = (x * y > 0.0f) ? 1.0f : 0.0f;
    }

    TlProgram p = tl_parse(
        "P2[q,i] = X[q,a] X[i,a] + Cc.\n"
        "K[q,i] = P2[q,i] P2[q,i].\n"
        "S[q] = A[i] K[q,i] + Bs.\n"
        "Pr[q] = sigmoid(S[q]).\n"
        "Loss[q] = (Pr[q] - T[q]) * (Pr[q] - T[q]).\n");
    CHECK("kernel program parses", tl_program_ok(&p));
    CHECK("kernel load", tl_ad_load(&ad, &p));
    tl_program_free(&p);

    for (int ep = 0; ep < 2000; ep++) {
        tl_ad_forward(&ad);
        tl_ad_backward(&ad, "Loss");
        tl_ad_sgd_step(&ad, 0.05f);
    }
    tl_ad_forward(&ad);
    int correct = 0;
    for (int i = 0; i < M; i++) {
        int pred = ad.vars[prv].val.data[i] > 0.5f;
        if (pred == (int)ad.vars[tv].val.data[i]) correct++;
    }
    CHECK("polynomial kernel classification >= 90%", correct * 100 >= M * 90);
    tl_ad_free(&ad);
}

static void test_bayes_net(void) {
    printf("Test 32. paradigm graphical model: 2-variable Bayes net query (paper 4.4)\n");
    /* Paper 4.4: factors = tensors, marginalization = projection (sum over an
     * index), pointwise product = join. Chain P1 -> B with CPT factors;
     * conditional query P(A|B=evidence) = joint-with-evidence / marginal. */
    TlAD ad; tl_ad_init(&ad);
    int s2[2] = {2, 2};
    int p1v  = tl_ad_add_var(&ad, "P1", 1, (int[1]){2}, 0);
    int cptv = tl_ad_add_var(&ad, "CPT", 2, s2, 0);
    int ebv  = tl_ad_add_var(&ad, "Eb", 1, (int[1]){2}, 0);
    int jv   = tl_ad_add_var(&ad, "J", 2, s2, 0);
    int qev  = tl_ad_add_var(&ad, "QE", 1, (int[1]){2}, 0);
    int pev  = tl_ad_add_var(&ad, "PE", 0, NULL, 0);
    int pov  = tl_ad_add_var(&ad, "Post", 1, (int[1]){2}, 0);
    CHECK("bayes vars", p1v>=0 && cptv>=0 && ebv>=0 && jv>=0 && qev>=0 &&
          pev>=0 && pov>=0);

    /* Prior P(A): [0.6, 0.4]; CPT[b][a] = P(B=b | A=a):
     * P(B=0|A=0)=0.9, P(B=0|A=1)=0.2. Evidence: B=0 observed. */
    ad.vars[p1v].val.data[0] = 0.6f;
    ad.vars[p1v].val.data[1] = 0.4f;
    ad.vars[cptv].val.data[0*2+0] = 0.9f;  /* CPT[0][0] */
    ad.vars[cptv].val.data[0*2+1] = 0.2f;  /* CPT[0][1] */
    ad.vars[cptv].val.data[1*2+0] = 0.1f;
    ad.vars[cptv].val.data[1*2+1] = 0.8f;
    ad.vars[ebv].val.data[0] = 1.0f;
    ad.vars[ebv].val.data[1] = 0.0f;

    TlProgram p = tl_parse(
        "J[a,b] = P1[a] CPT[b,a].\n"
        "QE[a] = J[a,b] Eb[b].\n"
        "PE = QE[a].\n"
        "Post[a] = QE[a] / PE.\n");
    CHECK("bayes program parses", tl_program_ok(&p));
    CHECK("bayes load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("bayes forward", tl_ad_forward(&ad));

    /* Hand computation: P(a=0,b=0)=0.54, P(a=1,b=0)=0.08, PE=0.62,
     * Post = [0.54/0.62, 0.08/0.62] = [0.870968..., 0.129032...]. */
    float pe = ad.vars[pev].val.data[0];
    float post0 = ad.vars[pov].val.data[0];
    float post1 = ad.vars[pov].val.data[1];
    CHECK("evidence marginal PE = 0.62", fabsf(pe - 0.62f) < 1e-5f);
    CHECK("P(A=0|B=0) matches hand value", fabsf(post0 - 0.54f/0.62f) < 1e-3f);
    CHECK("P(A=1|B=0) matches hand value", fabsf(post1 - 0.08f/0.62f) < 1e-3f);
    CHECK("posterior normalized", fabsf(post0 + post1 - 1.0f) < 1e-5f);
    tl_ad_free(&ad);
}

/* ---- Target 8 validation: alternate projections (max=/avg=) + AD guard ----
 * Prior to Aug 23, 2026 these were PARSE-ONLY: max=/avg= were lexed but never
 * constructed by the parser, and slices/virtual indices/concat silently
 * evaluated to nothing in the AD engine (LHS stayed zeroed, no error). */

static void test_proj_max_forward(void) {
    puts("Test 33. projection max=: Y[j] = max over i of W[i,j]");
    TlAD ad;
    tl_ad_init(&ad);
    int sw[2] = {3, 2};
    int sy[1] = {2};
    int wv = tl_ad_add_var(&ad, "W", 2, sw, 0);
    int yv = tl_ad_add_var(&ad, "Y", 1, sy, 0);
    CHECK("projmax vars", wv >= 0 && yv >= 0);
    float wd[6] = {1, 9, 3, 7, 2, 8};
    memcpy(ad.vars[wv].val.data, wd, sizeof(wd));
    TlProgram p = tl_parse("Y[j] = max= W[i,j].");
    CHECK("projmax program parses", tl_program_ok(&p));
    CHECK("projmax AST is PROJ(which=max)",
          p.n_stmts == 1 && p.stmts[0].kind == TL_STMT_EQUATION &&
          p.stmts[0].rhs && p.stmts[0].rhs->kind == 4 &&
          p.stmts[0].rhs->u.unu.which == 0);
    CHECK("projmax load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("projmax forward", tl_ad_forward(&ad));
    CHECK("max col0 = 3", fabsf(ad.vars[yv].val.data[0] - 3.0f) < 1e-6f);
    CHECK("max col1 = 9", fabsf(ad.vars[yv].val.data[1] - 9.0f) < 1e-6f);
    tl_ad_free(&ad);
}

static void test_proj_avg_backward(void) {
    puts("Test 34. projection avg=: forward values + analytic backward gradient");
    TlAD ad;
    tl_ad_init(&ad);
    int sw[2] = {3, 2};
    int sy[1] = {2};
    int wv = tl_ad_add_var(&ad, "W", 2, sw, 1);
    int yv = tl_ad_add_var(&ad, "Y", 1, sy, 0);
    int lv = tl_ad_add_var(&ad, "Loss", 0, NULL, 0);
    CHECK("projavg vars", wv >= 0 && yv >= 0 && lv >= 0);
    float wd[6] = {1, 9, 3, 7, 2, 8};
    memcpy(ad.vars[wv].val.data, wd, sizeof(wd));
    /* Single-line program: statements are DOT-separated, newlines optional. */
    TlProgram p = tl_parse("Y[j] = avg= W[i,j]. Loss = (Y[0] - 5) * (Y[0] - 5).");
    CHECK("projavg program parses", tl_program_ok(&p));
    CHECK("projavg load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("projavg forward", tl_ad_forward(&ad));
    /* Y[0] = (1+3+2)/3 = 2 ; Loss = (2-5)^2 = 9 */
    CHECK("avg col0 = 2", fabsf(ad.vars[yv].val.data[0] - 2.0f) < 1e-6f);
    CHECK("avg loss = 9", fabsf(ad.vars[lv].val.data[0] - 9.0f) < 1e-5f);
    CHECK("projavg backward", tl_ad_backward(&ad, "Loss"));
    /* dL/dY0 = 2*(2-5) = -6 ; dL/dW[i,0] = -6/3 = -2 each ; col1 grads = 0 */
    CHECK("dL/dW[0,0] = -2", fabsf(ad.vars[wv].grad.data[0] + 2.0f) < 1e-5f);
    CHECK("dL/dW[1,0] = -2", fabsf(ad.vars[wv].grad.data[2] + 2.0f) < 1e-5f);
    CHECK("dL/dW[2,0] = -2", fabsf(ad.vars[wv].grad.data[4] + 2.0f) < 1e-5f);
    CHECK("col1 grads are zero",
          fabsf(ad.vars[wv].grad.data[1]) < 1e-6f &&
          fabsf(ad.vars[wv].grad.data[3]) < 1e-6f &&
          fabsf(ad.vars[wv].grad.data[5]) < 1e-6f);
    tl_ad_free(&ad);
}

static void test_proj_max_backward(void) {
    puts("Test 35. projection max= backward routes gradient to the argmax element");
    TlAD ad;
    tl_ad_init(&ad);
    int sw[2] = {3, 2};
    int sy[1] = {2};
    int wv = tl_ad_add_var(&ad, "W", 2, sw, 1);
    int yv = tl_ad_add_var(&ad, "Y", 1, sy, 0);
    int lv = tl_ad_add_var(&ad, "Loss", 0, NULL, 0);
    CHECK("projmaxbwd vars", wv >= 0 && yv >= 0 && lv >= 0);
    float wd[6] = {1, 9, 3, 7, 2, 8};
    memcpy(ad.vars[wv].val.data, wd, sizeof(wd));
    TlProgram p = tl_parse("Y[j] = max= W[i,j]. Loss = (Y[0] - 5) * (Y[0] - 5).");
    CHECK("projmaxbwd program parses", tl_program_ok(&p));
    CHECK("projmaxbwd load", tl_ad_load(&ad, &p));
    tl_program_free(&p);
    CHECK("projmaxbwd forward", tl_ad_forward(&ad));
    CHECK("projmaxbwd backward", tl_ad_backward(&ad, "Loss"));
    /* argmax of col0 is row 1 (value 3): dL/dW[1,0] = 2*(3-5) = -4;
     * every other W entry gets zero gradient. */
    CHECK("dL/dW[argmax] = -4", fabsf(ad.vars[wv].grad.data[2] + 4.0f) < 1e-5f);
    CHECK("non-argmax rows get zero grad",
          fabsf(ad.vars[wv].grad.data[0]) < 1e-6f &&
          fabsf(ad.vars[wv].grad.data[4]) < 1e-6f);
    CHECK("other columns get zero grad",
          fabsf(ad.vars[wv].grad.data[1]) < 1e-6f &&
          fabsf(ad.vars[wv].grad.data[3]) < 1e-6f &&
          fabsf(ad.vars[wv].grad.data[5]) < 1e-6f);
    tl_ad_free(&ad);
}

static void test_ad_guard_rejects_unsupported(void) {
    puts("Test 36. AD capability guard rejects unsupported constructs loudly");
    /* slice in an equation */
    {
        TlAD ad; tl_ad_init(&ad);
        int sx[1] = {8};
        tl_ad_add_var(&ad, "X", 1, sx, 0);
        tl_ad_add_var(&ad, "Z", 1, sx, 0);
        TlProgram p = tl_parse("Z = X[2:4].");
        CHECK("guard slice parses", tl_program_ok(&p));
        CHECK("guard rejects slice", !tl_ad_load(&ad, &p) && !ad.ok &&
              strstr(ad.err, "slice") != NULL);
        tl_program_free(&p);
        tl_ad_free(&ad);
    }
    /* virtual index in an equation */
    {
        TlAD ad; tl_ad_init(&ad);
        int s2[2] = {4, 4};
        tl_ad_add_var(&ad, "A", 2, s2, 0);
        int s1[1] = {4};
        tl_ad_add_var(&ad, "S", 1, s1, 0);
        TlProgram p = tl_parse("S[i] = A[i,*t].");
        CHECK("guard virtual parses", tl_program_ok(&p));
        CHECK("guard rejects virtual index", !tl_ad_load(&ad, &p) && !ad.ok &&
              strstr(ad.err, "virtual") != NULL);
        tl_program_free(&p);
        tl_ad_free(&ad);
    }
    /* concat in an equation */
    {
        TlAD ad; tl_ad_init(&ad);
        int s1[1] = {4};
        tl_ad_add_var(&ad, "X", 1, s1, 0);
        tl_ad_add_var(&ad, "Yy", 1, s1, 0);
        tl_ad_add_var(&ad, "Z", 1, s1, 0);
        TlProgram p = tl_parse("Z = concat(X, Yy).");
        CHECK("guard concat parses", tl_program_ok(&p));
        CHECK("guard rejects concat", !tl_ad_load(&ad, &p) && !ad.ok &&
              strstr(ad.err, "concat") != NULL);
        tl_program_free(&p);
        tl_ad_free(&ad);
    }
    /* max= nested inside another expression (only whole-RHS is supported) */
    {
        TlAD ad; tl_ad_init(&ad);
        int sw[2] = {3, 2};
        tl_ad_add_var(&ad, "W", 2, sw, 0);
        int s1[1] = {2};
        tl_ad_add_var(&ad, "Z", 1, s1, 0);
        TlProgram p = tl_parse("Z[j] = sigmoid(max= W[i,j]).");
        CHECK("guard nested proj parses", tl_program_ok(&p));
        CHECK("guard rejects nested max=", !tl_ad_load(&ad, &p) && !ad.ok &&
              strstr(ad.err, "entire RHS") != NULL);
        tl_program_free(&p);
        tl_ad_free(&ad);
    }
}

/* ---- Target 8: sparse join path (paper §6 minimal form) ----
 * A relation is a sorted set of (subject, object) tuples; the join iterates
 * over TUPLES and never materializes a dense N×N buffer. Acceptance:
 * N=256 chain A^2 without dense allocation, dense-equivalence, and full
 * transitive closure via repeated squaring (32640 pairs, O(tuples) memory). */

static void test_sparse_join_chain256(void) {
    puts("Test 37. sparse join path: N=256 chain A^2 without dense N*N");
    const int N = 256;
    TlSparseRel P, A2;
    tl_sp_init(&P); tl_sp_init(&A2);
    int ok = 1;
    for (int i = 0; i + 1 < N; i++)
        if (tl_sp_add(&P, (uint32_t)i, (uint32_t)(i + 1)) != 1) ok = 0;
    CHECK("chain built (255 facts)", ok && P.n == 255);
    CHECK("dedup insert returns 0", tl_sp_add(&P, 5, 6) == 0 && P.n == 255);
    CHECK("membership hit", tl_sp_has(&P, 0, 1) && tl_sp_has(&P, 254, 255));
    CHECK("membership miss", !tl_sp_has(&P, 1, 0) && !tl_sp_has(&P, 0, 5));
    size_t n2 = tl_sp_join(&P, &P, &A2);
    CHECK("A^2 count = 254", n2 == 254 && A2.n == 254);
    CHECK("A^2 spot checks",
          tl_sp_has(&A2, 0, 2) && tl_sp_has(&A2, 100, 102) &&
          tl_sp_has(&A2, 253, 255));
    CHECK("A^2 no over-reach",
          !tl_sp_has(&A2, 0, 3) && !tl_sp_has(&A2, 3, 0) &&
          !tl_sp_has(&A2, 0, 1));
    /* storage stays O(#tuples): capacity is power-of-two growth from 16,
     * never an N*N buffer (dense would need 256*256 = 65536 floats). */
    CHECK("sparse storage O(tuples)", P.cap <= 512 && A2.cap <= 512);
    tl_sp_free(&P); tl_sp_free(&A2);
}

static void test_sparse_matches_dense(void) {
    puts("Test 38. sparse join == dense tl_matmul_bool (N=8 chain)");
    const int N = 8;
    TlSparseRel P, S;
    tl_sp_init(&P); tl_sp_init(&S);
    for (int i = 0; i + 1 < N; i++)
        tl_sp_add(&P, (uint32_t)i, (uint32_t)(i + 1));
    tl_sp_join(&P, &P, &S);
    float *Ad = (float*)calloc((size_t)N * N, sizeof(float));
    float *Cd = (float*)calloc((size_t)N * N, sizeof(float));
    for (size_t t = 0; t < P.n; t++)
        Ad[(size_t)P.s[t] * N + P.o[t]] = 1.0f;
    tl_matmul_bool(Ad, Ad, Cd, N);
    int mismatch = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if ((Cd[(size_t)i*N + j] > 0.5f) != (tl_sp_has(&S, (uint32_t)i,
                                                           (uint32_t)j) != 0))
                mismatch++;
    CHECK("sparse join matches dense matmul on all 64 cells", mismatch == 0);
    free(Ad); free(Cd);
    tl_sp_free(&P); tl_sp_free(&S);
}

static void test_sparse_closure_squaring(void) {
    puts("Test 39. sparse transitive closure via repeated squaring (N=256)");
    const int N = 256;
    TlSparseRel P, Ck, Tmp;
    tl_sp_init(&P); tl_sp_init(&Ck); tl_sp_init(&Tmp);
    for (int i = 0; i + 1 < N; i++)
        tl_sp_add(&P, (uint32_t)i, (uint32_t)(i + 1));
    /* Ck = P; then square until the closure stops growing: log2(255) ~ 8
     * joins reach every pair (i,j), i<j — 256*255/2 = 32640 tuples. */
    for (size_t t = 0; t < P.n; t++)
        tl_sp_add(&Ck, P.s[t], P.o[t]);
    size_t prev = 0;
    int iters = 0;
    while (Ck.n != prev && iters < 16) {
        prev = Ck.n;
        tl_sp_join(&Ck, &Ck, &Tmp);
        /* union Tmp into Ck */
        for (size_t t = 0; t < Tmp.n; t++)
            tl_sp_add(&Ck, Tmp.s[t], Tmp.o[t]);
        tl_sp_free(&Tmp); tl_sp_init(&Tmp);
        iters++;
    }
    CHECK("closure complete: 32640 pairs", Ck.n == (size_t)N * (N - 1) / 2);
    CHECK("closure directionality",
          tl_sp_has(&Ck, 0, 255) && !tl_sp_has(&Ck, 255, 0));
    CHECK("closure converged by squaring", iters <= 9);
    CHECK("closure storage O(tuples)", Ck.cap <= 2 * Ck.n + 64);
    tl_sp_free(&P); tl_sp_free(&Ck); tl_sp_free(&Tmp);
}

/* ---- Target 8: Exp 12 KB (N=32/R=3) scale cross-checks ----
 * The Exp 12 KB (built in src/tensor_logic_scale_eval.c): N=32 entities on
 * ONE shared axis, R=3 relations — Parent chain i->i+1 (31 facts), Likes
 * i -> 24+(i%8) and 24+((i+1)%8) for i=0..15 (32 facts), Knows i->16+i
 * (16 facts); 79 facts / 3073 non-facts. These tests close the pending
 * Target 2 / Target 6 acceptance criteria: language-level forward chaining
 * must reproduce the exact tl_compose results (A^2, A^3, K o P), and the
 * TlDB3 engine's embedded-rule chaining must reach the same Boolean-closure
 * fixpoint at scale. */

static void facts_to_matrix(const TlFact *const *facts, size_t n,
                            float *M, int Ndim) {
    memset(M, 0, (size_t)Ndim * Ndim * sizeof(float));
    for (size_t i = 0; i < n; i++)
        if (facts[i]->n_args == 2 && facts[i]->args[0][0] == 'E' &&
            facts[i]->args[1][0] == 'E')
            M[(size_t)atoi(facts[i]->args[0] + 1) * Ndim +
              atoi(facts[i]->args[1] + 1)] = 1.0f;
}

static void test_kb_exp12_scale(void) {
    puts("Test 40. forward chaining on the Exp 12 KB (N=32/R=3) matches tl_compose");
    const int N = 32;
    static char prog[16384];
    size_t off = 0;
    /* r0 Parent: chain 0->1->...->31 (31 facts) */
    for (int i = 0; i + 1 < N; i++)
        off += (size_t)snprintf(prog + off, sizeof prog - off,
                                "Parent(E%d, E%d).\n", i, i + 1);
    /* r2 Knows: i -> 16+i (16 facts) */
    for (int i = 0; i < 16; i++)
        off += (size_t)snprintf(prog + off, sizeof prog - off,
                                "Knows(E%d, E%d).\n", i, i + 16);
    /* r1 Likes: chain A (0..15) -> two targets each (32 facts) */
    for (int i = 0; i < 16; i++)
        off += (size_t)snprintf(prog + off, sizeof prog - off,
                                "Likes(E%d, E%d). Likes(E%d, E%d).\n",
                                i, 24 + (i % 8), i, 24 + ((i + 1) % 8));
    /* rules: Ancestor transitive closure + Reach = Knows o Parent join */
    snprintf(prog + off, sizeof prog - off,
             "Ancestor(x, y) <- Parent(x, y).\n"
             "Ancestor(x, z) <- Ancestor(x, y), Ancestor(y, z).\n"
             "Reach(x, z) <- Knows(x, y), Parent(y, z).\n");
    TlProgram p = tl_parse(prog);
    CHECK("exp12 program parses", tl_program_ok(&p));
    TlKB kb;
    tl_kb_init(&kb);
    tl_kb_load(&kb, &p);
    CHECK("exp12 load ok", kb.ok);
    int passes = tl_kb_forward(&kb);
    CHECK("exp12 forward terminates", passes >= 0);

    size_t n;
    const TlFact **res = tl_kb_match(&kb, "Ancestor", NULL, 0, &n);
    CHECK("full Ancestor closure 496 (= 32*31/2)", n == (size_t)N * (N - 1) / 2);

    float Anc[N * N];
    facts_to_matrix(res, n, Anc, N);
    free((void*)res);

    /* A^2 (Parent o Parent): exactly the 30 pairs (x, x+2) */
    int d2 = 0, d3 = 0;
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            if (Anc[(size_t)x * N + y] > 0.5f && y - x == 2) d2++;
            if (Anc[(size_t)x * N + y] > 0.5f && y - x == 3) d3++;
        }
    CHECK("A^2 pairs = 30", d2 == 30);
    CHECK("A^3 pairs = 29", d3 == 29);
    /* Directionality spot checks: forward hops present, NO reverse leak
     * (E0->E3 is a genuine distance-3 ancestor pair in the full closure). */
    CHECK("A^2 spot checks",
          Anc[0 * N + 2] > 0.5f && Anc[29 * N + 31] > 0.5f &&
          !(Anc[3 * N + 0] > 0.5f));

    /* Reference closure: iterated tl_matmul_bool over the Parent chain */
    float P[N * N], Cref[N * N], Tmp[N * N];
    memset(P, 0, sizeof P);
    for (int i = 0; i + 1 < N; i++) P[(size_t)i * N + (i + 1)] = 1.0f;
    memcpy(Cref, P, sizeof P);
    for (int it = 0; it < N; it++) {
        tl_matmul_bool(Cref, P, Tmp, N);
        int changed = 0;
        for (int c = 0; c < N * N; c++)
            if (Tmp[c] > 0.5f && Cref[c] < 0.5f) { Cref[c] = 1.0f; changed = 1; }
        if (!changed) break;
    }
    int ref_pairs = 0;
    for (int c = 0; c < N * N; c++) if (Cref[c] > 0.5f) ref_pairs++;
    CHECK("reference closure 496", ref_pairs == N * (N - 1) / 2);
    int mismatch = 0;
    for (int c = 0; c < N * N; c++)
        if ((Anc[c] > 0.5f) != (Cref[c] > 0.5f)) mismatch++;
    CHECK("language closure == matmul_bool closure (all 1024 cells)",
          mismatch == 0);

    /* K o P (two-core Datalog join): Reach = {(x, x+17) : x = 0..14} */
    res = tl_kb_match(&kb, "Reach", NULL, 0, &n);
    CHECK("Reach (K o P) has 15 facts", n == 15);
    int kp_ok = (n == 15);
    for (int x = 0; kp_ok && x <= 14; x++) {
        char a[16], b[16];
        snprintf(a, sizeof a, "E%d", x);
        snprintf(b, sizeof b, "E%d", x + 17);
        if (!fact_has(res, n, a, b)) kp_ok = 0;
    }
    CHECK("Reach pairs are exactly (x, x+17)", kp_ok);
    free((void*)res);

    /* Deduplication: re-running forward chaining adds nothing */
    int passes2 = tl_kb_forward(&kb);
    CHECK("second exp12 forward is no-op", passes2 == 0);
    tl_kb_free(&kb);
    tl_program_free(&p);
}

/* Engine scaling envelope (Target 8 finding, Aug 23, 2026):
 * Embedded-rule chaining over RANDOM-UNIT-embedding cores has a
 * superposition noise floor ~ sqrt(M/D) (M = core entries). Below
 * M/D ~ 0.2 chaining is avalanche-free; near M ~ D false admissions
 * compound multiplicatively (one spurious pair o Parent spawns its
 * whole descendant chain). Measured: N=32/D=128 catastrophic,
 * N=32/D=256 ~300 spurious, N=16/D=512 and N=32/D=1024 ZERO spurious
 * with <=1-2 residual score-dip misses (a stored unit outer product
 * can be masked to just under the 0.5 bar by subject-row/object-column
 * interference at high density). Exactness at full scale is the job of
 * the SPARSE tuple path (paper §6; Tests 37-39, exact at N=256) and
 * language-level forward chaining (Test 40, exact at N=32). */

static void test_engine_exp12_scale(void) {
    puts("Test 41. engine scale envelope: Exp 12-shape storage + chaining");
    /* Part A: full Exp 12 KB shape (N=32/R=3 + anc) at D=256 — storage
     * fidelity of the whole-DB rank-3 embedding. */
    enum { N = 32, D = 256 };
    TlDB3 *db = tl_db_create(4, N, D, 777u);   /* parent, likes, knows, anc */
    CHECK("engine create 41", db != NULL);
    if (!db) return;
    int rel[79], sx[79], sy[79];
    int nt = 0;
    for (int i = 0; i + 1 < N; i++) {           /* Parent chain: 31 */
        rel[nt] = 0; sx[nt] = i; sy[nt] = i + 1; nt++;
    }
    for (int i = 0; i < 16; i++) {              /* Likes: 32 */
        rel[nt] = 1; sx[nt] = i; sy[nt] = 24 + (i % 8); nt++;
        rel[nt] = 1; sx[nt] = i; sy[nt] = 24 + ((i + 1) % 8); nt++;
    }
    for (int i = 0; i < 16; i++) {              /* Knows: 16 */
        rel[nt] = 2; sx[nt] = i; sy[nt] = i + 16; nt++;
    }
    CHECK("exp12 KB built with 79 tuples", nt == 79);
    tl_db_build(db, rel, sx, sy, nt);
    int base_ok = 1;
    for (int t = 0; t < nt; t++)
        if (tl_db_query(db, rel[t], sx[t], sy[t]) <= 0.5f) base_ok = 0;
    CHECK("all 79 stored facts score > 0.5", base_ok);
    CHECK("reverse non-facts stay low",
          tl_db_query(db, 0, 1, 0) < 0.5f && tl_db_query(db, 2, 17, 1) < 0.5f);
    tl_db_free(db);

    /* Part B: chaining envelope at N=16/D=512 (M/D ~ 0.18 at full
     * closure): embedded-rule chaining must converge AVALANCHE-FREE —
     * zero spurious pairs vs the Boolean closure, >= 99% coverage. */
    enum { N2 = 16, D2 = 512 };
    TlDB3 *db2 = tl_db_create(2, N2, D2, 777u);   /* parent, anc */
    CHECK("engine create 41b", db2 != NULL);
    if (!db2) return;
    int rel2[16], sx2[16], sy2[16];
    int nt2 = 0;
    for (int i = 0; i + 1 < N2; i++) {
        rel2[nt2] = 0; sx2[nt2] = i; sy2[nt2] = i + 1; nt2++;
    }
    tl_db_build(db2, rel2, sx2, sy2, nt2);
    tl_db_copy_relation(db2, 0, 1);             /* base rule: Anc = Parent */
    TlEmbRule rules[1] = { { 1, 1, 0, 0.0f } };
    int passes = tl_db_chain(db2, rules, 1, 1, 32);  /* denoise every pass */
    CHECK("chain ran to fixpoint", passes >= 2);

    /* Boolean reference closure of the 16-chain */
    float P[N2 * N2], C[N2 * N2], Tmp[N2 * N2];
    memset(P, 0, sizeof P);
    for (int i = 0; i + 1 < N2; i++) P[(size_t)i * N2 + (i + 1)] = 1.0f;
    memcpy(C, P, sizeof P);
    for (int it = 0; it < N2; it++) {
        tl_matmul_bool(C, P, Tmp, N2);
        int changed = 0;
        for (int c = 0; c < N2 * N2; c++)
            if (Tmp[c] > 0.5f && C[c] < 0.5f) { C[c] = 1.0f; changed = 1; }
        if (!changed) break;
    }
    int bool_pairs = 0;
    for (int c = 0; c < N2 * N2; c++) if (C[c] > 0.5f) bool_pairs++;
    int missing = 0, spurious = 0;
    for (int x = 0; x < N2; x++)
        for (int y = 0; y < N2; y++) {
            int emb = (tl_db_query(db2, 1, x, y) > 0.5f);
            int boo = (C[(size_t)x * N2 + y] > 0.5f);
            if (boo && !emb) missing++;
            if (emb && !boo) spurious++;
        }
    CHECK("boolean closure is 120 pairs", bool_pairs == N2 * (N2 - 1) / 2);
    CHECK("chaining is avalanche-free (zero spurious pairs)", spurious == 0);
    CHECK("closure coverage >= 99% (<= 1 score-dip miss)", missing <= 1);
    tl_db_free(db2);
}

/* ---- TruthEngine Phase B1: explicit negation (strong negation) ---- */

static void test_explicit_negation(void) {
    printf("Test 42: explicit negation — parse\n");
    {
        TlProgram p = tl_parse("!Parent(Alice, Bob).");
        CHECK("neg fact ok", tl_program_ok(&p) && p.n_stmts == 1);
        CHECK("neg fact flag", p.n_stmts == 1 && p.stmts[0].neg == 1);
        tl_program_free(&p);
    }
    {
        TlProgram p = tl_parse("Q(x) <- !P(x).");
        CHECK("neg body ok", tl_program_ok(&p) && p.n_stmts == 1);
        CHECK("neg body literal flag", p.n_stmts == 1 &&
              p.stmts[0].n_body == 1 && p.stmts[0].body[0].neg == 1);
        CHECK("neg body head positive", p.n_stmts == 1 && p.stmts[0].neg == 0);
        tl_program_free(&p);
    }
    {
        TlProgram p = tl_parse("!Q(x) <- P(x).");
        CHECK("neg head ok", tl_program_ok(&p) && p.n_stmts == 1);
        CHECK("neg head flag", p.n_stmts == 1 && p.stmts[0].neg == 1);
        CHECK("neg head body positive", p.n_stmts == 1 &&
              p.stmts[0].n_body == 1 && p.stmts[0].body[0].neg == 0);
        tl_program_free(&p);
    }

    printf("Test 43: explicit negation — KB store + match\n");
    {
        TlProgram p = tl_parse("Parent(Alice, Bob). !Parent(Alice, Bob). "
                               "!Parent(Alice, Bob). Parent(Bob, Charlie).");
        TlKB kb; tl_kb_init(&kb); tl_kb_load(&kb, &p);
        CHECK("neg kb ok", kb.ok);
        size_t npos = 0, nneg = 0;
        const TlFact **fp = tl_kb_match(&kb, "Parent", NULL, 0, &npos);
        const TlFact **fn = tl_kb_match_neg(&kb, "Parent", NULL, 0, 1, &nneg);
        CHECK("positive match excludes negated", npos == 2);
        CHECK("negated match dedup", nneg == 1);
        free(fp); free(fn);
        tl_kb_free(&kb); tl_program_free(&p);
    }

    printf("Test 44: explicit negation — forward chaining (negated head)\n");
    {
        TlProgram p = tl_parse("P(a). P(b). !Q(x) <- P(x). R(x) <- !Q(x).");
        TlKB kb; tl_kb_init(&kb); tl_kb_load(&kb, &p);
        int passes = tl_kb_forward(&kb);
        CHECK("neg forward ok", kb.ok && passes >= 0);
        size_t nq = 0, nr = 0, nqp = 0;
        const TlFact **fq = tl_kb_match_neg(&kb, "Q", NULL, 0, 1, &nq);
        const TlFact **fr = tl_kb_match(&kb, "R", NULL, 0, &nr);
        const TlFact **fqp = tl_kb_match_neg(&kb, "Q", NULL, 0, 0, &nqp);
        CHECK("negated head derives 2", nq == 2);
        CHECK("negated body join derives 2", nr == 2);
        CHECK("no positive Q derived", nqp == 0);
        free(fq); free(fr); free(fqp);
        tl_kb_free(&kb); tl_program_free(&p);
    }

    printf("Test 45: explicit negation — contradiction primitive\n");
    {
        TlProgram p = tl_parse("K(Alice, Bob). !K(Alice, Bob). "
                               "K(Bob, Charlie). !K(Dana, Eve).");
        TlKB kb; tl_kb_init(&kb); tl_kb_load(&kb, &p);
        TlContradiction cons[8];
        size_t ncon = tl_kb_contradictions(&kb, cons, 8);
        CHECK("one contradiction found", ncon == 1);
        CHECK("contradiction rel", ncon == 1 && strcmp(cons[0].rel, "K") == 0);
        CHECK("contradiction args", ncon == 1 && cons[0].n_args == 2 &&
              strcmp(cons[0].args[0], "Alice") == 0 &&
              strcmp(cons[0].args[1], "Bob") == 0);
        tl_kb_free(&kb); tl_program_free(&p);
    }
    {
        TlProgram p = tl_parse("K(Alice, Bob). K(Bob, Charlie).");
        TlKB kb; tl_kb_init(&kb); tl_kb_load(&kb, &p);
        size_t ncon = tl_kb_contradictions(&kb, NULL, 8);
        CHECK("clean corpus zero contradictions", ncon == 0);
        tl_kb_free(&kb); tl_program_free(&p);
    }

    printf("Test 46: explicit negation — backward chaining\n");
    {
        TlProgram p = tl_parse("P(a). P(b). !Q(x) <- P(x).");
        TlKB kb; tl_kb_init(&kb); tl_kb_load(&kb, &p);
        /* Negated query over the negated rule head. */
        TlQueryResult r = tl_kb_query_neg(&kb, "Q", NULL, 1, 1);
        CHECK("neg backward ok", r.ok);
        CHECK("neg backward 2 answers", r.ok && r.n_answers == 2);
        tl_query_result_free(&r);
        /* Positive query must NOT see the negated rule. */
        TlQueryResult rp = tl_kb_query(&kb, "Q", NULL, 1);
        CHECK("positive query sees no negated", rp.ok && rp.n_answers == 0);
        tl_query_result_free(&rp);
        /* Negated ground query true; positive ground query false. */
        const char *pat1[1] = {"a"};
        CHECK("neg ground true", tl_kb_query_bool_neg(&kb, "Q", pat1, 1, 1) == 1);
        CHECK("pos ground false", tl_kb_query_bool(&kb, "Q", pat1, 1) == 0);
        tl_kb_free(&kb); tl_program_free(&p);
    }
}

int main(void) {
    printf("=== Tensor Logic Language Tests (Targets 1-7) ===\n\n");
    test_tokenizer();
    test_fact();
    test_rule();
    test_equation_bracket();
    test_query();
    test_program();
    test_errors();
    test_file_io();
    test_text_bool();
    test_kb_forward_ancestor();
    test_kb_cyclic_terminates();
    test_kb_scale_chain();
    test_backward_ancestor();
    test_backward_no_match();
    test_backward_agrees_forward();
    test_ad_elementwise_deriv();
    test_ad_matmul_deriv();
    test_ad_tucker_gradient();
    test_ad_perceptron_and();
    test_learn_unset_weight();
    test_predicate_invention();
    test_backprop_through_structure();
    test_engine_whole_db();
    test_engine_reduce_arity();
    test_engine_rule_chaining();
    test_engine_temperature();
    test_engine_denoise_depth();
    test_mlp_two_layer();
    test_gnn_node_classification();
    test_attention_softmax();
    test_kernel_machine();
    test_bayes_net();
    puts("");
    puts("--- Target 8 validation: projections + AD guard ---");
    test_proj_max_forward();
    test_proj_avg_backward();
    test_proj_max_backward();
    test_ad_guard_rejects_unsupported();
    puts("");
    puts("--- Target 8: sparse join path (paper §6 minimal form) ---");
    test_sparse_join_chain256();
    test_sparse_matches_dense();
    test_sparse_closure_squaring();
    puts("");
    puts("--- Target 8: Exp 12 KB (N=32/R=3) scale cross-checks ---");
    test_kb_exp12_scale();
    test_engine_exp12_scale();
    puts("");
    puts("--- TruthEngine Phase B1: explicit negation (strong negation) ---");
    test_explicit_negation();
    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
