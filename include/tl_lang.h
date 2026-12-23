/*
 * tl_lang.h — Tensor Logic Language (Domingos, arXiv:2510.12269, Section 3.1)
 *
 * Date: 2026-12-04
 * Created: 2026-12-04
 * Revised: 2026-12-04
 *
 * Single-header C/C++ library implementing the TL language layer on top of
 * the validated math engine include/tensor_logic.h. This is Target 1
 * (TL Language Core: Parser + AST) + Target 4 (TL Autodiff Engine) of the
 * TL Parser Program (evals/current/TL_Parser_Program.md).
 *
 * The language is a sequence of statements:
 *   program   := (equation | fact | rule | query | assignment)*
 *   equation  := tensor '=' expr '.'
 *   fact      := relation '(' args ')' '.'
 *   rule      := relation '(' vars ')' '<-' body '.'      (Datalog)
 *   query     := tensor '?'
 *   expr      := term (('+'|'-'|'*'|'/') term)*
 *   term      := tensor | number | function '(' expr ')' | '(' expr ')'
 *   tensor    := name '[' indexlist ']' | name '(' arglist ')' (parentheses = Boolean)
 *
 * Syntactic sugar (all parsed into the AST):
 *   - multiple terms in one equation (products = einsum joins)
 *   - normalization via softmax / step / sigmoid / relu / tanh / exp / ln
 *   - alternate projections max= and avg=
 *   - slices  X[4:8]
 *   - index functions  X[i,t+1]
 *   - virtual indices X[i,*t]
 *   - procedural attachment (registered C functions)
 *
 * File I/O (Section 3.1):
 *   file <path> = T   -> write tensor to file
 *   T = file <path>   -> read file into tensor
 *   T = text <path>   -> read text file into position x word Boolean matrix
 *
 * Uses #define TL_LANG_IMPLEMENTATION pattern. Include tensor_logic.h for
 * the TL_Tensor math primitives (declarations only, no implementation).
 *
 * C/C++ compatible. C11 / C++17 clean with -Wall -Wextra.
 */

#ifndef TL_LANG_H
#define TL_LANG_H

#include <stddef.h>

#include "tensor_logic.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 * Tokens
 * ======================================================================== */

typedef enum {
    TL_TOK_EOF = 0,
    TL_TOK_IDENT,        /* identifier or arbitrary constant name */
    TL_TOK_NUMBER,       /* integer or float literal */
    TL_TOK_STRING,       /* "file path" literal */
    TL_TOK_ASSIGN,       /* = */
    TL_TOK_RULE,         /* <-  */
    TL_TOK_LPAREN,
    TL_TOK_RPAREN,
    TL_TOK_LBRACK,
    TL_TOK_RBRACK,
    TL_TOK_COMMA,
    TL_TOK_DOT,
    TL_TOK_QUESTION,     /* ? */
    TL_TOK_COLON,        /* : used in slices */
    TL_TOK_PLUS,
    TL_TOK_MINUS,
    TL_TOK_STAR,         /* multiply and virtual-index marker */
    TL_TOK_SLASH,
    TL_TOK_CARET,
    TL_TOK_BANG,         /* negation ! */
    TL_TOK_MAX_EQ,       /* max= */
    TL_TOK_AVG_EQ        /* avg= */
} TlTokenKind;

typedef struct {
    TlTokenKind kind;
    const char *text;    /* pointer into source (not NUL-terminated) */
    size_t      len;
    size_t      line;    /* 1-based */
    size_t      col;     /* 1-based */
} TlToken;

/* Tokenize the given source string. On success returns the token count
 * (>=0) and fills *out_tokens with a malloc'd array (caller frees with
 * free()). On a lexical error returns -1 and stores the message into the
 * caller-provided err buffer (err_cap bytes). */
int tl_lex(const char *src, TlToken **out_tokens, int *out_count,
           char *err, size_t err_cap);

/* ========================================================================
 * AST
 * ======================================================================== */

/* String interning arena (owns all symbol strings for a parsed program) */
typedef struct {
    char **data;
    size_t n, cap;
} TlStrArena;

const char *tl_str_arena_intern(TlStrArena *a, const char *s, size_t len);

/* Argument of a Boolean literal: a variable or a constant symbol. */
typedef struct {
    int       is_var;    /* 1 = variable, 0 = constant symbol */
    const char *name;    /* symbol name (interned) */
} TlArg;

/* An index expression inside brackets: X[i], X[i,t+1], X[4:8], X[i,*t]. */
typedef struct TlIdx TlIdx;
struct TlIdx {
    int          op;        /* 0=none, '+', '-', '*', '/' */
    int          is_const;  /* constant index value */
    int          cval;
    int          is_var;    /* variable index */
    const char * vname;
    int          is_virtual;/* *vname  (virtual index) */
    int          is_slice;  /* lo:hi slice */
    TlIdx      * lo, * hi;  /* slice bounds (NULL = open) */
    TlIdx      * l, * r;    /* binop operands */
};

/* A Boolean literal r(a1,...,an) used in rule bodies. neg=1 marks an
 * explicitly negated literal (!r(...)): it matches only explicitly
 * negated facts (strong negation — NOT negation-as-failure). */
typedef struct {
    const char *name;
    TlArg      *args;
    size_t      n_args;
    int         neg;
} TlLit;

typedef struct TlExpr TlExpr;
struct TlExpr {
    int          kind;   /* TL_EXPR_REF, TL_EXPR_NUM, TL_EXPR_BIN, TL_EXPR_FUNC,
                            TL_EXPR_PROJ */
    union {
        struct {
            const char *name;
            TlIdx      *idx;
            size_t      n_idx;   /* bracket indices */
            const TlArg *args;   /* paren Boolean args (NULL if bracket form) */
            size_t      n_args;
        } ref;
        double        num;
        struct {      /* binary operation: kind=TL_EXPR_BIN */
            TlExpr *l, *r;
            int      op;   /* '+', '-', '*', '/' */
        } bin;
        struct {      /* function call or procedural attachment */
            const char *name;
            TlExpr *arg;      /* single-arg function (step, sigmoid, ...) */
        } call;
        struct {      /* projection (max=, avg=) or unary */
            TlExpr *child;
            int     which;    /* TL_EXPR_PROJ_MAX / TL_EXPR_PROJ_AVG */
        } unu;
        /* multiple-arg function wrapper (concatenation, multi-index funcs) */
        struct {
            TlExpr   *args;
            size_t    n_args;
            const char *fn;
        } multi;
    } u;
};

/* Statement kinds */
typedef enum {
    TL_STMT_FACT,       /* r(a,b). */
    TL_STMT_RULE,       /* r(x,y) <- body. */
    TL_STMT_EQUATION,   /* lhs = rhs. */
    TL_STMT_QUERY,      /* r(args)?  or  Y? */
    TL_STMT_READ,       /* T = file "path".  or T = text "path". */
    TL_STMT_WRITE       /* file "path" = T. */
} TlStmtKind;

typedef enum {
    TL_READ_TENSOR,     /* T = file "path" */
    TL_READ_TEXT        /* T = text "path" */
} TlReadKind;

typedef struct {
    TlStmtKind  kind;
    /* FACT / RULE / QUERY: the predicate + head args */
    const char *name;
    TlArg      *args;
    size_t      n_args;
    /* RULE: body literals */
    TlLit      *body;
    size_t      n_body;
    /* EQUATION: lhs tensor + index list */
    const char *lhs_name;
    TlIdx      *lhs_idx;
    size_t      n_lhs_idx;
    TlExpr     *rhs;
    /* READ / WRITE: file type + path */
    TlReadKind  read_kind;
    char       *path;       /* malloc'd copy */
    /* FACT / RULE / QUERY: 1 = explicitly negated (!r(...)) */
    int         neg;
} TlStmt;

typedef struct {
    TlStmt    *stmts;
    size_t     n_stmts, cap;
    TlStrArena strs;         /* interned symbols */
    int        ok;           /* 1 if parse succeeded */
    char       err[256];     /* error message if !ok */
    size_t     err_line, err_col;
} TlProgram;

/* ========================================================================
 * Parser API
 * ======================================================================== */

/* Parse a full program. May be called with a single statement too.
 * Returns a program; check tl_program_ok() before using statements. */
TlProgram tl_parse(const char *src);

void tl_program_free(TlProgram *prog);

int  tl_program_ok(const TlProgram *prog);
const char *tl_program_error(const TlProgram *prog);
size_t tl_program_error_line(const TlProgram *prog);
size_t tl_program_error_col(const TlProgram *prog);

/* Helpers for inspecting parsed statements */
void  tl_stmt_free(TlStmt *s);          /* frees interned 'path' if any */
void  tl_expr_free(TlExpr *e);          /* recursive free */
void  tl_idx_free(TlIdx *x);            /* recursive free */

/* ============================================================================
 * File I/O and text -> Boolean matrix (Section 3.1)
 * ========================================================================== */

/* Read an entire text file into a malloc'd string. Returns NULL on error.
 * Caller frees. */
char *tl_file_read_all(const char *path);

/* Write a tensor to a simple text format:
 *   line 1: rank
 *   line 2..rank+1: dims
 *   then space-separated element values, row-major.
 * Returns 1 on success, 0 on failure. */
int tl_tensor_write_file(const char *path, const TL_Tensor *t);

/* Read a tensor from a file written by tl_tensor_write_file. Allocates
 * the tensor; caller frees with tl_tensor_free. Returns 1 on success. */
int tl_tensor_read_file(const char *path, TL_Tensor *out);

/* Text file -> Boolean matrix, with the coordinate semantic of the paper:
 * "Alice loves Bob" -> M(0,Alice), M(1,loves), M(2,Bob).
 * The position index is the token position; the word index is a global
 * word dictionary (col 0 = first unique word ("Alice"), col 1 = first
 * occurrence of "loves", etc.). Returns a dense matrix via TL_Tensor
 * of shape (n_tokens, n_unique_words), filled with 0/1. */
int tl_text_to_bool_tensor(const char *path, TL_Tensor *out);

/* ========================================================================
 * Knowledge base + forward chaining (Target 2, Section 3.2)
 * ======================================================================== */

/* A concrete fact tuple. Arg symbols are interned into the owning KB.
 * neg=1 marks an explicitly negated fact (!r(a,b).) — strong negation:
 * it is TRUE only because it was asserted/derived, never by default.
 * P and !P may coexist in the KB; that coexistence is the contradiction
 * signal reported by tl_kb_contradictions(). */
typedef struct {
    const char **args;     /* n_args constant symbols */
    size_t       n_args;
    int          derived;  /* 1 = added by a rule, 0 = base fact */
    int          neg;      /* 1 = explicitly negated fact */
} TlFact;

/* All facts of one relation symbol. */
typedef struct {
    const char *name;       /* relation symbol (interned) */
    TlFact     *facts;
    size_t      n_facts, cap_facts;
} TlRelation;

/* An owned copy of a parsed Datalog rule (names interned into the KB).
 * neg=1: the head is explicitly negated (!r(...) <- body.) — derivations
 * are stored as negated facts. */
typedef struct {
    const char *name;        /* head relation (interned) */
    TlArg      *args;        /* head arguments (interpreter convention) */
    size_t      n_args;
    TlLit      *body;        /* body literals */
    size_t      n_body;
    int         neg;         /* 1 = negated head */
} TlRule;

/* A knowledge base holding base facts and rules, with a forward-chaining
 * interpreter (paper Section 3.2). Identifier convention: names that start
 * with an uppercase letter are CONSTANTS; everything else is a VARIABLE. */
typedef struct {
    TlStrArena  strs;         /* owns all KB strings */
    TlRelation *rels;
    size_t      n_rels, cap_rels;
    TlRule     *rules;        /* owned rule copies */
    size_t      n_rules, cap_rules;
    size_t      max_iter;     /* forward-chaining pass cap; 0 = unlimited */
    int         ok;           /* state flag */
    char        err[256];
} TlKB;

/* Initialize a fresh KB (zeroed, ok=1). */
void tl_kb_init(TlKB *kb);

/* Load base facts and Datalog rules from a parsed program. Equations
 * (TL_STMT_EQUATION), queries (TL_STMT_QUERY) and file I/O statements are
 * ignored here; queries are handled by Target 3. Sets kb->ok=0 and
 * kb->err on a load error. */
void tl_kb_load(TlKB *kb, const TlProgram *prog);

/* Free everything owned by the KB. */
void tl_kb_free(TlKB *kb);

/* Run forward chaining until fixpoint (a pass adds no new facts). Returns
 * the number of passes executed, or -1 on error (kb->ok=0, kb->err set).
 * Cyclic-but-safe rules terminate because candidate facts are deduplicated. */
int tl_kb_forward(TlKB *kb);

/* Match facts of relation 'rel' against a pattern of length n_args. Each
 * non-NULL pattern entry must equal the fact's argument at that position;
 * NULL entries are wildcards. With pattern == NULL every fact of the
 * relation matches (n_args is ignored). Returns a malloc'd array of
 * pointers to the matched facts with *out_n set to the count; the returned
 * array must be freed with free(). Facts remain owned by the KB. Returns
 * NULL (and *out_n = 0) if the relation does not exist. */
const TlFact **tl_kb_match(const TlKB *kb, const char *rel,
                           const char *const *pattern, size_t n_args,
                           size_t *out_n);

/* Like tl_kb_match, but selects positive (want_neg=0) or explicitly
 * negated (want_neg=1) facts. tl_kb_match is exactly match_neg with
 * want_neg=0 (backward-compatible: it never returns negated facts). */
const TlFact **tl_kb_match_neg(const TlKB *kb, const char *rel,
                               const char *const *pattern, size_t n_args,
                               int want_neg, size_t *out_n);

/* ========================================================================
 * Backward chaining (Target 3, Section 3.2)
 * ======================================================================== */

/* A single answer to a backward-chaining query: the full argument tuple. */
typedef struct {
    const char **args;   /* n_args values (constants + bound variables) */
    size_t       n_args;
} TlAnswer;

/* Result of a backward-chaining query. */
typedef struct {
    TlAnswer *answers;
    size_t    n_answers, cap_answers;
    int       ok;        /* 1 if the query evaluated without error */
    char      err[256];
} TlQueryResult;

/* Backward-chaining query (paper Section 3.2): query-driven recursive
 * evaluation with tabling (memoized subqueries) so recursive rules
 * terminate. pattern[i] == NULL means an unbound variable (we want its
 * value); non-NULL means a constant to match. Returns a TlQueryResult with
 * one TlAnswer per satisfying assignment; each answer's args[] holds the
 * full argument tuple (constants and bound variable values). The result is
 * computed from the KB's facts and rules directly (no need to run
 * tl_kb_forward first). */
TlQueryResult tl_kb_query(TlKB *kb, const char *rel,
                          const char *const *pattern, size_t n_args);

/* Free a query result. */
void tl_query_result_free(TlQueryResult *res);

/* Like tl_kb_query, but over explicitly NEGATED facts/rules (want_neg=1)
 * or positive ones (want_neg=0). tl_kb_query is query_neg with want_neg=0. */
TlQueryResult tl_kb_query_neg(TlKB *kb, const char *rel,
                              const char *const *pattern, size_t n_args,
                              int want_neg);

/* Convenience: returns 1 if the query has at least one answer (True),
 * 0 otherwise (False or error). */
int tl_kb_query_bool(TlKB *kb, const char *rel,
                     const char *const *pattern, size_t n_args);

/* Convenience over explicitly negated facts/rules (want_neg=1) or
 * positive ones (want_neg=0). */
int tl_kb_query_bool_neg(TlKB *kb, const char *rel,
                         const char *const *pattern, size_t n_args,
                         int want_neg);

/* Explicit-negation contradiction scan: reports every (P, !P) coexistence —
 * the same relation and argument tuple present both positively and as an
 * explicitly negated fact. This coexistence is the Contrary Facts /
 * Falsehood signal the truth engine consumes. out[i].rel and out[i].args
 * point into the KB (valid while the KB lives); args points at the
 * NEGATED fact's argument array. Returns the total number of
 * contradictions (may exceed cap; only cap are written). */
typedef struct {
    const char     *rel;      /* relation symbol (interned in the KB) */
    const char *const *args;  /* KB-owned argument array of the negated fact */
    size_t          n_args;
} TlContradiction;

size_t tl_kb_contradictions(const TlKB *kb, TlContradiction *out, size_t cap);

/* ========================================================================
 * Autodiff engine (Target 4, Section 3.3)
 * ======================================================================== */

/* A named tensor variable in the TL autodiff engine. */
typedef struct {
    char       *name;           /* owned copy */
    TL_Tensor   val;            /* current value */
    TL_Tensor   grad;           /* accumulated gradient (same shape as val) */
    int         requires_grad;  /* 1 = updated by the SGD step */
    int         derived;        /* 1 = computed by an equation (not user data) */
} TlADVar;

/* Reverse-mode autodiff engine over parsed TL equations (Section 3.3):
 *   - "the gradient of a tensor logic program is also a tensor logic program";
 *   - forward executes each equation in order (products are einsum joins,
 *     indices not on the LHS are summed);
 *   - backward propagates gradients from a loss tensor through the equations
 *     in reverse order, accumulating into each variable's grad;
 *   - univariate nonlinearities (step/sigmoid/relu/tanh/exp/ln) have analytic
 *     derivatives; softmax is not yet supported in the AD engine;
 *   - tl_ad_sgd_step is the SGD optimizer as a registered procedural
 *     attachment (paper Section 3.1 allows procedural attachment).
 *
 * Usage:
 *   TlAD ad; tl_ad_init(&ad);
 *   tl_ad_add_var(&ad, "W", 1, shape, 1);   // requires_grad = 1
 *   tl_ad_add_var(&ad, "X", 2, shape, 0);   // data tensor
 *   TlProgram p = tl_parse("Y[i] = W[j] X[i,j] + B.");
 *   tl_ad_load(&ad, &p);
 *   tl_ad_forward(&ad);
 *   tl_ad_backward(&ad, "Loss");
 *   tl_ad_sgd_step(&ad, 0.1f);
 *   tl_ad_free(&ad);
 */
typedef struct {
    TlADVar    *vars;
    size_t      n_vars, cap_vars;
    TlStmt     *eqs;            /* owned copies of TL_STMT_EQUATION statements */
    size_t      n_eqs, cap_eqs;
    int         ok;             /* state flag */
    char        err[256];
} TlAD;

void tl_ad_init(TlAD *ad);
void tl_ad_free(TlAD *ad);

/* Add a variable with the given shape. rank may be 0 (scalar, shape may be
 * NULL). requires_grad=1 means the SGD step updates it. Returns the variable
 * index, or -1 on error (duplicate name, out of memory). */
int tl_ad_add_var(TlAD *ad, const char *name, int rank, const int *shape,
                  int requires_grad);

/* Find a variable by name. Returns the index or -1. */
int tl_ad_find_var(const TlAD *ad, const char *name);

/* Add one parsed equation (deep-copied; the program may be freed after).
 * Returns 1 on success. */
int tl_ad_add_equation(TlAD *ad, const TlStmt *eq);

/* Load all TL_STMT_EQUATION statements from a parsed program. Returns 1 on
 * success. */
int tl_ad_load(TlAD *ad, const TlProgram *prog);

/* Execute all equations in order. Returns 1 on success. */
int tl_ad_forward(TlAD *ad);

/* Reverse-mode backward from the named loss tensor. The loss gradient is
 * seeded with 1s (for a scalar loss this is dL/dLoss = 1). Accumulates into
 * every variable's grad. Returns 1 on success. */
int tl_ad_backward(TlAD *ad, const char *loss_name);

/* SGD step (procedural-attachment optimizer): var -= lr * grad for every
 * variable with requires_grad. */
void tl_ad_sgd_step(TlAD *ad, float lr);

/* Zero all gradients. */
void tl_ad_zero_grad(TlAD *ad);

/* ========================================================================
 * Learning engine (Target 5, Section 3.3)
 * ======================================================================== */

/* Returns a Boolean tensor of shape (R, N, N) — the invented predicate.
 * Caller frees with tl_tensor_free. */
TL_Tensor tl_predicate_invent(const TL_Tensor *EmbR, const TL_Tensor *Emb,
                              float thresh);

#ifdef __cplusplus
}
#endif

/* ========================================================================
 * Implementation (define TL_LANG_IMPLEMENTATION in exactly one .c file)
 * ======================================================================== */
#ifdef TL_LANG_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <float.h>

/* ========================================================================
 * String arena
 * ======================================================================== */

const char *tl_str_arena_intern(TlStrArena *a, const char *s, size_t len) {
    if (a->n + 1 > a->cap) {
        a->cap = a->cap ? a->cap * 2 : 64;
        a->data = (char**)realloc(a->data, a->cap * sizeof(char*));
    }
    char *cpy = (char*)malloc(len + 1);
    memcpy(cpy, s, len);
    cpy[len] = '\0';
    a->data[a->n++] = cpy;
    return cpy;
}

/* ========================================================================
 * Tokenizer
 * ======================================================================== */

typedef struct {
    const char *src;
    size_t      pos;
    size_t      line, col;
    char        err[256];
    int         err_set;
} Lexer;

static void lex_err(Lexer *lx, const char *msg) {
    if (!lx->err_set) {
        snprintf(lx->err, sizeof(lx->err), "line %zu col %zu: %s", lx->line, lx->col, msg);
        lx->err_set = 1;
    }
}

static void lex_skip_ws(Lexer *lx) {
    while (lx->src[lx->pos]) {
        char c = lx->src[lx->pos];
        if (c == '\n') { lx->line++; lx->col = 1; lx->pos++; continue; }
        if (c == ' ' || c == '\t' || c == '\r') { lx->pos++; lx->col++; continue; }
        if (c == '#') { /* comment to end of line */
            while (lx->src[lx->pos] && lx->src[lx->pos] != '\n') lx->pos++;
            continue;
        }
        break;
    }
}

static int lex_next(Lexer *lx, TlToken *t) {
    lex_skip_ws(lx);
    if (lx->err_set) return -1;
    if (!lx->src[lx->pos]) {
        t->kind = TL_TOK_EOF;
        t->text = lx->src + lx->pos;
        t->len = 0;
        t->line = lx->line; t->col = lx->col;
        return 0;
    }
    t->text = lx->src + lx->pos;
    t->len = 1;
    t->line = lx->line; t->col = lx->col;
    char c = lx->src[lx->pos];

    /* String literal "..." */
    if (c == '"') {
        size_t start = lx->pos + 1;
        lx->pos++; lx->col++;
        while (lx->src[lx->pos] && lx->src[lx->pos] != '"') {
            if (lx->src[lx->pos] == '\n') { lx->line++; lx->col = 1; }
            else lx->col++;
            lx->pos++;
        }
        if (!lx->src[lx->pos]) { lex_err(lx, "unterminated string"); return -1; }
        t->text = lx->src + start;
        t->len = lx->pos - start;
        t->kind = TL_TOK_STRING;
        lx->pos++; lx->col++; /* skip closing " */
        return 0;
    }

    /* Number. A '.' is consumed only when FOLLOWED by a digit, so a trailing
     * dot ("... / 2.") terminates the number and remains a DOT statement
     * terminator instead of being swallowed into the literal. */
    if (isdigit(c) || (c == '.' && isdigit(lx->src[lx->pos + 1]))) {
        while (isdigit(lx->src[lx->pos]) ||
               (lx->src[lx->pos] == '.' && isdigit(lx->src[lx->pos + 1]))) {
            lx->pos++; lx->col++;
        }
        t->len = (lx->src + lx->pos) - t->text;
        t->kind = TL_TOK_NUMBER;
        return 0;
    }

    /* Identifier or keyword */
    if (isalpha(c) || c == '_') {
        while (isalnum(lx->src[lx->pos]) || lx->src[lx->pos] == '_') {
            lx->pos++; lx->col++;
        }
        t->len = (lx->src + lx->pos) - t->text;
        /* Check for multi-character tokens */
        if (t->len == 3 && memcmp(t->text, "max", 3) == 0) {
            if (lx->src[lx->pos] == '=') { lx->pos++; lx->col++; t->kind = TL_TOK_MAX_EQ; return 0; }
        }
        if (t->len == 3 && memcmp(t->text, "avg", 3) == 0) {
            if (lx->src[lx->pos] == '=') { lx->pos++; lx->col++; t->kind = TL_TOK_AVG_EQ; return 0; }
        }
        t->kind = TL_TOK_IDENT;
        return 0;
    }

    /* Multi-character operators */
    if (c == '<' && lx->src[lx->pos + 1] == '-') {
        t->kind = TL_TOK_RULE;
        t->len = 2;
        lx->pos += 2; lx->col += 2;
        return 0;
    }

    /* Single-character tokens */
    lx->pos++; lx->col++;
    switch (c) {
        case '=': t->kind = TL_TOK_ASSIGN; break;
        case '(': t->kind = TL_TOK_LPAREN; break;
        case ')': t->kind = TL_TOK_RPAREN; break;
        case '[': t->kind = TL_TOK_LBRACK; break;
        case ']': t->kind = TL_TOK_RBRACK; break;
        case ',': t->kind = TL_TOK_COMMA; break;
        case '.': t->kind = TL_TOK_DOT; break;
        case '?': t->kind = TL_TOK_QUESTION; break;
        case ':': t->kind = TL_TOK_COLON; break;
        case '+': t->kind = TL_TOK_PLUS; break;
        case '-': t->kind = TL_TOK_MINUS; break;
        case '*': t->kind = TL_TOK_STAR; break;
        case '/': t->kind = TL_TOK_SLASH; break;
        case '^': t->kind = TL_TOK_CARET; break;
        case '!': t->kind = TL_TOK_BANG; break;
        default:
            lex_err(lx, "unexpected character");
            return -1;
    }
    return 0;
}

int tl_lex(const char *src, TlToken **out_tokens, int *out_count,
           char *err, size_t err_cap) {
    Lexer lx;
    lx.src = src;
    lx.pos = 0;
    lx.line = 1; lx.col = 1;
    lx.err[0] = '\0';
    lx.err_set = 0;

    size_t cap = 64, n = 0;
    TlToken *toks = (TlToken*)malloc(cap * sizeof(TlToken));
    TlToken t;
    while (1) {
        if (lex_next(&lx, &t) < 0) {
            if (lx.err_set)
                snprintf(err, err_cap, "%s", lx.err);
            free(toks);
            *out_tokens = NULL;
            *out_count = 0;
            return -1;
        }
        if (n >= cap) {
            cap *= 2;
            toks = (TlToken*)realloc(toks, cap * sizeof(TlToken));
        }
        toks[n++] = t;
        if (t.kind == TL_TOK_EOF) break;
    }
    *out_tokens = toks;
    *out_count = (int)n;
    return 0;
}

/* ========================================================================
 * Parser
 * ======================================================================== */

typedef struct {
    TlToken    *toks;
    int         n_toks;
    int         pos;        /* current token index */
    TlProgram  *prog;
    TlStrArena *strs;
} Parser;

static TlToken peek(Parser *p) { return p->toks[p->pos]; }
static void advance(Parser *p) { if (p->pos < p->n_toks) p->pos++; }
static int match(Parser *p, TlTokenKind k) {
    if (peek(p).kind == k) { advance(p); return 1; }
    return 0;
}
static int expect(Parser *p, TlTokenKind k, const char *msg) {
    if (peek(p).kind == k) { advance(p); return 1; }
    snprintf(p->prog->err, sizeof(p->prog->err), "line %zu col %zu: expected %s",
             peek(p).line, peek(p).col, msg);
    p->prog->ok = 0;
    return 0;
}

static TlArg parse_arg(Parser *p) {
    TlArg a;
    a.name = NULL;
    a.is_var = 0;
    if (peek(p).kind == TL_TOK_IDENT) {
        a.name = tl_str_arena_intern(p->strs, peek(p).text, peek(p).len);
        a.is_var = 1; /* all identifiers are vars by default; constants are marked by the caller */
        advance(p);
    }
    return a;
}

/* Parse a comma-separated list of args until a closing token. */
static int parse_arg_list(Parser *p, TlArg **out, size_t *n_out, TlTokenKind close) {
    size_t cap = 8, n = 0;
    TlArg *args = (TlArg*)malloc(cap * sizeof(TlArg));
    if (match(p, close)) { *out = args; *n_out = 0; return 1; }
    do {
        if (n >= cap) { cap *= 2; args = (TlArg*)realloc(args, cap * sizeof(TlArg)); }
        args[n++] = parse_arg(p);
        if (peek(p).kind == TL_TOK_COMMA) advance(p);
        else break;
    } while (peek(p).kind != close && peek(p).kind != TL_TOK_EOF);
    if (!expect(p, close, "')' or ']'")) { free(args); return 0; }
    *out = args; *n_out = n;
    return 1;
}

/* ========================================================================
 * Index expression parsing (recursive)
 * ======================================================================== */

static TlIdx *parse_idx(Parser *p);

TlIdx *tl_idx_alloc(void) {
    TlIdx *x = (TlIdx*)calloc(1, sizeof(TlIdx));
    return x;
}

static TlIdx *parse_idx_atom(Parser *p) {
    TlIdx *x = tl_idx_alloc();
    if (peek(p).kind == TL_TOK_NUMBER) {
        x->is_const = 1;
        x->cval = (int)strtod(peek(p).text, NULL);
        if (x->cval < 0) x->cval = 0;
        advance(p);
    } else if (peek(p).kind == TL_TOK_STAR) {
        /* virtual index: *varname */
        advance(p);
        x->is_virtual = 1;
        if (peek(p).kind == TL_TOK_IDENT) {
            x->vname = tl_str_arena_intern(p->prog ? &p->prog->strs : p->strs, peek(p).text, peek(p).len);
            x->is_var = 1;
            advance(p);
        }
    } else if (peek(p).kind == TL_TOK_IDENT) {
        x->is_var = 1;
        x->vname = tl_str_arena_intern(p->strs, peek(p).text, peek(p).len);
        advance(p);
    } else if (match(p, TL_TOK_LPAREN)) {
        TlIdx *inner = parse_idx(p);
        expect(p, TL_TOK_RPAREN, "')'");
        tl_idx_free(x);
        return inner;
    } else {
        /* error; return a dummy */
        x->is_const = 1;
        x->cval = 0;
    }
    return x;
}

static TlIdx *parse_idx(Parser *p) {
    TlIdx *l = parse_idx_atom(p);
    /* Check for binary op */
    int op = 0;
    if (peek(p).kind == TL_TOK_PLUS) op = '+';
    else if (peek(p).kind == TL_TOK_MINUS) op = '-';
    else if (peek(p).kind == TL_TOK_STAR) op = '*';
    else if (peek(p).kind == TL_TOK_SLASH) op = '/';
    if (op) {
        advance(p);
        TlIdx *r = parse_idx_atom(p);
        TlIdx *bin = tl_idx_alloc();
        bin->op = op;
        bin->l = l;
        bin->r = r;
        return bin;
    }
    /* Check for slice */
    if (peek(p).kind == TL_TOK_COLON) {
        advance(p);
        TlIdx *hi = NULL;
        if (peek(p).kind != TL_TOK_RBRACK && peek(p).kind != TL_TOK_COMMA)
            hi = parse_idx_atom(p);
        TlIdx *s = tl_idx_alloc();
        s->is_slice = 1;
        s->lo = l;
        s->hi = hi;
        return s;
    }
    return l;
}

/* ========================================================================
 * Expression parsing
 * ======================================================================== */

static TlExpr *parse_expr(Parser *p);

TlExpr *tl_expr_alloc(void) {
    return (TlExpr*)calloc(1, sizeof(TlExpr));
}

static TlExpr *parse_term(Parser *p) {
    TlExpr *e = tl_expr_alloc();
    TlToken tok = peek(p);
    if (tok.kind == TL_TOK_NUMBER) {
        e->kind = 1; /* TL_EXPR_NUM */
        e->u.num = strtod(tok.text, NULL);
        advance(p);
    } else if (tok.kind == TL_TOK_IDENT) {
        const char *name = tl_str_arena_intern(p->strs, tok.text, tok.len);
        advance(p);
        if (peek(p).kind == TL_TOK_LPAREN) {
            /* Function call or Boolean literal -- check if it's a known function */
            const char *fns[] = {"step", "sigmoid", "relu", "tanh", "softmax", "exp", "ln", "concat", "file", "text"};
            int is_fn = 0;
            for (size_t i = 0; i < sizeof(fns)/sizeof(fns[0]); i++) {
                if (strcmp(name, fns[i]) == 0) { is_fn = 1; break; }
            }
            if (is_fn) {
                advance(p); /* skip ( */
                if (strcmp(name, "concat") == 0) {
                    /* concat arg1, arg2, ... */
                    size_t cap = 8, n = 0;
                    TlExpr *args = (TlExpr*)malloc(cap * sizeof(TlExpr));
                    do {
                        if (n >= cap) { cap *= 2; args = (TlExpr*)realloc(args, cap * sizeof(TlExpr)); }
                        args[n++] = *parse_expr(p);
                        if (peek(p).kind == TL_TOK_COMMA) advance(p);
                        else break;
                    } while (peek(p).kind != TL_TOK_RPAREN && peek(p).kind != TL_TOK_EOF);
                    expect(p, TL_TOK_RPAREN, "')'");
                    e->kind = 5; /* TL_EXPR_MULTI */
                    e->u.multi.fn = "concat";
                    e->u.multi.args = args;
                    e->u.multi.n_args = n;
                } else {
                    e->kind = 3; /* TL_EXPR_FUNC */
                    e->u.call.name = name;
                    e->u.call.arg = parse_expr(p);
                    expect(p, TL_TOK_RPAREN, "')'");
                }
            } else {
                /* Boolean literal or bracketed expression */
                /* It's a bracketed expression - but for now, treat as a Boolean literal in parens */
                size_t cap = 8, n = 0;
                TlArg *args = (TlArg*)malloc(cap * sizeof(TlArg));
                if (peek(p).kind != TL_TOK_RPAREN) {
                    do {
                        if (n >= cap) { cap *= 2; args = (TlArg*)realloc(args, cap * sizeof(TlArg)); }
                        args[n] = parse_arg(p);
                        n++;
                        if (peek(p).kind == TL_TOK_COMMA) advance(p);
                        else break;
                    } while (peek(p).kind != TL_TOK_RPAREN && peek(p).kind != TL_TOK_EOF);
                }
                expect(p, TL_TOK_RPAREN, "')'");
                e->kind = 0; /* TL_EXPR_REF */
                e->u.ref.name = name;
                e->u.ref.args = args;
                e->u.ref.n_args = n;
                e->u.ref.idx = NULL;
                e->u.ref.n_idx = 0;
            }
        } else if (peek(p).kind == TL_TOK_LBRACK) {
            /* Tensor reference with indices */
            advance(p); /* skip [ */
            size_t cap = 8, n = 0;
            TlIdx *idx = NULL;
            if (peek(p).kind != TL_TOK_RBRACK) {
                do {
                    if (n >= cap) { cap *= 2; }
                    TlIdx *xi = parse_idx(p);
                    if (n == 0) {
                        idx = xi;
                    } else {
                        /* append to linked list - for simplicity, realloc flat array */
                        TlIdx *prev = idx;
                        while (prev->r) prev = prev->r;
                        prev->r = xi;
                    }
                    n++;
                    if (peek(p).kind == TL_TOK_COMMA) advance(p);
                    else break;
                } while (peek(p).kind != TL_TOK_RBRACK && peek(p).kind != TL_TOK_EOF);
            }
            expect(p, TL_TOK_RBRACK, "']'");
            e->kind = 0; /* TL_EXPR_REF */
            e->u.ref.name = name;
            e->u.ref.idx = idx;
            e->u.ref.n_idx = n;
            e->u.ref.args = NULL;
            e->u.ref.n_args = 0;
        } else {
            /* Plain identifier (tensor name without indices) */
            e->kind = 0; /* TL_EXPR_REF */
            e->u.ref.name = name;
            e->u.ref.idx = NULL;
            e->u.ref.n_idx = 0;
            e->u.ref.args = NULL;
            e->u.ref.n_args = 0;
        }
    } else if (match(p, TL_TOK_LPAREN)) {
        e->kind = 1; /* TL_EXPR_NUM placeholder - overwrite after parsing inner */
        TlExpr *inner = parse_expr(p);
        expect(p, TL_TOK_RPAREN, "')'");
        free(e);
        return inner;
    } else {
        /* Unexpected token; return 0 */
        e->kind = 1; /* TL_EXPR_NUM */
        e->u.num = 0;
    }
    return e;
}

static TlExpr *parse_expr(Parser *p) {
    /* Alternate projections: 'max=' / 'avg=' prefix wraps the WHOLE remaining
     * expression in a TL_EXPR_PROJ node (paper §3.1 alternate projections).
     * Semantics (AD engine): instead of SUMMING over the contracted indices,
     * take the MAX (which=0) or AVG (which=1) across them. */
    if (peek(p).kind == TL_TOK_MAX_EQ || peek(p).kind == TL_TOK_AVG_EQ) {
        int which = (peek(p).kind == TL_TOK_MAX_EQ) ? 0 : 1;
        advance(p);
        TlExpr *child = parse_expr(p);
        TlExpr *proj = tl_expr_alloc();
        proj->kind = 4; /* TL_EXPR_PROJ */
        proj->u.unu.child = child;
        proj->u.unu.which = which;
        return proj;
    }
    TlExpr *l = parse_term(p);
    while (1) {
        TlTokenKind op = peek(p).kind;
        if (op == TL_TOK_PLUS || op == TL_TOK_MINUS || op == TL_TOK_STAR || op == TL_TOK_SLASH) {
            advance(p);
            TlExpr *r = parse_term(p);
            TlExpr *bin = tl_expr_alloc();
            bin->kind = 2; /* TL_EXPR_BIN */
            bin->u.bin.l = l;
            bin->u.bin.r = r;
            bin->u.bin.op = (op == TL_TOK_PLUS) ? '+' :
                            (op == TL_TOK_MINUS) ? '-' :
                            (op == TL_TOK_STAR) ? '*' : '/';
            l = bin;
            continue;
        } else if (op == TL_TOK_IDENT || op == TL_TOK_NUMBER || op == TL_TOK_LPAREN) {
            /* juxtaposition: W[i] X[i] == W[i] * X[i] — let parse_term see the token */
            TlExpr *r = parse_term(p);                     // NO advance — parse_term consumes it
            TlExpr *bin = tl_expr_alloc();
            bin->kind = 2;
            bin->u.bin.l = l;
            bin->u.bin.r = r;
            bin->u.bin.op = '*';                           // juxtaposition is always *
            l = bin;
            continue;
        }
        break;
    }
    return l;
}

/* ========================================================================
 * Statement parsing
 * ======================================================================== */

static TlStmt parse_rule(Parser *p, const char *name, TlArg *args, size_t n_args,
                         int head_neg) {
    TlStmt s;
    memset(&s, 0, sizeof(s));
    s.kind = TL_STMT_RULE;
    s.name = tl_str_arena_intern(p->strs, name, strlen(name));
    s.args = args;
    s.n_args = n_args;
    s.neg = head_neg;

    /* Parse body: literal1, literal2, ...  A literal may be prefixed with
     * '!' (explicit negation — strong negation, matches only negated facts). */
    size_t cap = 8, n = 0;
    TlLit *body = (TlLit*)malloc(cap * sizeof(TlLit));
    do {
        if (n >= cap) { cap *= 2; body = (TlLit*)realloc(body, cap * sizeof(TlLit)); }
        body[n].name = NULL;
        body[n].args = NULL;
        body[n].n_args = 0;
        body[n].neg = 0;
        if (match(p, TL_TOK_BANG)) body[n].neg = 1;
        if (peek(p).kind == TL_TOK_IDENT) {
            body[n].name = tl_str_arena_intern(p->strs, peek(p).text, peek(p).len);
            advance(p);
            if (match(p, TL_TOK_LPAREN)) {
                parse_arg_list(p, &body[n].args, &body[n].n_args, TL_TOK_RPAREN);
            }
        }
        n++;
        if (peek(p).kind == TL_TOK_COMMA) advance(p);
        else break;
    } while (peek(p).kind != TL_TOK_DOT && peek(p).kind != TL_TOK_EOF);
    s.body = body;
    s.n_body = n;
    expect(p, TL_TOK_DOT, "'.'");
    return s;
}

static TlStmt parse_equation(Parser *p, const char *lhs_name, TlIdx *lhs_idx, size_t n_lhs_idx) {
    TlStmt s;
    memset(&s, 0, sizeof(s));
    s.kind = TL_STMT_EQUATION;
    s.lhs_name = tl_str_arena_intern(p->strs, lhs_name, strlen(lhs_name));
    s.lhs_idx = lhs_idx;
    s.n_lhs_idx = n_lhs_idx;
    /* Parse the '=' (already consumed by caller) */
    s.rhs = parse_expr(p);
    expect(p, TL_TOK_DOT, "'.'");
    return s;
}

static TlStmt parse_query(Parser *p, const char *name, TlArg *args, size_t n_args,
                          int neg) {
    TlStmt s;
    memset(&s, 0, sizeof(s));
    s.kind = TL_STMT_QUERY;
    s.name = tl_str_arena_intern(p->strs, name, strlen(name));
    s.args = args;
    s.n_args = n_args;
    s.neg = neg;
    if (peek(p).kind != TL_TOK_EOF) expect(p, TL_TOK_DOT, "'.'");
    return s;
}

static TlStmt parse_write(Parser *p, const char *path) {
    TlStmt s;
    memset(&s, 0, sizeof(s));
    s.kind = TL_STMT_WRITE;
    s.path = (char*)malloc(strlen(path) + 1);
    strcpy(s.path, path);
    expect(p, TL_TOK_DOT, "'.'");
    return s;
}

/* ========================================================================
 * Top-level parse
 * ======================================================================== */

TlProgram tl_parse(const char *src) {
    TlProgram prog;
    memset(&prog, 0, sizeof(prog));
    prog.ok = 1;
    prog.strs.data = NULL; prog.strs.n = 0; prog.strs.cap = 0;

    TlToken *toks = NULL;
    int n_toks = 0;
    if (tl_lex(src, &toks, &n_toks, prog.err, sizeof(prog.err)) < 0) {
        prog.ok = 0;
        return prog;
    }

    Parser p;
    p.toks = toks;
    p.n_toks = n_toks;
    p.pos = 0;
    p.prog = &prog;
    p.strs = &prog.strs;

    size_t cap = 16, n = 0;
    prog.stmts = (TlStmt*)malloc(cap * sizeof(TlStmt));

    while (peek(&p).kind != TL_TOK_EOF && prog.ok) {
        int stmt_neg = 0;   /* 1 = statement head prefixed with '!' */
        /* Check for file/text read/write */
        if (peek(&p).kind == TL_TOK_IDENT) {
            const char *id = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
            if (strcmp(id, "file") == 0 || strcmp(id, "text") == 0) {
                advance(&p);

                if (peek(&p).kind == TL_TOK_STRING) {
                    /* file "path" = T  (write) */
                    const char *path = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
                    advance(&p);
                    if (match(&p, TL_TOK_ASSIGN)) {
                        if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                        prog.stmts[n++] = parse_write(&p, path);
                        continue;
                    }
                } else {
                    /* T = file "path" or T = text "path" */
                    /* We need to backtrack: the parser saw 'file' or 'text' as an identifier
                     * but it's actually part of a read/write statement. The pattern is:
                     *   T = file "path".   or   T = text "path".
                     * We consumed the 'file'/'text' token. If the next token is a string, it's
                     * a write. If not, we need to re-parse. */
                    /* For simplicity, handle the case where the previous token was an identifier
                     * that was NOT 'file'/'text' — it's a normal statement. */
                    /* Since we already consumed the 'file'/'text', back up or handle specially. */
                    /* Actually, let's handle this differently: check for "T = file" at the
                     * start of a statement. */
                    /* Back up: pos was advanced past 'file'/'text'. The current token should
                     * be a string for write, or an identifier for read. */
                    goto normal_stmt;
                }
            }
        }

normal_stmt:
        /* Explicit negation prefix: !r(...) facts / rules / queries. */
        if (match(&p, TL_TOK_BANG)) stmt_neg = 1;
        /* Ordinary statement: read the first identifier */
        if (peek(&p).kind != TL_TOK_IDENT) {
            if (peek(&p).kind == TL_TOK_STRING) {
                /* file "path" = T (write) -- but we're at the string */
                const char *path = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
                advance(&p);
                /* Expect '=' and then an identifier */
                if (match(&p, TL_TOK_ASSIGN)) {
                    if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                    TlStmt ws;
                    memset(&ws, 0, sizeof(ws));
                    ws.kind = TL_STMT_WRITE;
                    ws.path = (char*)malloc(strlen(path) + 1);
                    strcpy(ws.path, path);
                    if (peek(&p).kind == TL_TOK_IDENT) {
                        ws.lhs_name = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
                        advance(&p);
                    }
                    expect(&p, TL_TOK_DOT, "'.'");
                    prog.stmts[n++] = ws;
                    continue;
                }
            }
            snprintf(prog.err, sizeof(prog.err), "line %zu col %zu: unexpected token",
                     peek(&p).line, peek(&p).col);
            prog.ok = 0;
            break;
        }

        const char *name = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
        advance(&p);

        /* Check for T = file "..." or T = text "..." */
        if (match(&p, TL_TOK_ASSIGN)) {
            if (peek(&p).kind == TL_TOK_IDENT) {
                const char *rhs_id = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
                if (strcmp(rhs_id, "file") == 0) {
                    advance(&p);
                    if (peek(&p).kind == TL_TOK_STRING) {
                        const char *path = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
                        advance(&p);
                        expect(&p, TL_TOK_DOT, "'.'");
                        if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                        TlStmt rs;
                        memset(&rs, 0, sizeof(rs));
                        rs.kind = TL_STMT_READ;
                        rs.read_kind = TL_READ_TENSOR;
                        rs.path = (char*)malloc(strlen(path) + 1);
                        strcpy(rs.path, path);
                        rs.lhs_name = name;
                        prog.stmts[n++] = rs;
                        continue;
                    }
                } else if (strcmp(rhs_id, "text") == 0) {
                    advance(&p);
                    if (peek(&p).kind == TL_TOK_STRING) {
                        const char *path = tl_str_arena_intern(&prog.strs, peek(&p).text, peek(&p).len);
                        advance(&p);
                        expect(&p, TL_TOK_DOT, "'.'");
                        if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                        TlStmt rs;
                        memset(&rs, 0, sizeof(rs));
                        rs.kind = TL_STMT_READ;
                        rs.read_kind = TL_READ_TEXT;
                        rs.path = (char*)malloc(strlen(path) + 1);
                        strcpy(rs.path, path);
                        rs.lhs_name = name;
                        prog.stmts[n++] = rs;
                        continue;
                    }
                }
                /* Not a read/write — it's a normal equation: name = expr.
                 * The '=' was already consumed by match(ASSIGN) above, and
                 * parse_equation expects it consumed, so do NOT backtrack. */
            }
            /* It's an equation: name = expr */
            if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
            prog.stmts[n++] = parse_equation(&p, name, NULL, 0);
            continue;
        }

        if (match(&p, TL_TOK_LPAREN)) {
            /* Fact, rule, or query */
            TlArg *args = NULL;
            size_t n_args = 0;
            if (!parse_arg_list(&p, &args, &n_args, TL_TOK_RPAREN)) break;

            if (match(&p, TL_TOK_ASSIGN)) {
                if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                TlStmt es;
                memset(&es, 0, sizeof(es));
                es.kind = TL_STMT_EQUATION;
                es.lhs_name = name;
                es.args = args;
                es.n_args = n_args;
                es.rhs = parse_expr(&p);
                expect(&p, TL_TOK_DOT, "'.'");
                prog.stmts[n++] = es;
            } else if (match(&p, TL_TOK_RULE)) {
                if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                prog.stmts[n++] = parse_rule(&p, name, args, n_args, stmt_neg);
            } else if (match(&p, TL_TOK_QUESTION)) {
                if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                prog.stmts[n++] = parse_query(&p, name, args, n_args, stmt_neg);
            } else if (match(&p, TL_TOK_DOT)) {
                if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
                TlStmt s;
                memset(&s, 0, sizeof(s));
                s.kind = TL_STMT_FACT;
                s.name = name;
                s.args = args;
                s.n_args = n_args;
                s.neg = stmt_neg;
                prog.stmts[n++] = s;
            } else {
                /* could be a bracketed expression — but for now, error */
                snprintf(prog.err, sizeof(prog.err), "line %zu col %zu: expected '.' or '<-' or '?'",
                         peek(&p).line, peek(&p).col);
                prog.ok = 0;
                free(args);
                break;
            }
        } else if (match(&p, TL_TOK_LBRACK)) {
            /* Equation with lhs indices: lhs[i] = expr */
            size_t cap2 = 8, m = 0;
            TlIdx *first = NULL;
            if (peek(&p).kind != TL_TOK_RBRACK) {
                do {
                    if (m >= cap2) { cap2 *= 2; }
                    TlIdx *xi = parse_idx(&p);
                    if (m == 0) first = xi;
                    else {
                        TlIdx *prev = first;
                        while (prev->r) prev = prev->r;
                        prev->r = xi;
                    }
                    m++;
                    if (peek(&p).kind == TL_TOK_COMMA) advance(&p);
                    else break;
                } while (peek(&p).kind != TL_TOK_RBRACK && peek(&p).kind != TL_TOK_EOF);
            }
            expect(&p, TL_TOK_RBRACK, "']'");
            expect(&p, TL_TOK_ASSIGN, "'='");
            if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
            prog.stmts[n++] = parse_equation(&p, name, first, m);
        } else if (match(&p, TL_TOK_QUESTION)) {
            /* Query without parens: Y? */
            if (n >= cap) { cap *= 2; prog.stmts = (TlStmt*)realloc(prog.stmts, cap * sizeof(TlStmt)); }
            TlStmt q;
            memset(&q, 0, sizeof(q));
            q.kind = TL_STMT_QUERY;
            q.name = name;
            prog.stmts[n++] = q;
            expect(&p, TL_TOK_DOT, "'.'");
        } else {
            snprintf(prog.err, sizeof(prog.err), "line %zu col %zu: expected '(' or '[' or '?' or '='",
                     peek(&p).line, peek(&p).col);
            prog.ok = 0;
            break;
        }
    }

    prog.n_stmts = n;
    free(toks);
    /* If parse failed, record error line/col */
    if (!prog.ok) {
        prog.err_line = peek(&p).line;
        prog.err_col = peek(&p).col;
    }
    return prog;
}

void tl_program_free(TlProgram *prog) {
    if (!prog) return;
    for (size_t i = 0; i < prog->n_stmts; i++) {
        free(prog->stmts[i].args);
        free(prog->stmts[i].path);
        if (prog->stmts[i].body) {
            for (size_t j = 0; j < prog->stmts[i].n_body; j++) {
                free((void*)prog->stmts[i].body[j].args);
            }
            free(prog->stmts[i].body);
        }
    }
    free(prog->stmts);
    for (size_t i = 0; i < prog->strs.n; i++) free(prog->strs.data[i]);
    free(prog->strs.data);
    prog->stmts = NULL;
    prog->n_stmts = 0;
    prog->strs.data = NULL;
    prog->strs.n = 0;
}

int tl_program_ok(const TlProgram *prog) { return prog->ok; }
const char *tl_program_error(const TlProgram *prog) { return prog->err; }
size_t tl_program_error_line(const TlProgram *prog) { return prog->err_line; }
size_t tl_program_error_col(const TlProgram *prog) { return prog->err_col; }

void tl_stmt_free(TlStmt *s) {
    if (!s) return;
    free(s->args);
    free(s->path);
    if (s->body) {
        for (size_t j = 0; j < s->n_body; j++) free((void*)s->body[j].args);
        free(s->body);
    }
}

void tl_idx_free(TlIdx *x) {
    if (!x) return;
    tl_idx_free(x->lo);
    tl_idx_free(x->hi);
    tl_idx_free(x->l);
    tl_idx_free(x->r);
    free(x);
}

void tl_expr_free(TlExpr *e) {
    if (!e) return;
    if (e->kind == 2) { /* TL_EXPR_BIN */
        tl_expr_free(e->u.bin.l);
        tl_expr_free(e->u.bin.r);
    } else if (e->kind == 3) { /* TL_EXPR_FUNC */
        tl_expr_free(e->u.call.arg);
    } else if (e->kind == 4) { /* TL_EXPR_PROJ */
        tl_expr_free(e->u.unu.child);
    } else if (e->kind == 5) { /* TL_EXPR_MULTI */
        free(e->u.multi.args);
    } else if (e->kind == 0) { /* TL_EXPR_REF */
        tl_idx_free(e->u.ref.idx);
        free((void*)e->u.ref.args);
    }
    free(e);
}

/* ========================================================================
 * File I/O
 * ======================================================================== */

char *tl_file_read_all(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    char *buf = (char*)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

int tl_tensor_write_file(const char *path, const TL_Tensor *t) {
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f, "%d\n", t->rank);
    for (int i = 0; i < t->rank; i++)
        fprintf(f, "%d%c", t->shape[i], i == t->rank - 1 ? '\n' : ' ');
    size_t n = tl_tensor_size(t);
    for (size_t i = 0; i < n; i++)
        fprintf(f, "%.9g%c", t->data[i], i == n - 1 ? '\n' : ' ');
    fclose(f);
    return 1;
}

int tl_tensor_read_file(const char *path, TL_Tensor *out) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    int rank;
    if (fscanf(f, "%d", &rank) != 1) { fclose(f); return 0; }
    int shape[8];
    for (int i = 0; i < rank; i++) {
        if (fscanf(f, "%d", &shape[i]) != 1) { fclose(f); return 0; }
    }
    *out = tl_tensor_create(rank, shape);
    size_t n = tl_tensor_size(out);
    for (size_t i = 0; i < n; i++) {
        if (fscanf(f, "%f", &out->data[i]) != 1) {
            tl_tensor_free(out);
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    return 1;
}

int tl_text_to_bool_tensor(const char *path, TL_Tensor *out) {
    char *text = tl_file_read_all(path);
    if (!text) return 0;

    /* Tokenize by whitespace */
    size_t cap = 256, n_toks = 0;
    char **tokens = (char**)malloc(cap * sizeof(char*));
    const char *delim = " \t\n\r,.!?;:";
    char *tok = strtok(text, delim);
    while (tok) {
        if (n_toks >= cap) { cap *= 2; tokens = (char**)realloc(tokens, cap * sizeof(char*)); }
        tokens[n_toks++] = tok;
        tok = strtok(NULL, delim);
    }

    /* Build word dictionary */
    size_t wcap = 64, n_words = 0;
    char **dict = (char**)malloc(wcap * sizeof(char*));
    int *seen = (int*)calloc(n_toks, sizeof(int));
    for (size_t i = 0; i < n_toks; i++) {
        int found = 0;
        for (size_t j = 0; j < n_words; j++) {
            if (strcmp(tokens[i], dict[j]) == 0) { found = 1; seen[i] = (int)j; break; }
        }
        if (!found) {
            if (n_words >= wcap) { wcap *= 2; dict = (char**)realloc(dict, wcap * sizeof(char*)); }
            dict[n_words] = tokens[i];
            seen[i] = (int)n_words;
            n_words++;
        }
    }

    /* Build dense matrix */
    int shape[2] = {(int)n_toks, (int)n_words};
    *out = tl_tensor_create(2, shape);
    for (size_t i = 0; i < n_toks; i++) {
        int idx[2] = {(int)i, seen[i]};
        tl_tensor_set(out, idx, 1.0f);
    }

    free(tokens);
    free(dict);
    free(seen);
    free(text);
    return 1;
}

/* ========================================================================
 * Knowledge base + forward chaining (Target 2, Section 3.2)
 * ======================================================================== */

#define TL_MAX_VARS       128
#define TL_MAX_HEAD_ARGS  64

/* Identifier convention: names that start with an uppercase letter are
 * CONSTANTS; every other identifier is a VARIABLE. */
static int tl_name_is_constant(const char *name) {
    return name && name[0] >= 'A' && name[0] <= 'Z';
}

/* Variable binding environment for one rule application. */
typedef struct {
    const char *name[TL_MAX_VARS];
    const char *value[TL_MAX_VARS];
    int  n;
} TlBind;

static const char *tl_bind_get(const TlBind *b, const char *name) {
    for (int i = 0; i < b->n; i++)
        if (strcmp(b->name[i], name) == 0) return b->value[i];
    return NULL;
}

static int tl_bind_set(TlBind *b, const char *name, const char *value) {
    for (int i = 0; i < b->n; i++)
        if (strcmp(b->name[i], name) == 0) {
            b->value[i] = value;
            return 1;
        }
    if (b->n >= TL_MAX_VARS) return 0;
    b->name[b->n] = name;
    b->value[b->n] = value;
    b->n++;
    return 1;
}

static TlRelation *tl_relation_find(TlKB *kb, const char *name, int create) {
    if (!name) return NULL;
    for (size_t i = 0; i < kb->n_rels; i++)
        if (strcmp(kb->rels[i].name, name) == 0) return &kb->rels[i];
    if (!create) return NULL;
    if (kb->n_rels >= kb->cap_rels) {
        kb->cap_rels = kb->cap_rels ? kb->cap_rels * 2 : 8;
        kb->rels = (TlRelation*)realloc(kb->rels, kb->cap_rels * sizeof(TlRelation));
    }
    TlRelation *r = &kb->rels[kb->n_rels++];
    memset(r, 0, sizeof(*r));
    r->name = tl_str_arena_intern(&kb->strs, name, strlen(name));
    return r;
}

static int tl_fact_equals(const TlFact *f, const char *const *args, size_t n,
                          int neg) {
    if (f->n_args != n) return 0;
    if (f->neg != neg) return 0;
    for (size_t i = 0; i < n; i++)
        if (strcmp(f->args[i], args[i]) != 0) return 0;
    return 1;
}

static void tl_fact_add(TlKB *kb, TlRelation *rel, const char *const *args,
                        size_t n, int derived, int neg) {
    if (rel->n_facts >= rel->cap_facts) {
        rel->cap_facts = rel->cap_facts ? rel->cap_facts * 2 : 8;
        rel->facts = (TlFact*)realloc(rel->facts, rel->cap_facts * sizeof(TlFact));
    }
    TlFact *f = &rel->facts[rel->n_facts++];
    f->n_args = n;
    f->derived = derived;
    f->neg = neg;
    f->args = (const char**)malloc(n * sizeof(const char*));
    for (size_t i = 0; i < n; i++)
        f->args[i] = tl_str_arena_intern(&kb->strs, args[i], strlen(args[i]));
}

static int tl_fact_add_unique(TlKB *kb, const char *relname,
                              const char *const *args, size_t n, int derived,
                              int neg) {
    TlRelation *rel = tl_relation_find(kb, relname, 1);
    if (!rel) { kb->ok = 0; return 0; }
    for (size_t i = 0; i < rel->n_facts; i++)
        if (tl_fact_equals(&rel->facts[i], args, n, neg)) return 0;
    tl_fact_add(kb, rel, args, n, derived, neg);
    return 1;
}

/* Unify a body literal against one fact under bindings `b`.
 * Constants must equal the fact value; variables bind if unbound, otherwise
 * must equal the already-bound value. Returns 1 on success (b updated). */
static int tl_literal_matches(const TlLit *lit, const TlFact *f, TlBind *b) {
    if (lit->n_args != f->n_args) return 0;
    /* Explicit negation: a positive literal matches only positive facts;
     * a !-prefixed literal matches only explicitly negated facts. */
    if (lit->neg != f->neg) return 0;
    for (size_t i = 0; i < lit->n_args; i++) {
        const TlArg *a = &lit->args[i];
        const char *fv = f->args[i];
        if (!a->name) return 0;
        if (!a->is_var) {
            if (strcmp(a->name, fv) != 0) return 0;
        } else {
            const char *cur = tl_bind_get(b, a->name);
            if (cur) {
                if (strcmp(cur, fv) != 0) return 0;
            } else {
                if (!tl_bind_set(b, a->name, fv)) return 0;
            }
        }
    }
    return 1;
}

/* Backtracking join over the rule's body literals starting at pos.  When all
 * body literals are satisfied the head fact is derived. */
static void tl_rule_apply_rec(TlKB *kb, const TlRule *rule, size_t pos,
                              TlBind *b, int *any_new) {
    if (pos == rule->n_body) {
        const char *head[TL_MAX_HEAD_ARGS];
        size_t n = rule->n_args < TL_MAX_HEAD_ARGS ? rule->n_args : TL_MAX_HEAD_ARGS;
        for (size_t i = 0; i < n; i++) {
            const TlArg *a = &rule->args[i];
            if (a && a->is_var) {
                /* Datalog safety: a head variable must be ground (bound in the
                 * body). Unbound head variables are not derived as constants. */
                const char *v = tl_bind_get(b, a->name);
                if (!v) return;
                head[i] = v;
            } else {
                head[i] = a ? a->name : NULL;
            }
            if (!head[i]) return;
        }
        if (tl_fact_add_unique(kb, rule->name, head, n, 1, rule->neg)) (*any_new)++;
        return;
    }
    const TlLit *lit = &rule->body[pos];
    TlRelation *rel = tl_relation_find(kb, lit->name, 0);
    if (!rel) return;
    /* Snapshot the facts to iterate over. The recursive call below may
     * derive a head fact via tl_fact_add_unique(), which can realloc BOTH
     * kb->rels (invalidating `rel`) and rel->facts (when the head relation
     * is the same as this body literal's relation, e.g. recursive rules).
     * A shallow copy of the TlFact structs is safe: each fact's args[]
     * array is independently malloc'd and never realloc'd, and arg
     * strings live in the stable string arena. */
    size_t n_facts = rel->n_facts;
    TlFact *snap = NULL;
    if (n_facts > 0) {
        snap = (TlFact *)malloc(n_facts * sizeof(TlFact));
        if (!snap) return;
        memcpy(snap, rel->facts, n_facts * sizeof(TlFact));
    }
    for (size_t fi = 0; fi < n_facts; fi++) {
        TlBind saved = *b;
        if (tl_literal_matches(lit, &snap[fi], b))
            tl_rule_apply_rec(kb, rule, pos + 1, b, any_new);
        *b = saved;
    }
    free(snap);
}

void tl_kb_init(TlKB *kb) {
    memset(kb, 0, sizeof(*kb));
    kb->ok = 1;
    kb->max_iter = 0;      /* 0 = unlimited */
    kb->err[0] = '\0';
}

void tl_kb_load(TlKB *kb, const TlProgram *prog) {
    if (!kb->ok) return;
    if (!prog || !prog->ok) {
        kb->ok = 0;
        snprintf(kb->err, sizeof(kb->err), "cannot load a program that failed to parse");
        return;
    }
    for (size_t i = 0; i < prog->n_stmts; i++) {
        const TlStmt *s = &prog->stmts[i];
        if (s->kind == TL_STMT_FACT) {
            const char **args = (const char**)malloc(s->n_args * sizeof(const char*));
            int valid = 1;
            for (size_t j = 0; j < s->n_args; j++) {
                args[j] = s->args[j].name;
                if (!args[j]) { valid = 0; break; }
            }
            if (!valid) {
                free(args);
                kb->ok = 0;
                snprintf(kb->err, sizeof(kb->err), "fact %s has an empty argument", s->name);
                return;
            }
            /* Deduplicated: duplicate base facts (positive or negated)
             * are stored once. */
            tl_fact_add_unique(kb, s->name, (const char *const*)args,
                               s->n_args, 0, s->neg);
            free(args);
        } else if (s->kind == TL_STMT_RULE) {
            if (kb->n_rules >= kb->cap_rules) {
                kb->cap_rules = kb->cap_rules ? kb->cap_rules * 2 : 8;
                kb->rules = (TlRule*)realloc(kb->rules, kb->cap_rules * sizeof(TlRule));
            }
            TlRule r;
            memset(&r, 0, sizeof(r));
            r.name = tl_str_arena_intern(&kb->strs, s->name, strlen(s->name));
            r.n_args = s->n_args;
            r.neg = s->neg;
            r.args = (TlArg*)malloc((r.n_args ? r.n_args : 1) * sizeof(TlArg));
            for (size_t j = 0; j < r.n_args; j++) {
                const char *nm = s->args[j].name ? s->args[j].name : "";
                r.args[j].name = tl_str_arena_intern(&kb->strs, nm, strlen(nm));
                r.args[j].is_var = !tl_name_is_constant(nm);
            }
            r.n_body = s->n_body;
            r.body = (TlLit*)malloc((r.n_body ? r.n_body : 1) * sizeof(TlLit));
            for (size_t j = 0; j < r.n_body; j++) {
                memset(&r.body[j], 0, sizeof(TlLit));
                const char *bnm = s->body[j].name ? s->body[j].name : "";
                r.body[j].name = tl_str_arena_intern(&kb->strs, bnm, strlen(bnm));
                r.body[j].n_args = s->body[j].n_args;
                r.body[j].neg = s->body[j].neg;
                r.body[j].args = (TlArg*)malloc((r.body[j].n_args ? r.body[j].n_args : 1) * sizeof(TlArg));
                for (size_t k = 0; k < r.body[j].n_args; k++) {
                    const char *anm = s->body[j].args[k].name ? s->body[j].args[k].name : "";
                    r.body[j].args[k].name = tl_str_arena_intern(&kb->strs, anm, strlen(anm));
                    r.body[j].args[k].is_var = !tl_name_is_constant(anm);
                }
            }
            kb->rules[kb->n_rules++] = r;
        }
    }
}

void tl_kb_free(TlKB *kb) {
    if (!kb) return;
    for (size_t i = 0; i < kb->n_rels; i++) {
        for (size_t j = 0; j < kb->rels[i].n_facts; j++)
            free((void*)kb->rels[i].facts[j].args);
        free(kb->rels[i].facts);
    }
    free(kb->rels);
    kb->rels = NULL;
    kb->n_rels = kb->cap_rels = 0;
    for (size_t i = 0; i < kb->n_rules; i++) {
        for (size_t j = 0; j < kb->rules[i].n_body; j++)
            free(kb->rules[i].body[j].args);
        free(kb->rules[i].body);
        free(kb->rules[i].args);
    }
    free(kb->rules);
    kb->rules = NULL;
    kb->n_rules = kb->cap_rules = 0;
    for (size_t i = 0; i < kb->strs.n; i++)
        free(kb->strs.data[i]);
    free(kb->strs.data);
    kb->strs.data = NULL;
    kb->strs.n = kb->strs.cap = 0;
}

int tl_kb_forward(TlKB *kb) {
    if (!kb->ok) return -1;
    size_t pass = 0;
    TlBind b;
    memset(&b, 0, sizeof(b));
    for (;;) {
        int any_new = 0;
        for (size_t ri = 0; ri < kb->n_rules; ri++) {
            b.n = 0;
            tl_rule_apply_rec(kb, &kb->rules[ri], 0, &b, &any_new);
        }
        if (any_new) pass++;
        else break;
        if (pass > 1000000) {
            kb->ok = 0;
            snprintf(kb->err, sizeof(kb->err), "forward chaining exceeded safety cap");
            return -1;
        }
        if (kb->max_iter && pass >= kb->max_iter) break;
    }
    return (int)pass;
}

const TlFact **tl_kb_match_neg(const TlKB *kb, const char *rel,
                               const char *const *pattern, size_t n_args,
                               int want_neg, size_t *out_n) {
    *out_n = 0;
    if (!rel) return NULL;
    TlRelation *r = NULL;
    for (size_t i = 0; i < kb->n_rels; i++) {
        if (strcmp(kb->rels[i].name, rel) == 0) { r = &kb->rels[i]; break; }
    }
    if (!r) return NULL;
    size_t cap = 8, n = 0;
    const TlFact **res = (const TlFact**)malloc(cap * sizeof(const TlFact*));
    for (size_t i = 0; i < r->n_facts; i++) {
        const TlFact *f = &r->facts[i];
        if (f->neg != want_neg) continue;
        if (pattern) {
            if (f->n_args != n_args) continue;
            int ok = 1;
            for (size_t j = 0; j < n_args; j++)
                if (pattern[j] && strcmp(pattern[j], f->args[j]) != 0) { ok = 0; break; }
            if (!ok) continue;
        }
        if (n >= cap) {
            cap *= 2;
            res = (const TlFact**)realloc(res, cap * sizeof(const TlFact*));
        }
        res[n++] = f;
    }
    *out_n = n;
    return res;
}

const TlFact **tl_kb_match(const TlKB *kb, const char *rel,
                           const char *const *pattern, size_t n_args,
                           size_t *out_n) {
    return tl_kb_match_neg(kb, rel, pattern, n_args, 0, out_n);
}

/* Explicit-negation contradiction scan: for every negated fact, check
 * whether the same (rel, args) tuple also exists positively. */
size_t tl_kb_contradictions(const TlKB *kb, TlContradiction *out, size_t cap) {
    size_t total = 0;
    if (!kb) return 0;
    for (size_t i = 0; i < kb->n_rels; i++) {
        const TlRelation *rel = &kb->rels[i];
        for (size_t j = 0; j < rel->n_facts; j++) {
            const TlFact *nf = &rel->facts[j];
            if (!nf->neg) continue;
            int has_pos = 0;
            for (size_t k = 0; k < rel->n_facts; k++) {
                if (rel->facts[k].neg) continue;
                if (tl_fact_equals(&rel->facts[k], nf->args, nf->n_args, 0)) {
                    has_pos = 1;
                    break;
                }
            }
            if (!has_pos) continue;
            if (total < cap && out) {
                out[total].rel = rel->name;
                out[total].args = nf->args;
                out[total].n_args = nf->n_args;
            }
            total++;
        }
    }
    return total;
}

/* ========================================================================
 * Backward chaining (Target 3, Section 3.2)
 * ======================================================================== */

/* A subgoal in the tabling table: (rel, pattern) -> set of answers.
 * pattern[i] == NULL means an unbound variable (we want its value). */
typedef struct {
    const char *rel;        /* interned into the KB */
    const char **pat;       /* malloc'd, n_args entries; NULL = unbound var */
    size_t       n_args;
    int          neg;       /* 1 = subgoal over explicitly negated facts/rules */
    TlAnswer    *answers;   /* accumulated answers (deduplicated) */
    size_t       n_ans, cap_ans;
} TlSubgoal;

/* Query evaluation context: the KB plus the tabling table. */
typedef struct {
    TlKB       *kb;
    TlSubgoal  *subs;
    size_t      n_subs, cap_subs;
    int         ok;
    char        err[256];
} TlQueryCtx;

/* Two subgoals are the same iff relation and pattern are IDENTICAL
 * (position by position: NULL == NULL, and constants equal). */
static int tl_subgoal_same(const TlSubgoal *a, const char *rel,
                           const char *const *pat, size_t n_args, int neg) {
    if (strcmp(a->rel, rel) != 0) return 0;
    if (a->n_args != n_args) return 0;
    if (a->neg != neg) return 0;
    for (size_t i = 0; i < n_args; i++) {
        if (a->pat[i] == NULL && pat[i] == NULL) continue;
        if (a->pat[i] == NULL || pat[i] == NULL) return 0;
        if (strcmp(a->pat[i], pat[i]) != 0) return 0;
    }
    return 1;
}

static TlSubgoal *tl_subgoal_find(TlQueryCtx *ctx, const char *rel,
                                  const char *const *pat, size_t n_args,
                                  int neg, int create) {
    for (size_t i = 0; i < ctx->n_subs; i++)
        if (tl_subgoal_same(&ctx->subs[i], rel, pat, n_args, neg)) return &ctx->subs[i];
    if (!create) return NULL;
    if (ctx->n_subs >= ctx->cap_subs) {
        ctx->cap_subs = ctx->cap_subs ? ctx->cap_subs * 2 : 16;
        ctx->subs = (TlSubgoal*)realloc(ctx->subs, ctx->cap_subs * sizeof(TlSubgoal));
    }
    TlSubgoal *sg = &ctx->subs[ctx->n_subs++];
    memset(sg, 0, sizeof(*sg));
    sg->rel = tl_str_arena_intern(&ctx->kb->strs, rel, strlen(rel));
    sg->n_args = n_args;
    sg->neg = neg;
    sg->pat = (const char**)malloc((n_args ? n_args : 1) * sizeof(const char*));
    for (size_t i = 0; i < n_args; i++) sg->pat[i] = pat ? pat[i] : NULL;
    return sg;
}

static int tl_answer_same(const TlAnswer *a, const char *const *args, size_t n) {
    if (a->n_args != n) return 0;
    for (size_t i = 0; i < n; i++)
        if (strcmp(a->args[i], args[i]) != 0) return 0;
    return 1;
}

static void tl_subgoal_add_answer(TlQueryCtx *ctx, TlSubgoal *sg,
                                  const char *const *args, size_t n) {
    for (size_t i = 0; i < sg->n_ans; i++)
        if (tl_answer_same(&sg->answers[i], args, n)) return;
    if (sg->n_ans >= sg->cap_ans) {
        sg->cap_ans = sg->cap_ans ? sg->cap_ans * 2 : 8;
        sg->answers = (TlAnswer*)realloc(sg->answers, sg->cap_ans * sizeof(TlAnswer));
    }
    TlAnswer *a = &sg->answers[sg->n_ans++];
    a->n_args = n;
    a->args = (const char**)malloc((n ? n : 1) * sizeof(const char*));
    for (size_t i = 0; i < n; i++)
        a->args[i] = tl_str_arena_intern(&ctx->kb->strs, args[i], strlen(args[i]));
}

/* Solve the body literals of a rule starting at index `pos`, threading
 * bindings. For each complete solution, project the head args and add an
 * answer to the head subgoal (identified by head_idx, an index into
 * ctx->subs that stays valid across reallocs). */
static void tl_solve_body(TlQueryCtx *ctx, const TlRule *rule, size_t pos,
                          TlBind *b, size_t head_idx) {
    if (pos == rule->n_body) {
        /* All body literals satisfied: project the head. */
        const char *head[TL_MAX_HEAD_ARGS];
        size_t n = rule->n_args < TL_MAX_HEAD_ARGS ? rule->n_args : TL_MAX_HEAD_ARGS;
        for (size_t i = 0; i < n; i++) {
            const TlArg *a = &rule->args[i];
            if (a && a->is_var) {
                /* Datalog safety: a head variable must be ground. */
                const char *v = tl_bind_get(b, a->name);
                if (!v) return;
                head[i] = v;
            } else {
                head[i] = a ? a->name : NULL;
            }
            if (!head[i]) return;
        }
        TlSubgoal *head_sg = &ctx->subs[head_idx];
        tl_subgoal_add_answer(ctx, head_sg, head, n);
        return;
    }
    const TlLit *lit = &rule->body[pos];
    /* Build the subgoal pattern for this literal from current bindings. */
    const char **pat = (const char**)malloc((lit->n_args ? lit->n_args : 1) * sizeof(const char*));
    for (size_t i = 0; i < lit->n_args; i++) {
        const TlArg *a = &lit->args[i];
        if (!a->name) { pat[i] = NULL; continue; }
        if (!a->is_var) { pat[i] = a->name; continue; }
        pat[i] = tl_bind_get(b, a->name);   /* NULL if unbound */
    }
    TlSubgoal *sg = tl_subgoal_find(ctx, lit->name, pat, lit->n_args, lit->neg, 1);
    free(pat);
    if (!sg) { ctx->ok = 0; return; }
    size_t sg_idx = (size_t)(sg - ctx->subs);   /* index, stable across realloc */
    size_t n_ans = sg->n_ans;
    const char **vals = (const char**)malloc((lit->n_args ? lit->n_args : 1) * sizeof(const char*));
    for (size_t ai = 0; ai < n_ans; ai++) {
        /* Re-fetch the subgoal by index: recursion may have realloc'd the
         * table or the answer array. */
        TlSubgoal *cur = &ctx->subs[sg_idx];
        if (ai >= cur->n_ans) break;
        for (size_t i = 0; i < lit->n_args; i++)
            vals[i] = cur->answers[ai].args[i];
        TlBind saved = *b;
        int ok = 1;
        for (size_t i = 0; i < lit->n_args; i++) {
            const TlArg *a = &lit->args[i];
            if (!a->name) { ok = 0; break; }
            if (a->is_var) {
                const char *curv = tl_bind_get(b, a->name);
                if (curv) {
                    if (strcmp(curv, vals[i]) != 0) { ok = 0; break; }
                } else {
                    if (!tl_bind_set(b, a->name, vals[i])) { ok = 0; break; }
                }
            }
            /* constants already matched by the subgoal pattern */
        }
        if (ok) tl_solve_body(ctx, rule, pos + 1, b, head_idx);
        *b = saved;
    }
    free(vals);
}

/* Evaluate one subgoal: match base facts and apply rules whose head unifies
 * with the subgoal pattern. Adds answers to the subgoal. */
static void tl_eval_subgoal(TlQueryCtx *ctx, size_t sg_idx) {
    TlSubgoal *sg = &ctx->subs[sg_idx];
    /* Base facts. */
    TlRelation *rel = tl_relation_find(ctx->kb, sg->rel, 0);
    if (rel) {
        for (size_t i = 0; i < rel->n_facts; i++) {
            const TlFact *f = &rel->facts[i];
            if (f->n_args != sg->n_args) continue;
            if (f->neg != sg->neg) continue;
            int ok = 1;
            for (size_t j = 0; j < sg->n_args; j++)
                if (sg->pat[j] && strcmp(sg->pat[j], f->args[j]) != 0) { ok = 0; break; }
            if (ok) tl_subgoal_add_answer(ctx, sg, f->args, f->n_args);
        }
    }
    /* Rules whose head relation matches. */
    for (size_t ri = 0; ri < ctx->kb->n_rules; ri++) {
        const TlRule *rule = &ctx->kb->rules[ri];
        if (strcmp(rule->name, sg->rel) != 0) continue;
        if (rule->n_args != sg->n_args) continue;
        if (rule->neg != sg->neg) continue;
        /* Unify the rule head with the subgoal pattern. */
        TlBind b;
        memset(&b, 0, sizeof(b));
        int ok = 1;
        for (size_t i = 0; i < rule->n_args; i++) {
            const TlArg *a = &rule->args[i];
            if (!a->name) { ok = 0; break; }
            if (sg->pat[i]) {
                /* The query wants a specific constant here. */
                if (!a->is_var) {
                    if (strcmp(a->name, sg->pat[i]) != 0) { ok = 0; break; }
                } else {
                    if (!tl_bind_set(&b, a->name, sg->pat[i])) { ok = 0; break; }
                }
            }
            /* If sg->pat[i] is NULL, the head var stays unbound and is
             * solved by the body. */
        }
        if (!ok) continue;
        tl_solve_body(ctx, rule, 0, &b, sg_idx);
        sg = &ctx->subs[sg_idx];   /* re-fetch: tl_solve_body may have realloc'd */
    }
}

TlQueryResult tl_kb_query_neg(TlKB *kb, const char *rel,
                              const char *const *pattern, size_t n_args,
                              int want_neg) {
    TlQueryResult res;
    memset(&res, 0, sizeof(res));
    res.ok = 1;
    if (!kb || !kb->ok) {
        res.ok = 0;
        snprintf(res.err, sizeof(res.err), "KB not ready");
        return res;
    }
    if (!rel) {
        res.ok = 0;
        snprintf(res.err, sizeof(res.err), "null relation");
        return res;
    }

    TlQueryCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.kb = kb;
    ctx.ok = 1;

    TlSubgoal *root = tl_subgoal_find(&ctx, rel, pattern, n_args, want_neg, 1);
    if (!root) {
        res.ok = 0;
        snprintf(res.err, sizeof(res.err), "out of memory");
        goto done;
    }

    /* Fixpoint: iterate until a full pass adds no new answers anywhere.
     * New subgoals created during a pass are appended and evaluated in the
     * same pass (the loop bound is live). Answers are deduplicated and drawn
     * from a finite set, so this terminates. */
    size_t guard = 0;
    for (;;) {
        int changed = 0;
        for (size_t i = 0; i < ctx.n_subs; i++) {
            size_t before = ctx.subs[i].n_ans;
            tl_eval_subgoal(&ctx, i);
            if (ctx.subs[i].n_ans > before) changed = 1;
        }
        if (!changed) break;
        if (++guard > 1000000) {
            ctx.ok = 0;
            snprintf(ctx.err, sizeof(ctx.err), "backward chaining exceeded safety cap");
            break;
        }
    }

    if (!ctx.ok) {
        res.ok = 0;
        snprintf(res.err, sizeof(res.err), "%s", ctx.err);
        goto done;
    }

    /* Copy the root subgoal's answers into the result. The strings are
     * interned in the KB and remain valid while the KB lives. */
    res.n_answers = root->n_ans;
    res.cap_answers = root->n_ans;
    res.answers = (TlAnswer*)malloc((res.n_answers ? res.n_answers : 1) * sizeof(TlAnswer));
    for (size_t i = 0; i < root->n_ans; i++) {
        res.answers[i].n_args = root->answers[i].n_args;
        res.answers[i].args = (const char**)malloc(
            (root->answers[i].n_args ? root->answers[i].n_args : 1) * sizeof(const char*));
        for (size_t j = 0; j < root->answers[i].n_args; j++)
            res.answers[i].args[j] = root->answers[i].args[j];
    }

done:
    for (size_t i = 0; i < ctx.n_subs; i++) {
        free(ctx.subs[i].pat);
        for (size_t j = 0; j < ctx.subs[i].n_ans; j++)
            free(ctx.subs[i].answers[j].args);
        free(ctx.subs[i].answers);
    }
    free(ctx.subs);
    return res;
}

TlQueryResult tl_kb_query(TlKB *kb, const char *rel,
                          const char *const *pattern, size_t n_args) {
    return tl_kb_query_neg(kb, rel, pattern, n_args, 0);
}

void tl_query_result_free(TlQueryResult *res) {
    if (!res) return;
    for (size_t i = 0; i < res->n_answers; i++)
        free((void*)res->answers[i].args);
    free(res->answers);
    res->answers = NULL;
    res->n_answers = res->cap_answers = 0;
}

int tl_kb_query_bool(TlKB *kb, const char *rel,
                     const char *const *pattern, size_t n_args) {
    TlQueryResult r = tl_kb_query(kb, rel, pattern, n_args);
    int has = (r.ok && r.n_answers > 0);
    tl_query_result_free(&r);
    return has;
}

int tl_kb_query_bool_neg(TlKB *kb, const char *rel,
                         const char *const *pattern, size_t n_args,
                         int want_neg) {
    TlQueryResult r = tl_kb_query_neg(kb, rel, pattern, n_args, want_neg);
    int has = (r.ok && r.n_answers > 0);
    tl_query_result_free(&r);
    return has;
}

/* ========================================================================
 * Autodiff engine (Target 4, Section 3.3)
 * ======================================================================== */

/* ---- deep-copy helpers (the AD engine owns its equations) ---- */

static TlIdx *tl_ad_idx_copy(const TlIdx *x) {
    if (!x) return NULL;
    TlIdx *c = (TlIdx*)calloc(1, sizeof(TlIdx));
    c->op = x->op;
    c->is_const = x->is_const;
    c->cval = x->cval;
    c->is_var = x->is_var;
    c->vname = x->vname ? strdup(x->vname) : NULL;
    c->is_virtual = x->is_virtual;
    c->is_slice = x->is_slice;
    c->lo = tl_ad_idx_copy(x->lo);
    c->hi = tl_ad_idx_copy(x->hi);
    c->l = tl_ad_idx_copy(x->l);
    c->r = tl_ad_idx_copy(x->r);
    return c;
}

static TlExpr *tl_ad_expr_copy(const TlExpr *e) {
    if (!e) return NULL;
    TlExpr *c = (TlExpr*)calloc(1, sizeof(TlExpr));
    c->kind = e->kind;
    switch (e->kind) {
        case 0: /* REF */
            c->u.ref.name = e->u.ref.name ? strdup(e->u.ref.name) : NULL;
            c->u.ref.idx = tl_ad_idx_copy(e->u.ref.idx);
            c->u.ref.n_idx = e->u.ref.n_idx;
            if (e->u.ref.args && e->u.ref.n_args) {
                /* u.ref.args is const-qualified in the AST; cast for the copy. */
                TlArg *dst_args = (TlArg*)malloc(e->u.ref.n_args * sizeof(TlArg));
                c->u.ref.args = dst_args;
                for (size_t i = 0; i < e->u.ref.n_args; i++) {
                    dst_args[i].is_var = e->u.ref.args[i].is_var;
                    dst_args[i].name = e->u.ref.args[i].name ? strdup(e->u.ref.args[i].name) : NULL;
                }
            }
            c->u.ref.n_args = e->u.ref.n_args;
            break;
        case 1: /* NUM */
            c->u.num = e->u.num;
            break;
        case 2: /* BIN */
            c->u.bin.l = tl_ad_expr_copy(e->u.bin.l);
            c->u.bin.r = tl_ad_expr_copy(e->u.bin.r);
            c->u.bin.op = e->u.bin.op;
            break;
        case 3: /* FUNC */
            c->u.call.name = e->u.call.name ? strdup(e->u.call.name) : NULL;
            c->u.call.arg = tl_ad_expr_copy(e->u.call.arg);
            break;
        case 4: /* PROJ */
            c->u.unu.child = tl_ad_expr_copy(e->u.unu.child);
            c->u.unu.which = e->u.unu.which;
            break;
        case 5: /* MULTI */
            c->u.multi.fn = e->u.multi.fn ? strdup(e->u.multi.fn) : NULL;
            c->u.multi.n_args = e->u.multi.n_args;
            if (e->u.multi.args && e->u.multi.n_args) {
                c->u.multi.args = (TlExpr*)malloc(e->u.multi.n_args * sizeof(TlExpr));
                for (size_t i = 0; i < e->u.multi.n_args; i++)
                    c->u.multi.args[i] = *tl_ad_expr_copy(&e->u.multi.args[i]);
            }
            break;
    }
    return c;
}

void tl_ad_init(TlAD *ad) {
    memset(ad, 0, sizeof(*ad));
    ad->ok = 1;
}

void tl_ad_free(TlAD *ad) {
    if (!ad) return;
    for (size_t i = 0; i < ad->n_vars; i++) {
        free(ad->vars[i].name);
        tl_tensor_free(&ad->vars[i].val);
        tl_tensor_free(&ad->vars[i].grad);
    }
    free(ad->vars);
    for (size_t i = 0; i < ad->n_eqs; i++) {
        free((void*)ad->eqs[i].lhs_name);
        tl_idx_free(ad->eqs[i].lhs_idx);
        tl_expr_free(ad->eqs[i].rhs);
    }
    free(ad->eqs);
    memset(ad, 0, sizeof(*ad));
}

int tl_ad_find_var(const TlAD *ad, const char *name) {
    if (!ad || !name) return -1;
    for (size_t i = 0; i < ad->n_vars; i++)
        if (strcmp(ad->vars[i].name, name) == 0) return (int)i;
    return -1;
}

int tl_ad_add_var(TlAD *ad, const char *name, int rank, const int *shape,
                  int requires_grad) {
    if (!ad || !name) return -1;
    if (tl_ad_find_var(ad, name) >= 0) {
        ad->ok = 0;
        snprintf(ad->err, sizeof(ad->err), "duplicate var '%s'", name);
        return -1;
    }
    if (ad->n_vars >= ad->cap_vars) {
        ad->cap_vars = ad->cap_vars ? ad->cap_vars * 2 : 8;
        ad->vars = (TlADVar*)realloc(ad->vars, ad->cap_vars * sizeof(TlADVar));
    }
    TlADVar *v = &ad->vars[ad->n_vars++];
    memset(v, 0, sizeof(*v));
    v->name = strdup(name);
    v->val = tl_tensor_create(rank, shape);
    v->grad = tl_tensor_create(rank, shape);
    v->requires_grad = requires_grad;
    v->derived = 0;
    return (int)(ad->n_vars - 1);
}

/* ---- AD capability guard ----
 * The AD engine evaluates REF/NUM/BIN/FUNC plus root-level PROJ (max=/avg=).
 * Anything else previously SILENTLY evaluated to nothing (LHS stayed zeroed) —
 * the silent-wrong-answer bug class. Reject unsupported constructs at LOAD
 * time with a clear error instead. */

static const char *tl_ad_validate_expr(const TlExpr *e, int is_root) {
    if (!e) return NULL;
    switch (e->kind) {
        case 0: { /* REF: no slices, no virtual indices */
            for (TlIdx *cur = e->u.ref.idx; cur; cur = cur->r) {
                if (cur->is_slice)  return "slices (lo:hi) not supported in AD equations";
                if (cur->is_virtual) return "virtual indices (*name) not supported in AD equations";
            }
            return NULL;
        }
        case 2: {
            const char *r = tl_ad_validate_expr(e->u.bin.l, 0);
            if (r) return r;
            return tl_ad_validate_expr(e->u.bin.r, 0);
        }
        case 3: return tl_ad_validate_expr(e->u.call.arg, 0);
        case 4: /* PROJ: allowed only as the whole RHS */
            if (!is_root) return "max=/avg= supported only as the entire RHS of an equation";
            return tl_ad_validate_expr(e->u.unu.child, 0);
        case 5: return "concat(...) not supported in AD equations";
        default: return NULL;
    }
}

static const char *tl_ad_validate_eq(const TlStmt *eq) {
    for (TlIdx *cur = eq->lhs_idx; cur; cur = cur->r) {
        if (cur->is_slice)   return "slices (lo:hi) not supported on an equation LHS";
        if (cur->is_virtual) return "virtual indices (*name) not supported on an equation LHS";
    }
    return tl_ad_validate_expr(eq->rhs, 1);
}

int tl_ad_add_equation(TlAD *ad, const TlStmt *eq) {
    if (!ad || !eq || eq->kind != TL_STMT_EQUATION) return 0;
    const char *bad = tl_ad_validate_eq(eq);
    if (bad) {
        ad->ok = 0;
        snprintf(ad->err, sizeof(ad->err), "equation '%s': %s",
                 eq->lhs_name ? eq->lhs_name : "?", bad);
        return 0;
    }
    if (ad->n_eqs >= ad->cap_eqs) {
        ad->cap_eqs = ad->cap_eqs ? ad->cap_eqs * 2 : 8;
        ad->eqs = (TlStmt*)realloc(ad->eqs, ad->cap_eqs * sizeof(TlStmt));
    }
    TlStmt *s = &ad->eqs[ad->n_eqs++];
    memset(s, 0, sizeof(*s));
    s->kind = TL_STMT_EQUATION;
    s->lhs_name = eq->lhs_name ? strdup(eq->lhs_name) : NULL;
    s->lhs_idx = tl_ad_idx_copy(eq->lhs_idx);
    s->n_lhs_idx = eq->n_lhs_idx;
    s->rhs = tl_ad_expr_copy(eq->rhs);
    return 1;
}

int tl_ad_load(TlAD *ad, const TlProgram *prog) {
    if (!ad || !prog || !prog->ok) return 0;
    for (size_t i = 0; i < prog->n_stmts; i++)
        if (prog->stmts[i].kind == TL_STMT_EQUATION)
            if (!tl_ad_add_equation(ad, &prog->stmts[i])) return 0;
    return 1;
}

/* ---- index binding + resolution ---- */

typedef struct { const char *name; int val; } TlIdxBind;

static int tl_ad_bind_find(const TlIdxBind *b, int n, const char *name, int *out) {
    for (int i = 0; i < n; i++)
        if (strcmp(b[i].name, name) == 0) { *out = b[i].val; return 1; }
    return 0;
}

static int tl_ad_idx_eval(const TlIdx *x, const TlIdxBind *b, int n, int *out) {
    if (!x) return 0;
    if (x->is_const) { *out = x->cval; return 1; }
    if (x->is_var && x->vname) {
        if (tl_ad_bind_find(b, n, x->vname, out)) return 1;
        return 0; /* unbound */
    }
    if (x->op) {
        int lv, rv;
        if (!tl_ad_idx_eval(x->l, b, n, &lv)) return 0;
        if (!tl_ad_idx_eval(x->r, b, n, &rv)) return 0;
        switch (x->op) {
            case '+': *out = lv + rv; return 1;
            case '-': *out = lv - rv; return 1;
            case '*': *out = lv * rv; return 1;
            case '/': *out = rv ? lv / rv : 0; return 1;
        }
    }
    return 0; /* slice / virtual unsupported in AD */
}

/* ---- expression evaluation + backward ---- */

static float tl_ad_apply_fn(const char *name, float a) {
    if (strcmp(name, "step") == 0) return a > 0.0f ? 1.0f : 0.0f;
    if (strcmp(name, "sigmoid") == 0) return 1.0f / (1.0f + expf(-a));
    if (strcmp(name, "relu") == 0) return a > 0.0f ? a : 0.0f;
    if (strcmp(name, "tanh") == 0) return tanhf(a);
    if (strcmp(name, "exp") == 0) return expf(a);
    if (strcmp(name, "ln") == 0) return logf(a);
    return a;
}

static float tl_ad_fn_deriv(const char *name, float a) {
    if (strcmp(name, "step") == 0) return 0.0f;
    if (strcmp(name, "sigmoid") == 0) { float s = 1.0f / (1.0f + expf(-a)); return s * (1.0f - s); }
    if (strcmp(name, "relu") == 0) return a > 0.0f ? 1.0f : 0.0f;
    if (strcmp(name, "tanh") == 0) { float t = tanhf(a); return 1.0f - t * t; }
    if (strcmp(name, "exp") == 0) return expf(a);
    if (strcmp(name, "ln") == 0) return a != 0.0f ? 1.0f / a : 0.0f;
    return 1.0f;
}

static int tl_ad_expr_eval(const TlExpr *e, const TlAD *ad, const TlIdxBind *b,
                           int n, float *out) {
    if (!e) return 0;
    switch (e->kind) {
        case 0: { /* REF */
            int vi = tl_ad_find_var(ad, e->u.ref.name);
            if (vi < 0) return 0;
            const TL_Tensor *t = &ad->vars[vi].val;
            int idx[8];
            TlIdx *cur = e->u.ref.idx;
            for (size_t i = 0; i < e->u.ref.n_idx && cur; i++) {
                if (!tl_ad_idx_eval(cur, b, n, &idx[i])) return 0;
                cur = cur->r;
            }
            *out = tl_tensor_get(t, idx);
            return 1;
        }
        case 1: *out = (float)e->u.num; return 1;
        case 2: {
            float lv, rv;
            if (!tl_ad_expr_eval(e->u.bin.l, ad, b, n, &lv)) return 0;
            if (!tl_ad_expr_eval(e->u.bin.r, ad, b, n, &rv)) return 0;
            switch (e->u.bin.op) {
                case '+': *out = lv + rv; return 1;
                case '-': *out = lv - rv; return 1;
                case '*': *out = lv * rv; return 1;
                case '/': *out = rv != 0.0f ? lv / rv : 0.0f; return 1;
            }
            return 0;
        }
        case 3: {
            float av;
            if (!tl_ad_expr_eval(e->u.call.arg, ad, b, n, &av)) return 0;
            *out = tl_ad_apply_fn(e->u.call.name, av);
            return 1;
        }
        default: return 0; /* PROJ / MULTI unsupported in AD */
    }
}

static void tl_ad_expr_backward(const TlExpr *e, const TlAD *ad, const TlIdxBind *b,
                                int n, float g) {
    if (!e || g == 0.0f) return;
    switch (e->kind) {
        case 0: { /* REF */
            int vi = tl_ad_find_var(ad, e->u.ref.name);
            if (vi < 0) return;
            TL_Tensor *gt = &ad->vars[vi].grad;
            int idx[8];
            TlIdx *cur = e->u.ref.idx;
            for (size_t i = 0; i < e->u.ref.n_idx && cur; i++) {
                if (!tl_ad_idx_eval(cur, b, n, &idx[i])) return;
                cur = cur->r;
            }
            float curg = tl_tensor_get(gt, idx);
            tl_tensor_set(gt, idx, curg + g);
            return;
        }
        case 1: return; /* NUM */
        case 2: {
            float lv, rv;
            tl_ad_expr_eval(e->u.bin.l, ad, b, n, &lv);
            tl_ad_expr_eval(e->u.bin.r, ad, b, n, &rv);
            switch (e->u.bin.op) {
                case '+':
                    tl_ad_expr_backward(e->u.bin.l, ad, b, n, g);
                    tl_ad_expr_backward(e->u.bin.r, ad, b, n, g);
                    break;
                case '-':
                    tl_ad_expr_backward(e->u.bin.l, ad, b, n, g);
                    tl_ad_expr_backward(e->u.bin.r, ad, b, n, -g);
                    break;
                case '*':
                    tl_ad_expr_backward(e->u.bin.l, ad, b, n, g * rv);
                    tl_ad_expr_backward(e->u.bin.r, ad, b, n, g * lv);
                    break;
                case '/':
                    if (rv != 0.0f) {
                        tl_ad_expr_backward(e->u.bin.l, ad, b, n, g / rv);
                        tl_ad_expr_backward(e->u.bin.r, ad, b, n, -g * lv / (rv * rv));
                    }
                    break;
            }
            return;
        }
        case 3: {
            float av;
            tl_ad_expr_eval(e->u.call.arg, ad, b, n, &av);
            float d = tl_ad_fn_deriv(e->u.call.name, av);
            tl_ad_expr_backward(e->u.call.arg, ad, b, n, g * d);
            return;
        }
        default: return;
    }
}

/* ---- collect tensor refs in an expression ---- */

static void tl_ad_collect_refs(const TlExpr *e, const TlExpr **refs, int *n, int cap) {
    if (!e || *n >= cap) return;
    switch (e->kind) {
        case 0: refs[(*n)++] = e; break;
        case 2:
            tl_ad_collect_refs(e->u.bin.l, refs, n, cap);
            tl_ad_collect_refs(e->u.bin.r, refs, n, cap);
            break;
        case 3: tl_ad_collect_refs(e->u.call.arg, refs, n, cap); break;
        case 4: tl_ad_collect_refs(e->u.unu.child, refs, n, cap); break;
        case 5:
            for (size_t i = 0; i < e->u.multi.n_args; i++)
                tl_ad_collect_refs(&e->u.multi.args[i], refs, n, cap);
            break;
        default: break;
    }
}

/* Range (dimension) of an index name: from the LHS tensor first, then the
 * first RHS ref that uses it. */
static int tl_ad_idx_range(const TlAD *ad, const TlExpr *const *refs, int n_refs,
                           const char *name, const TlStmt *eq) {
    TlIdx *cur = eq->lhs_idx;
    for (size_t i = 0; i < eq->n_lhs_idx && cur; i++) {
        if (cur->is_var && cur->vname && strcmp(cur->vname, name) == 0) {
            int vi = tl_ad_find_var(ad, eq->lhs_name);
            if (vi >= 0 && i < (size_t)ad->vars[vi].val.rank)
                return ad->vars[vi].val.shape[i];
        }
        cur = cur->r;
    }
    for (int r = 0; r < n_refs; r++) {
        const TlExpr *ref = refs[r];
        int vi = tl_ad_find_var(ad, ref->u.ref.name);
        if (vi < 0) continue;
        TlIdx *c = ref->u.ref.idx;
        for (size_t i = 0; i < ref->u.ref.n_idx && c; i++) {
            if (c->is_var && c->vname && strcmp(c->vname, name) == 0) {
                if (i < (size_t)ad->vars[vi].val.rank)
                    return ad->vars[vi].val.shape[i];
            }
            c = c->r;
        }
    }
    return 0;
}

/* ---- enumeration over index combinations ---- */

typedef struct { const char *name; int range; } TlIdxDim;

static void tl_ad_enum(TlIdxDim *dims, int n, int pos, TlIdxBind *b, int *b_n,
                       void (*cb)(TlIdxBind *b, int n, void *ud), void *ud) {
    if (pos == n) { cb(b, *b_n, ud); return; }
    for (int v = 0; v < dims[pos].range; v++) {
        b[*b_n].name = dims[pos].name;
        b[*b_n].val = v;
        (*b_n)++;
        tl_ad_enum(dims, n, pos + 1, b, b_n, cb, ud);
        (*b_n)--;
    }
}

/* ---- max=/avg= projection (TL_EXPR_PROJ at equation root) ----
 * Forward: Y[lhs...] = MAX or AVG of the child expression over ALL
 * combinations of the contracted indices (instead of summing them).
 * Backward: avg distributes the incoming gradient uniformly over every
 * combination (g / #combos); max routes it entirely to the argmax
 * combination (ties route to the FIRST argmax — a documented limitation). */

typedef struct {
    const TlAD *ad;
    const TlExpr *child;
    TlADVar *lhs;
    const char *lhs_names[8];
    int lhs_ranges[8];
    int n_lhs;
    const char *con_names[16];
    int con_ranges[16];
    int n_con;
    int which;   /* 0 = max, 1 = avg */
} TlProjFwdCtx;

static void tl_ad_proj_fwd_cb(TlIdxBind *b, int n, void *ud) {
    TlProjFwdCtx *c = (TlProjFwdCtx*)ud;
    int idx[8];
    for (int i = 0; i < c->n_lhs; i++)
        if (!tl_ad_bind_find(b, n, c->lhs_names[i], &idx[i])) return;
    long total = 1;
    for (int k = 0; k < c->n_con; k++) total *= c->con_ranges[k];
    float best = -FLT_MAX;
    double acc = 0.0;
    long count = 0;
    for (long t = 0; t < total; t++) {
        TlIdxBind bb[24];
        int bn = n;
        memcpy(bb, b, (size_t)n * sizeof(TlIdxBind));
        long rem = t;
        for (int k = c->n_con - 1; k >= 0; k--) {
            bb[bn].name = c->con_names[k];
            bb[bn].val = (int)(rem % c->con_ranges[k]);
            bn++;
            rem /= c->con_ranges[k];
        }
        float v;
        if (!tl_ad_expr_eval(c->child, c->ad, bb, bn, &v)) return;
        if (c->which == 0) { if (v > best) best = v; }
        else acc += v;
        count++;
    }
    float out = (c->which == 0) ? best : (count > 0 ? (float)(acc / (double)count) : 0.0f);
    tl_tensor_set(&c->lhs->val, idx, out);
}

/* ---- forward ---- */

typedef struct {
    const TlAD *ad;
    const TlStmt *eq;
    TlADVar *lhs;
    const char *lhs_names[8];
    int n_lhs;
} TlAdFwdCtx;

static void tl_ad_fwd_cb(TlIdxBind *b, int n, void *ud) {
    TlAdFwdCtx *c = (TlAdFwdCtx*)ud;
    float val;
    if (!tl_ad_expr_eval(c->eq->rhs, c->ad, b, n, &val)) return;
    int idx[8];
    for (int i = 0; i < c->n_lhs; i++)
        if (!tl_ad_bind_find(b, n, c->lhs_names[i], &idx[i])) return;
    float cur = tl_tensor_get(&c->lhs->val, idx);
    tl_tensor_set(&c->lhs->val, idx, cur + val);
}

int tl_ad_forward(TlAD *ad) {
    if (!ad || !ad->ok) return 0;
    for (size_t ei = 0; ei < ad->n_eqs; ei++) {
        const TlStmt *eq = &ad->eqs[ei];
        int lhs_vi = tl_ad_find_var(ad, eq->lhs_name);
        if (lhs_vi < 0) {
            ad->ok = 0;
            snprintf(ad->err, sizeof(ad->err), "forward: unknown lhs '%s'", eq->lhs_name);
            return 0;
        }
        TlADVar *lhs = &ad->vars[lhs_vi];

        const TlExpr *refs[32]; int n_refs = 0;
        tl_ad_collect_refs(eq->rhs, refs, &n_refs, 32);

        /* LHS index names */
        const char *lhs_names[8]; int n_lhs = 0;
        TlIdx *cur = eq->lhs_idx;
        for (size_t i = 0; i < eq->n_lhs_idx && cur; i++) {
            if (cur->is_var && cur->vname) lhs_names[n_lhs++] = cur->vname;
            cur = cur->r;
        }

        /* contracted index names = RHS names not in LHS names */
        const char *con_names[16]; int n_con = 0;
        for (int r = 0; r < n_refs; r++) {
            TlIdx *c = refs[r]->u.ref.idx;
            for (size_t i = 0; i < refs[r]->u.ref.n_idx && c; i++) {
                if (c->is_var && c->vname) {
                    int in_lhs = 0;
                    for (int k = 0; k < n_lhs; k++)
                        if (strcmp(c->vname, lhs_names[k]) == 0) { in_lhs = 1; break; }
                    if (!in_lhs) {
                        int dup = 0;
                        for (int k = 0; k < n_con; k++)
                            if (strcmp(c->vname, con_names[k]) == 0) { dup = 1; break; }
                        if (!dup) con_names[n_con++] = c->vname;
                    }
                }
                c = c->r;
            }
        }

        /* ranges */
        TlIdxDim all_dims[24]; int n_all = 0;
        for (int i = 0; i < n_lhs; i++) {
            all_dims[n_all].name = lhs_names[i];
            all_dims[n_all].range = tl_ad_idx_range(ad, refs, n_refs, lhs_names[i], eq);
            n_all++;
        }
        for (int i = 0; i < n_con; i++) {
            all_dims[n_all].name = con_names[i];
            all_dims[n_all].range = tl_ad_idx_range(ad, refs, n_refs, con_names[i], eq);
            n_all++;
        }

        tl_tensor_zero(&lhs->val);
        TlIdxBind bind[24]; int b_n = 0;
        if (eq->rhs->kind == 4) { /* max=/avg= projection: enumerate LHS only */
            TlProjFwdCtx pctx;
            pctx.ad = ad;
            pctx.child = eq->rhs->u.unu.child;
            pctx.lhs = lhs;
            pctx.which = eq->rhs->u.unu.which;
            pctx.n_lhs = n_lhs;
            for (int i = 0; i < n_lhs; i++) {
                pctx.lhs_names[i] = lhs_names[i];
                pctx.lhs_ranges[i] = all_dims[i].range;
            }
            pctx.n_con = n_con;
            for (int i = 0; i < n_con; i++) {
                pctx.con_names[i] = con_names[i];
                pctx.con_ranges[i] = all_dims[n_lhs + i].range;
            }
            TlIdxDim lhs_dims[8];
            int n_ld = n_lhs < 8 ? n_lhs : 8;
            for (int i = 0; i < n_ld; i++) {
                lhs_dims[i].name = lhs_names[i];
                lhs_dims[i].range = all_dims[i].range;
            }
            tl_ad_enum(lhs_dims, n_ld, 0, bind, &b_n, tl_ad_proj_fwd_cb, &pctx);
        } else {
            TlAdFwdCtx fctx;
            fctx.ad = ad;
            fctx.eq = eq;
            fctx.lhs = lhs;
            for (int i = 0; i < n_lhs; i++) fctx.lhs_names[i] = lhs_names[i];
            fctx.n_lhs = n_lhs;
            tl_ad_enum(all_dims, n_all, 0, bind, &b_n, tl_ad_fwd_cb, &fctx);
        }
    }
    return 1;
}

/* ---- backward ---- */

typedef struct {
    const TlAD *ad;
    const TlExpr *child;
    const TlADVar *lhs;
    const char *lhs_names[8];
    int n_lhs;
    const char *con_names[16];
    int con_ranges[16];
    int n_con;
    int which;   /* 0 = max, 1 = avg */
} TlProjBwdCtx;

static void tl_ad_proj_bwd_cb(TlIdxBind *b, int n, void *ud) {
    TlProjBwdCtx *c = (TlProjBwdCtx*)ud;
    int idx[8];
    for (int i = 0; i < c->n_lhs; i++)
        if (!tl_ad_bind_find(b, n, c->lhs_names[i], &idx[i])) return;
    float g = tl_tensor_get(&c->lhs->grad, idx);
    if (g == 0.0f) return;
    long total = 1;
    for (int k = 0; k < c->n_con; k++) total *= c->con_ranges[k];
    if (c->which == 1) { /* avg: uniform split across all combos */
        if (total <= 0) return;
        float gg = g / (float)total;
        for (long t = 0; t < total; t++) {
            TlIdxBind bb[24];
            int bn = n;
            memcpy(bb, b, (size_t)n * sizeof(TlIdxBind));
            long rem = t;
            for (int k = c->n_con - 1; k >= 0; k--) {
                bb[bn].name = c->con_names[k];
                bb[bn].val = (int)(rem % c->con_ranges[k]);
                bn++;
                rem /= c->con_ranges[k];
            }
            tl_ad_expr_backward(c->child, c->ad, bb, bn, gg);
        }
    } else { /* max: route the whole gradient to the argmax combo */
        long argt = -1;
        float best = -FLT_MAX;
        for (long t = 0; t < total; t++) {
            TlIdxBind bb[24];
            int bn = n;
            memcpy(bb, b, (size_t)n * sizeof(TlIdxBind));
            long rem = t;
            for (int k = c->n_con - 1; k >= 0; k--) {
                bb[bn].name = c->con_names[k];
                bb[bn].val = (int)(rem % c->con_ranges[k]);
                bn++;
                rem /= c->con_ranges[k];
            }
            float v;
            if (!tl_ad_expr_eval(c->child, c->ad, bb, bn, &v)) continue;
            if (v > best) { best = v; argt = t; }
        }
        if (argt >= 0) {
            TlIdxBind bb[24];
            int bn = n;
            memcpy(bb, b, (size_t)n * sizeof(TlIdxBind));
            long rem = argt;
            for (int k = c->n_con - 1; k >= 0; k--) {
                bb[bn].name = c->con_names[k];
                bb[bn].val = (int)(rem % c->con_ranges[k]);
                bn++;
                rem /= c->con_ranges[k];
            }
            tl_ad_expr_backward(c->child, c->ad, bb, bn, g);
        }
    }
}

typedef struct {
    const TlAD *ad;
    const TlStmt *eq;
    const TlADVar *lhs;
    const char *lhs_names[8];
    int n_lhs;
} TlAdBwdCtx;

static void tl_ad_bwd_cb(TlIdxBind *b, int n, void *ud) {
    TlAdBwdCtx *c = (TlAdBwdCtx*)ud;
    int idx[8];
    for (int i = 0; i < c->n_lhs; i++)
        if (!tl_ad_bind_find(b, n, c->lhs_names[i], &idx[i])) return;
    float g = tl_tensor_get(&c->lhs->grad, idx);
    if (g == 0.0f) return;
    tl_ad_expr_backward(c->eq->rhs, c->ad, b, n, g);
}

int tl_ad_backward(TlAD *ad, const char *loss_name) {
    if (!ad || !ad->ok) return 0;
    int loss_vi = tl_ad_find_var(ad, loss_name);
    if (loss_vi < 0) {
        ad->ok = 0;
        snprintf(ad->err, sizeof(ad->err), "backward: unknown loss '%s'", loss_name);
        return 0;
    }
    /* zero all grads, then seed the loss gradient with 1s */
    for (size_t i = 0; i < ad->n_vars; i++)
        tl_tensor_zero(&ad->vars[i].grad);
    tl_tensor_fill(&ad->vars[loss_vi].grad, 1.0f);

    /* process equations in reverse */
    for (size_t ei = ad->n_eqs; ei-- > 0; ) {
        const TlStmt *eq = &ad->eqs[ei];
        int lhs_vi = tl_ad_find_var(ad, eq->lhs_name);
        if (lhs_vi < 0) continue;
        const TlADVar *lhs = &ad->vars[lhs_vi];

        const TlExpr *refs[32]; int n_refs = 0;
        tl_ad_collect_refs(eq->rhs, refs, &n_refs, 32);

        const char *lhs_names[8]; int n_lhs = 0;
        TlIdx *cur = eq->lhs_idx;
        for (size_t i = 0; i < eq->n_lhs_idx && cur; i++) {
            if (cur->is_var && cur->vname) lhs_names[n_lhs++] = cur->vname;
            cur = cur->r;
        }

        const char *con_names[16]; int n_con = 0;
        for (int r = 0; r < n_refs; r++) {
            TlIdx *c = refs[r]->u.ref.idx;
            for (size_t i = 0; i < refs[r]->u.ref.n_idx && c; i++) {
                if (c->is_var && c->vname) {
                    int in_lhs = 0;
                    for (int k = 0; k < n_lhs; k++)
                        if (strcmp(c->vname, lhs_names[k]) == 0) { in_lhs = 1; break; }
                    if (!in_lhs) {
                        int dup = 0;
                        for (int k = 0; k < n_con; k++)
                            if (strcmp(c->vname, con_names[k]) == 0) { dup = 1; break; }
                        if (!dup) con_names[n_con++] = c->vname;
                    }
                }
                c = c->r;
            }
        }

        TlIdxDim all_dims[24]; int n_all = 0;
        for (int i = 0; i < n_lhs; i++) {
            all_dims[n_all].name = lhs_names[i];
            all_dims[n_all].range = tl_ad_idx_range(ad, refs, n_refs, lhs_names[i], eq);
            n_all++;
        }
        for (int i = 0; i < n_con; i++) {
            all_dims[n_all].name = con_names[i];
            all_dims[n_all].range = tl_ad_idx_range(ad, refs, n_refs, con_names[i], eq);
            n_all++;
        }

        TlIdxBind bind[24]; int b_n = 0;
        if (eq->rhs->kind == 4) { /* max=/avg= projection: enumerate LHS only */
            TlProjBwdCtx pctx;
            pctx.ad = ad;
            pctx.child = eq->rhs->u.unu.child;
            pctx.lhs = lhs;
            pctx.which = eq->rhs->u.unu.which;
            pctx.n_lhs = n_lhs;
            for (int i = 0; i < n_lhs; i++) pctx.lhs_names[i] = lhs_names[i];
            pctx.n_con = n_con;
            for (int i = 0; i < n_con; i++) {
                pctx.con_names[i] = con_names[i];
                pctx.con_ranges[i] = all_dims[n_lhs + i].range;
            }
            TlIdxDim lhs_dims[8];
            int n_ld = n_lhs < 8 ? n_lhs : 8;
            for (int i = 0; i < n_ld; i++) {
                lhs_dims[i].name = lhs_names[i];
                lhs_dims[i].range = all_dims[i].range;
            }
            tl_ad_enum(lhs_dims, n_ld, 0, bind, &b_n, tl_ad_proj_bwd_cb, &pctx);
        } else {
            TlAdBwdCtx bctx;
            bctx.ad = ad;
            bctx.eq = eq;
            bctx.lhs = lhs;
            for (int i = 0; i < n_lhs; i++) bctx.lhs_names[i] = lhs_names[i];
            bctx.n_lhs = n_lhs;
            tl_ad_enum(all_dims, n_all, 0, bind, &b_n, tl_ad_bwd_cb, &bctx);
        }
    }
    return 1;
}

void tl_ad_zero_grad(TlAD *ad) {
    if (!ad) return;
    for (size_t i = 0; i < ad->n_vars; i++)
        tl_tensor_zero(&ad->vars[i].grad);
}

void tl_ad_sgd_step(TlAD *ad, float lr) {
    if (!ad) return;
    for (size_t i = 0; i < ad->n_vars; i++) {
        TlADVar *v = &ad->vars[i];
        if (!v->requires_grad) continue;
        size_t n = tl_tensor_size(&v->val);
        for (size_t k = 0; k < n; k++)
            v->val.data[k] -= lr * v->grad.data[k];
    }
}

TL_Tensor tl_predicate_invent(const TL_Tensor *EmbR, const TL_Tensor *Emb,
                              float thresh) {
    int R = EmbR->shape[0], D = EmbR->shape[1], N = Emb->shape[0];
    int shape[3] = {R, N, N};
    TL_Tensor out = tl_tensor_create(3, shape);
    for (int r = 0; r < R; r++)
        for (int x = 0; x < N; x++)
            for (int y = 0; y < N; y++) {
                float acc = 0.0f;
                for (int i = 0; i < D; i++)
                    for (int j = 0; j < D; j++) {
                        int idxR[3] = {r, i, j};
                        int idxX[2] = {x, i};
                        int idxY[2] = {y, j};
                        acc += tl_tensor_get(EmbR, idxR) *
                               tl_tensor_get(Emb, idxX) *
                               tl_tensor_get(Emb, idxY);
                    }
                int idx[3] = {r, x, y};
                tl_tensor_set(&out, idx, acc >= thresh ? 1.0f : 0.0f);
            }
    return out;
}

/* ======================================================================== */
/* Program persistence (KbCache on-disk support)                            */
/* ======================================================================== */

#define TL_PROG_MAGIC 0x4342564Bu  /* "KBVC" */

static int tl_pwrite_u32(FILE *f, uint32_t v) {
    return fwrite(&v, sizeof(v), 1, f) == 1;
}
static int tl_pwrite_i32(FILE *f, int32_t v) {
    return fwrite(&v, sizeof(v), 1, f) == 1;
}
static int tl_pwrite_i64(FILE *f, int64_t v) {
    return fwrite(&v, sizeof(v), 1, f) == 1;
}
static int tl_pwrite_str(FILE *f, const char *s) {
    uint32_t len = s ? (uint32_t)strlen(s) : 0xFFFFFFFFu;
    if (!tl_pwrite_u32(f, len)) return 0;
    if (len > 0 && len != 0xFFFFFFFFu)
        return fwrite(s, 1, len, f) == len;
    return 1;
}
static int tl_pread_u32(FILE *f, uint32_t *v) {
    return fread(v, sizeof(*v), 1, f) == 1;
}
static int tl_pread_i32(FILE *f, int32_t *v) {
    return fread(v, sizeof(*v), 1, f) == 1;
}
static int tl_pread_i64(FILE *f, int64_t v) {
    return fread(&v, sizeof(v), 1, f) == 1;
}
static int tl_pread_str(FILE *f, char **out) {
    uint32_t len;
    if (!tl_pread_u32(f, &len)) return 0;
    if (len == 0xFFFFFFFFu) { *out = NULL; return 1; }
    char *buf = (char*)malloc(len + 1);
    if (!buf) return 0;
    if (fread(buf, 1, len, f) != len) { free(buf); return 0; }
    buf[len] = '\0';
    *out = buf;
    return 1;
}

/* Save a TlProgram to a binary file. Returns 1 on success, 0 on failure.
 * Only TL_STMT_FACT and TL_STMT_RULE statements are supported; any other
 * statement kind causes the save to fail (return 0), so the caller
 * re-parses. Strings are written inline and re-interned on load. */
static int tl_program_save(const TlProgram *prog, const char *path) {
    if (!prog || !path) return 0;
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int ok = 1;
    do {
        if (!tl_pwrite_u32(f, TL_PROG_MAGIC)) { ok = 0; break; }
        if (!tl_pwrite_u32(f, 1u)) { ok = 0; break; }          /* version */
        if (!tl_pwrite_str(f, prog->err)) { ok = 0; break; }
        if (!tl_pwrite_u32(f, (uint32_t)prog->n_stmts)) { ok = 0; break; }
        for (size_t i = 0; i < prog->n_stmts; i++) {
            const TlStmt *s = &prog->stmts[i];
            if (s->kind != TL_STMT_FACT && s->kind != TL_STMT_RULE) {
                ok = 0; break;   /* can't serialize other kinds */
            }
            if (!tl_pwrite_u32(f, (uint32_t)s->kind)) { ok = 0; break; }
            if (!tl_pwrite_i32(f, (int32_t)s->neg)) { ok = 0; break; }
            if (!tl_pwrite_str(f, s->name)) { ok = 0; break; }
            if (!tl_pwrite_u32(f, (uint32_t)s->n_args)) { ok = 0; break; }
            for (size_t j = 0; j < s->n_args; j++) {
                if (!tl_pwrite_i32(f, (int32_t)s->args[j].is_var)) { ok = 0; break; }
                if (!tl_pwrite_str(f, s->args[j].name)) { ok = 0; break; }
            }
            if (!ok) break;
            if (s->kind == TL_STMT_RULE) {
                if (!tl_pwrite_u32(f, (uint32_t)s->n_body)) { ok = 0; break; }
                for (size_t j = 0; j < s->n_body; j++) {
                    const TlLit *lit = &s->body[j];
                    if (!tl_pwrite_str(f, lit->name)) { ok = 0; break; }
                    if (!tl_pwrite_i32(f, (int32_t)lit->neg)) { ok = 0; break; }
                    if (!tl_pwrite_u32(f, (uint32_t)lit->n_args)) { ok = 0; break; }
                    for (size_t k = 0; k < lit->n_args; k++) {
                        if (!tl_pwrite_i32(f, (int32_t)lit->args[k].is_var)) { ok = 0; break; }
                        if (!tl_pwrite_str(f, lit->args[k].name)) { ok = 0; break; }
                    }
                    if (!ok) break;
                }
            } else {
                if (!tl_pwrite_u32(f, 0u)) { ok = 0; break; }  /* n_body = 0 */
            }
            if (!ok) break;
        }
    } while (0);
    fclose(f);
    return ok;
}

/* Load a TlProgram from a binary file previously saved by tl_program_save.
 * Returns 1 on success, 0 on failure. The loaded program's strings are
 * interned into prog->strs; free with tl_program_free(). */
static int tl_program_load(TlProgram *prog, const char *path) {
    if (!prog || !path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int ok = 1;
    uint32_t magic, version;
    do {
        memset(prog, 0, sizeof(*prog));
        prog->ok = 1;
        prog->strs.data = NULL; prog->strs.n = 0; prog->strs.cap = 0;
        if (!tl_pread_u32(f, &magic)) { ok = 0; break; }
        if (magic != TL_PROG_MAGIC) { ok = 0; break; }
        if (!tl_pread_u32(f, &version)) { ok = 0; break; }
        if (version != 1u) { ok = 0; break; }
        /* Read err into a temp buffer, then copy into prog->err. */
        {
            char *err_buf = NULL;
            if (!tl_pread_str(f, &err_buf)) { ok = 0; break; }
            if (err_buf) {
                snprintf(prog->err, sizeof(prog->err), "%s", err_buf);
                free(err_buf);
            }
        }
        uint32_t n_stmts;
        if (!tl_pread_u32(f, &n_stmts)) { ok = 0; break; }
        prog->stmts = (TlStmt*)malloc((n_stmts ? n_stmts : 1) * sizeof(TlStmt));
        if (!prog->stmts) { ok = 0; break; }
        prog->n_stmts = n_stmts;
        for (size_t i = 0; i < n_stmts; i++) {
            TlStmt *s = &prog->stmts[i];
            memset(s, 0, sizeof(*s));
            uint32_t kind;
            if (!tl_pread_u32(f, &kind)) { ok = 0; break; }
            s->kind = (TlStmtKind)kind;
            int32_t neg;
            if (!tl_pread_i32(f, &neg)) { ok = 0; break; }
            s->neg = (int)neg;
            char *name = NULL;
            if (!tl_pread_str(f, &name)) { ok = 0; break; }
            s->name = name ? tl_str_arena_intern(&prog->strs, name, strlen(name)) : NULL;
            free(name);
            uint32_t n_args;
            if (!tl_pread_u32(f, &n_args)) { ok = 0; break; }
            s->n_args = n_args;
            s->args = (TlArg*)malloc((n_args ? n_args : 1) * sizeof(TlArg));
            if (!s->args) { ok = 0; break; }
            for (size_t j = 0; j < n_args; j++) {
                int32_t is_var;
                if (!tl_pread_i32(f, &is_var)) { ok = 0; break; }
                s->args[j].is_var = (int)is_var;
                char *an = NULL;
                if (!tl_pread_str(f, &an)) { ok = 0; break; }
                s->args[j].name = an ? tl_str_arena_intern(&prog->strs, an, strlen(an)) : NULL;
                free(an);
                if (!ok) break;
            }
            if (!ok) break;
            if (s->kind == TL_STMT_RULE) {
                uint32_t n_body;
                if (!tl_pread_u32(f, &n_body)) { ok = 0; break; }
                s->n_body = n_body;
                s->body = (TlLit*)malloc((n_body ? n_body : 1) * sizeof(TlLit));
                if (!s->body) { ok = 0; break; }
                for (size_t j = 0; j < n_body; j++) {
                    TlLit *lit = &s->body[j];
                    memset(lit, 0, sizeof(*lit));
                    char *ln = NULL;
                    if (!tl_pread_str(f, &ln)) { ok = 0; break; }
                    lit->name = ln ? tl_str_arena_intern(&prog->strs, ln, strlen(ln)) : NULL;
                    free(ln);
                    int32_t lneg;
                    if (!tl_pread_i32(f, &lneg)) { ok = 0; break; }
                    lit->neg = (int)lneg;
                    uint32_t ln_args;
                    if (!tl_pread_u32(f, &ln_args)) { ok = 0; break; }
                    lit->n_args = ln_args;
                    lit->args = (TlArg*)malloc((ln_args ? ln_args : 1) * sizeof(TlArg));
                    if (!lit->args) { ok = 0; break; }
                    for (size_t k = 0; k < ln_args; k++) {
                        int32_t is_var;
                        if (!tl_pread_i32(f, &is_var)) { ok = 0; break; }
                        lit->args[k].is_var = (int)is_var;
                        char *an = NULL;
                        if (!tl_pread_str(f, &an)) { ok = 0; break; }
                        lit->args[k].name = an ? tl_str_arena_intern(&prog->strs, an, strlen(an)) : NULL;
                        free(an);
                        if (!ok) break;
                    }
                    if (!ok) break;
                }
            } else {
                s->n_body = 0;
                s->body = NULL;
            }
            if (!ok) break;
        }
    } while (0);
    fclose(f);
    if (!ok) {
        tl_program_free(prog);
        memset(prog, 0, sizeof(*prog));
    }
    return ok;
}

#endif /* TL_LANG_IMPLEMENTATION */

#endif /* TL_LANG_H */
