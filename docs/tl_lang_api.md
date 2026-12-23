# `tl_lang.h` — Tensor Logic Language API Reference

**Date:** 2026-11-30
**Created:** 2026-11-30
**Revised:** 2026-11-30


**File:** `include/tl_lang.h`  
**Paper:** Domingos, "Tensor Logic: The Language of AI" (arXiv:2510.12269), §3.1–§3.2  
**Builds on:** `include/tensor_logic.h` (the validated math engine)  
**Acceptance tests:** `src/tl_lang_test.c` (222/222 PASS) — Target 1 (Parser + AST §3.1) + Target 2 (Forward Chaining §3.2) + Target 3 (Backward Chaining §3.2) + Target 4 (Autodiff §3.3) + Target 5 (Learning Engine §3.3) + Target 6 (Embedding-Space Engine §5, engine in `tensor_logic.h`) + Target 7 (AI Paradigms §4) + Target 8 validation (projections + AD guard)
**Implementation macro:** Define `TL_LANG_IMPLEMENTATION` in exactly one translation unit. The header also requires `TENSOR_LOGIC_IMPLEMENTATION` since it includes `tensor_logic.h`.

```c
#define TENSOR_LOGIC_IMPLEMENTATION
#define TL_LANG_IMPLEMENTATION
#include "tl_lang.h"
```

**Direct compile** (no raylib, no premake — standalone per `docs/memory/lessons_critical.md`):

```bat
gcc -g -O0 -Wall -Wextra -Isrc -Iinclude -o bin/Debug/tl_lang_test.exe src/tl_lang_test.c -lm
```

---

## Purpose

Implements the Tensor Logic **language layer** (paper §3.1–§3.3) on top of the math engine. This is Target 1 through Target 5 of the [TL Parser Program](../evals/current/TL_Parser_Program.md): a tokenizer, a recursive-descent parser producing an AST, tensor/file I/O, a Datalog-style knowledge base with a **forward-chaining** interpreter that runs to a **fixpoint** and a **backward-chaining** query engine (tabling, §3.2), a **reverse-mode autodiff engine** over parsed tensor equations (§3.3), and a **learning engine** (§3.3) that learns unset weight tensors, invents predicates by thresholding Tucker factors, and backprops through structure. The acceptance suite also covers Target 6 (embedding-space reasoning engine, implemented in `tensor_logic.h`) and Target 7 (AI paradigms — MLP, GNN, attention, kernel machine, Bayesian network — as pure TL programs).

The math (dense cores, bilinear joins, einsums, temperature, denoising, program-structured learning) lives in `tensor_logic.h`. This header provides the **language** that makes that math usable: a user writes equations, facts, rules, and queries as text, and this library parses them and executes them.

---

## Grammar Reference

The full language grammar (paper §3.1), all parsed into the AST:

```
program   := (equation | fact | rule | query | assignment)*
equation  := tensor '=' expr '.'                    ← computed tensor
fact      := relation '(' args ')' '.'             ← sparse Boolean tensor
rule      := relation '(' vars ')' '<-' body '.'   ← Datalog rule
query     := tensor '?'                            ← evaluate tensor
assignment := tensor '=' tensor '.'               ← alias/copy

expr      := term (('+'|'-'|'*'|'/') term)*        ← arithmetic/join
term      := tensor | number | function '(' expr ')' | '(' expr ')'
tensor    := name '[' indexlist ']'                ← bracketed (tensor)
            | name '(' arglist ')'                 ← parenthesized (Boolean)

index     := term | NUMBER | IDENT | IDENT '+' NUMBER | NUMBER ':' NUMBER | '*' IDENT
indexlist := index (',' index)*
arglist   := term (',' term)*
body      := literal (',' literal)*
literal   := relation '(' arglist ')'
```

**Syntactic sugar** (all lowered into the AST):

- **Juxtaposition** = implicit multiplication: `W[i] X[i]` is parsed as `W[i] * X[i]` (a product/einsum join). The lexer does _not_ advance past the token before `parse_term` sees it (see `lessons_standard.md` — the Aug 15 fix).
- **Normalization functions** as unary calls: `step(...)`, `sigmoid(...)`, `relu(...)`, `tanh(...)`, `softmax(...)`, `exp(...)`, `ln(...)`.
- **Concatenation**: `concat(a, b, c)` → multi-arg function node.
- **Alternate projections** via `max=` and `avg=` (lexed as `TL_TOK_MAX_EQ` / `TL_TOK_AVG_EQ`). The prefix wraps the WHOLE remaining RHS expression in a `TL_EXPR_PROJ` node (`u.unu.which`: 0 = max, 1 = avg). Implemented in the AD engine (Aug 23, 2026): instead of SUMMING over the contracted indices, take the MAX or AVG across them; see the Autodiff section. Only supported as the entire RHS of an equation.
- **Slices** `X[4:8]` use `:` (`TL_TOK_COLON`).
- **Index expressions** `X[i+1]`, `X[t-1]`, `X[i*t]` support `+`, `-`, `*`, `/` inside brackets via the `TlIdx` tree (binary op with `l`/`r` children, or slice with `lo`/`hi`).
- **Virtual indices** `X[i,*t]` — the `*` prefix on an identifier inside brackets marks a virtual/shared index.
- **Negation** `!` (`TL_TOK_BANG`).

---

## Token Reference

Every `TlTokenKind` produced by the lexer:

| Token constant    | Source text              | Line / col tracked | Purpose                                                                                                                                                                               |
| ----------------- | ------------------------ | ------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `TL_TOK_EOF`      | (end of string)          | yes (line, col)    | Terminates token stream; `tl_lex` always emits one                                                                                                                                    |
| `TL_TOK_IDENT`    | `[A-Za-z_][A-Za-z0-9_]*` | yes                | Identifier / tensor name / relation / constant. Also matched for `max`/`avg` prefix (upgraded to `MAX_EQ`/`AVG_EQ` if followed by `=`)                                                |
| `TL_TOK_NUMBER`   | `[0-9.]+`                | yes                | Integer or float literal. Used as `TL_EXPR_NUM` or constant index                                                                                                                     |
| `TL_TOK_STRING`   | `"..."`                  | yes                | File path literal for `file`/`text` I/O statements                                                                                                                                    |
| `TL_TOK_ASSIGN`   | `=`                      | yes                | Equation assignment (tensor = expr)                                                                                                                                                   |
| `TL_TOK_RULE`     | `<-`                     | yes                | Datalog rule head ← body                                                                                                                                                              |
| `TL_TOK_LPAREN`   | `(`                      | yes                | Grouping in expressions; arg list for Boolean literals/rules                                                                                                                          |
| `TL_TOK_RPAREN`   | `)`                      | yes                | Close paren                                                                                                                                                                           |
| `TL_TOK_LBRACK`   | `[`                      | yes                | Open index list on tensor reference                                                                                                                                                   |
| `TL_TOK_RBRACK`   | `]`                      | yes                | Close index list                                                                                                                                                                      |
| `TL_TOK_COMMA`    | `,`                      | yes                | Separator in arg lists, index lists, body literals                                                                                                                                    |
| `TL_TOK_DOT`      | `.`                      | yes                | Statement terminator (required for facts/rules/equations; optional for queries via `patch_tl.py`)                                                                                     |
| `TL_TOK_QUESTION` | `?`                      | yes                | Query suffix: `relation(args)?` or `tensor?`                                                                                                                                          |
| `TL_TOK_COLON`    | `:`                      | yes                | Slice separator: `X[4:8]`                                                                                                                                                             |
| `TL_TOK_PLUS`     | `+`                      | yes                | Addition / index arithmetic                                                                                                                                                           |
| `TL_TOK_MINUS`    | `-`                      | yes                | Subtraction / index arithmetic                                                                                                                                                        |
| `TL_TOK_STAR`     | `*`                      | yes                | Multiplication / implicit join product / virtual-index marker (`*t` inside brackets)                                                                                                  |
| `TL_TOK_SLASH`    | `/`                      | yes                | Division / index arithmetic (expression-level `/` fixed Aug 22, 2026: was silently parsed as `*`)                                                                                     |
| `TL_TOK_CARET`    | `^`                      | yes                | Token exists but (as of this writing) is not consumed by the parser's expression grammar — reserved for future projection syntax                                                      |
| `TL_TOK_BANG`     | `!`                      | yes                | Explicit negation (strong negation) — `!P(a,b).` facts, `!Q(x) <- body.` heads, `R(x) <- !Q(x).` body literals; contradiction scan via `tl_kb_contradictions` (Phase B1, Tests 42-46) |
| `TL_TOK_MAX_EQ`   | `max=`                   | yes                | Alternate projection (max-pooling) — parsed into `TL_EXPR_PROJ`, evaluated by the AD engine                                                                                           |
| `TL_TOK_AVG_EQ`   | `avg=`                   | yes                | Alternate projection (average-pooling) — parsed into `TL_EXPR_PROJ`, evaluated by the AD engine                                                                                       |

**Lexer error cases** (line 390–480 of `tl_lang.h`): an unterminated string, or any character that is not alphanumeric, underscore, or a recognized operator, produces a `"line %zu col %zu: unexpected character"` error and `tl_lex` returns `-1`.

---

## Statement Kinds (`TlStmtKind`)

| Kind               | Syntax                                   | AST fields populated                                                           | Test            |
| ------------------ | ---------------------------------------- | ------------------------------------------------------------------------------ | --------------- |
| `TL_STMT_FACT`     | `r(a,b).`                                | `name`, `args` (`n_args`), `args[].is_var=1` (marked constant at KB-load time) | Test 2, Test 10 |
| `TL_STMT_RULE`     | `r(x,y) <- body.`                        | `name`, `args` (head), `body` (`n_body`), `body[].args`                        | Test 3, Test 10 |
| `TL_STMT_EQUATION` | `lhs[i] = rhs.` or `r(a,b) = expr.`      | `lhs_name`, `lhs_idx` (`n_lhs_idx`), `rhs`                                     | Test 4          |
| `TL_STMT_QUERY`    | `r(a,b)?` or `Y?`                        | `name`, `args` (`n_args`)                                                      | Test 5          |
| `TL_STMT_READ`     | `T = file "path".` or `T = text "path".` | `lhs_name`, `read_kind` (`TL_READ_TENSOR`/`TL_READ_TEXT`), `path`              | Tests 8-9       |
| `TL_STMT_WRITE`    | `file "path" = T.`                       | `path`, `lhs_name` (the tensor name), `read_kind=0`                            | Test 8          |

---

## Expression Kinds (`TlExpr.kind`)

| Kind constant   | Value | Syntax                                      | Union member used                           |
| --------------- | ----- | ------------------------------------------- | ------------------------------------------- |
| `TL_EXPR_REF`   | 0     | `W[i,j]`, `r(a,b)`, `W`                     | `u.ref` (name, idx, args)                   |
| `TL_EXPR_NUM`   | 1     | `3.14`, `42`                                | `u.num`                                     |
| `TL_EXPR_BIN`   | 2     | `a + b`, `W X` (juxtaposition → `*`)        | `u.bin` (l, r, op: `'+'`/`'-'`/`'*'`/`'/'`) |
| `TL_EXPR_FUNC`  | 3     | `step(...)`, `sigmoid(...)`, `softmax(...)` | `u.call` (name, arg)                        |
| `TL_EXPR_PROJ`  | 4     | `max=...`, `avg=...`                        | `u.unu` (child, which)                      |
| `TL_EXPR_MULTI` | 5     | `concat(a, b)`                              | `u.multi` (args, n_args, fn)                |

---

## Type Inventory

### `TlToken` — lexer output

```c
typedef struct {
    TlTokenKind kind;
    const char *text;    /* pointer into source (NOT NUL-terminated!) */
    size_t      len;     /* length of text */
    size_t      line;    /* 1-based */
    size_t      col;     /* 1-based */
} TlToken;
```

**Note:** `text` is a slice into the original source string — do not treat it as NUL-terminated. Use `len` to copy/extract.

### `TlArg` — one argument (fact, rule head, or rule body literal)

```c
typedef struct {
    int         is_var;    /* 1 = variable, 0 = constant symbol */
    const char *name;      /* interned symbol name */
} TlArg;
```

At parse time, all identifiers start as `is_var = 1`. The **KB loader** (`tl_kb_load`, line 1442) re-tags them: identifiers starting with an uppercase letter (`A`–`Z`) are marked `is_var = 0` (constant); everything else stays `is_var = 1` (variable). This follows the Datalog/Prolog convention (paper §2.1).

### `TlIdx` — index expression inside brackets

```c
typedef struct TlIdx {
    int          op;        /* 0=none, '+', '-', '*', '/' */
    int          is_const;  /* constant index value */
    int          cval;
    int          is_var;    /* variable index */
    const char * vname;
    int          is_virtual;/* *vname  (virtual index) */
    int          is_slice;  /* lo:hi slice */
    struct TlIdx *lo, *hi;  /* slice bounds (NULL = open) */
    struct TlIdx *l, *r;    /* binop operands */
} TlIdx;
```

This is a recursive tree node: a plain atom (`4`, `i`, `*t`), a binary-op (`i+1`), or a slice (`4:8`). Indices are linked into a flat list via the `r` pointer (see `parse_expr` line 717-745).

### `TlExpr` — right-hand-side expression node

```c
typedef struct TlExpr {
    int kind;
    union {
        struct { const char *name; TlIdx *idx; size_t n_idx;
                 const TlArg *args; size_t n_args; } ref;   /* 0 */
        double num;                                          /* 1 */
        struct { TlExpr *l, *r; int op; } bin;               /* 2 */
        struct { const char *name; TlExpr *arg; } call;      /* 3 */
        struct { TlExpr *child; int which; } unu;            /* 4 */
        struct { TlExpr *args; size_t n_args; const char *fn; } multi; /* 5 */
    } u;
} TlExpr;
```

### `TlStmt` — one parsed statement

```c
typedef struct {
    TlStmtKind kind;
    const char *name;      /* FACT/RULE/QUERY: predicate name */
    TlArg      *args;      /*  n_args: head/literal args */
    size_t      n_args;
    TlLit      *body;      /* RULE: body literals */
    size_t      n_body;
    const char *lhs_name;  /* EQUATION: LHS tensor name */
    TlIdx      *lhs_idx;   /* EQUATION: LHS index tree */
    size_t      n_lhs_idx;
    TlExpr     *rhs;       /* EQUATION: RHS expression */
    TlReadKind  read_kind; /* READ: TL_READ_TENSOR / TL_READ_TEXT */
    char       *path;      /* READ/WRITE: malloc'd path copy */
} TlStmt;
```

### `TlProgram` — a parsed program (array of statements)

```c
typedef struct {
    TlStmt    *stmts;
    size_t     n_stmts, cap;
    TlStrArena strs;         /* interned symbols (owns all names/paths) */
    int        ok;           /* 1 if parse succeeded */
    char       err[256];     /* error message if !ok */
    size_t     err_line, err_col;
} TlProgram;
```

### `TlStrArena` — string interning

```c
typedef struct { char **data; size_t n, cap; } TlStrArena;
```

Owns all symbol strings for a parsed program (or a loaded KB). All `name`/`vname`/`path` pointers in the AST point into this arena's strings.

---

## Function Reference

### Lexer — `tl_lex`

```c
int tl_lex(const char *src, TlToken **out_tokens, int *out_count,
           char *err, size_t err_cap);
```

Tokenizes `src`. Returns `0` on success (fills `*out_tokens` with a `malloc`'d array, caller frees with `free()`), `-1` on a lexical error (stores human-readable message in `err`). The token array always ends with a `TL_TOK_EOF` token. The count includes the EOF token.

**Test:** Test 1 — `Parent(Bob, Charlie).` → 8 tokens (IDENT, LPAREN, IDENT, COMMA, IDENT, RPAREN, DOT, EOF). `a @ b` → returns -1 (rejects `@`).

### Parser — `tl_parse`

```c
TlProgram tl_parse(const char *src);
```

Tokenizes then parses `src` into a `TlProgram`. Check `tl_program_ok()` before using. On error, `prog.ok = 0`, `prog.err` holds the message, and `err_line`/`err_col` pinpoint the location.

**Test:** Tests 2-7 — facts, rules, equations (with bracket indices and `step` function call), queries, multi-statement programs, and two error cases (missing dot, bad character).

### Parser lifecycle — `tl_program_ok`, `tl_program_error`, `tl_program_error_line/col`

```c
int        tl_program_ok(const TlProgram *prog);
const char *tl_program_error(const TlProgram *prog);
size_t     tl_program_error_line(const TlProgram *prog);
size_t     tl_program_error_col(const TlProgram *prog);
```

### AST freeing — `tl_program_free`, `tl_stmt_free`, `tl_expr_free`, `tl_idx_free`

```c
void tl_program_free(TlProgram *prog);
void tl_stmt_free(TlStmt *s);
void tl_expr_free(TlExpr *e);   /* recursive */
void tl_idx_free(TlIdx *x);     /* recursive */
```

These free the `malloc`'d sub-structures. **Caveat:** `tl_program_free` does **not** free `args` arrays or RHS expressions or `lhs_idx` trees — it only frees `stmts[].args[i].name` is NOT freed (interned), `path` is freed, and `body` arrays + their `args` are freed. The caller should call `tl_expr_free`/`tl_idx_free` on RHS/index trees before `tl_program_free` if they want full cleanup. This is a known incompleteness — see the `#ifdef TL_LANG_IMPLEMENTATION` `tl_program_free` (line 1105) which frees `args`, `path`, and `body`, but leaves `rhs` and `lhs_idx` unfreed.

**Test:** every test calls `tl_program_free` after use.

### File I/O — `tl_file_read_all`, `tl_tensor_write_file`, `tl_tensor_read_file`, `tl_text_to_bool_tensor`

```c
char *tl_file_read_all(const char *path);                    /* → malloc'd string; caller frees */
int   tl_tensor_write_file(const char *path, const TL_Tensor *t); /* → 1 ok, 0 fail */
int   tl_tensor_read_file(const *path, TL_Tensor *out);    /* → 1 ok; caller tl_tensor_free */
int   tl_text_to_bool_tensor(const char *path, TL_Tensor *out);  /* → 1 */
```

The **text→Boolean matrix** format (paper §3.1): reads a text file, tokenizes on whitespace/punctuation, builds a `(n_tokens × n_unique_words)` dense matrix where `M[position, word] = 1.0`. The position index is the token's slot in the stream; the word index is first-occurrence order in a global dictionary.

**Test:** Test 8 — writes a 3×2 tensor, reads it back, checks shape and 3 specific values. Test 9 — `"Alice loves Bob"` → 3×3 matrix with `M(0,Alice)`, `M(1,loves)`, `M(2,Bob)` all 1.0.

### Knowledge Base — `tl_kb_*`

#### `tl_kb_init`

```c
void tl_kb_init(TlKB *kb);
```

Zero-initializes the KB. Sets `ok = 1`, `max_iter = 0` (unlimited passes).

#### `tl_kb_load`

```c
void tl_kb_load(TlKB *kb, const TlProgram *prog);
```

Copies all `TL_STMT_FACT` and `TL_STMT_RULE` statements from a parsed program into the KB. **Equations, queries, and file I/O statements are ignored** by the KB loader — queries are handled by Target 3 (backward chaining, `tl_kb_query`). During load, arguments are re-tagged as constant (uppercase) or variable (lowercase). Sets `kb->ok = 0` + `kb->err` on a malformed fact (empty argument name).

**Test:** Test 10-12 — all check `kb.ok` after load.

#### `tl_kb_forward` (the fixpoint engine)

```c
int tl_kb_forward(TlKB *kb);
```

**Runs forward chaining until fixpoint.** Returns the number of passes executed, or `-1` on error (kb->ok=0).

**The algorithm (line 1502-1523):**

```
pass = 0
loop:
    any_new = 0
    for each rule R in kb:
        tl_rule_apply_rec(kb, R, body_pos=0, fresh_bindings, &any_new)
    if any_new > 0:
        pass += 1
        loop                         # facts grew → need another pass
    else:
        break                         # ← FIXPOINT: no new facts → stop
    if pass > 1_000_000: return -1   # safety cap
```

**A fixpoint** is the point where applying all rules produces **no new facts** — `f(KB) = KB`. Because new facts are immediately visible to later rules within the same pass (the KB is read live from `kb->rels[r].facts`), and because `tl_fact_add_unique` rejects duplicates, the fact set grows monotonically and is bounded — so the loop is **guaranteed to terminate**. The return value tells you how many passes it took.

**Test:** Test 10 — `passes > 0` (it took at least 1 pass to derive Ancestor facts from Parent facts). Test 12 — the _second_ call to `tl_kb_forward` returns exactly `0` (already at fixpoint → no-op), proving idempotency/deduplication.

#### `tl_rule_apply_rec` (internal backtracking join — line 1378)

Not a public API, but it's the core of forward chaining:

```c
static void tl_rule_apply_rec(TlKB *kb, const TlRule *rule, size_t pos,
                              TlBind *b, int *any_new)
```

This is a **depth-first backtracking search** over the rule's body literals:

1. If `pos == rule->n_body` (all body literals matched), extract the head from the bindings and add it as a new fact (via `tl_fact_add_unique`). If it's genuinely new, `(*any_new)++`.
2. Otherwise, take `body[pos]`, find the relation in the KB, and iterate over every fact of that relation:
   - Save the current binding environment (`TlBind saved = *b`)
   - Try to unify the body literal against this fact (`tl_literal_matches`) — this binds variables or checks constants
   - If unification succeeds, recurse to `pos + 1` with the updated bindings
   - **Backtrack:** restore `saved` bindings before trying the next fact (`*b = saved`)

This explores the full cross-product of fact matches across body literals, pruning branches where bindings conflict.

#### `tl_kb_match`

```c
const TlFact **tl_kb_match(const TlKB *kb, const char *rel,
                           const char *const *pattern, size_t n_args,
                           size_t *out_n);
```

Returns a `malloc`'d array of pointers to matching facts (caller `free()`s the array; facts remain owned by the KB). `pattern` entries that are `NULL` are wildcards. If `pattern == NULL`, all facts of the relation match. Returns `NULL` if the relation doesn't exist.

**Test:** Test 10 — `tl_kb_match(&kb, "Ancestor", {"Alice", NULL}, 2, &n)` → 3 facts (Alice→Bob, Alice→Charlie, Alice→Dana). `tl_kb_match(&kb, "Parent", NULL, 0, &n)` → 3 facts. Test 12 — `tl_kb_match(&kb, "Ancestor", {"P0", NULL}, 2, &n)` → 7 facts.

#### `TlFact`, `TlRelation`, `TlRule`, `TlKB`

```c
typedef struct { const char **args; size_t n_args; int derived; } TlFact;
typedef struct { const char *name; TlFact *facts; size_t n_facts, cap_facts; } TlRelation;
typedef struct { const char *name; TlArg *args; size_t n_args; TlLit *body; size_t n_body; } TlRule;
typedef struct { /* ...see header line 287... */ } TlKB;
```

`TlFact::derived` is `1` for facts added by a rule (vs. `0` for base facts loaded from the program). `TlKB::max_iter` caps passes (0 = unlimited); `kb->ok` is the state flag; `kb->err[256]` holds error messages.

#### `tl_kb_free`

```c
void tl_kb_free(TlKB *kb);
```

Frees all relations, facts, rules, body args, and interned strings.

**Test:** every KB test calls `tl_kb_free` + `tl_program_free`.

### Backward Chaining — `tl_kb_query`, `tl_query_result_free`, `tl_kb_query_bool` (Target 3, §3.2)

```c
typedef struct {
    const char **args;   /* n_args values (constants + bound variables) */
    size_t       n_args;
} TlAnswer;

typedef struct {
    TlAnswer *answers;
    size_t    n_answers, cap_answers;
    int       ok;        /* 1 if the query evaluated without error */
    char      err[256];
} TlQueryResult;

TlQueryResult tl_kb_query(TlKB *kb, const char *rel,
                          const char *const *pattern, size_t n_args);
void tl_query_result_free(TlQueryResult *res);
int  tl_kb_query_bool(TlKB *kb, const char *rel,
                      const char *const *pattern, size_t n_args);
```

**`tl_kb_query`** is the query-driven recursive evaluator (paper §3.2). `pattern[i] == NULL` means an unbound variable (we want its value); non-NULL means a constant to match. It returns a `TlQueryResult` with one `TlAnswer` per satisfying assignment; each answer's `args[]` holds the full argument tuple. The result is computed from the KB's facts and rules **directly** — no need to run `tl_kb_forward` first.

**The algorithm (tabling + fixpoint):**

- A **tabling table** (`TlSubgoal` array) memoizes each distinct subgoal `(rel, pattern)` and its accumulated answers. Two subgoals are identical iff relation and pattern match position-by-position (`NULL == NULL`, constants equal).
- The root subgoal is created from the query. Then a **fixpoint loop** iterates: for each subgoal, `tl_eval_subgoal` matches base facts and applies every rule whose head relation matches, unifying the rule head with the subgoal pattern and solving the body via `tl_solve_body` (a backtracking join over body literals, threading a `TlBind` environment).
- Answers are **deduplicated** (`tl_subgoal_add_answer`), so recursive rules (e.g. `Ancestor(x,z) <- Ancestor(x,y), Ancestor(y,z)`) terminate: the answer set is finite and grows monotonically. A safety cap (1,000,000 passes) guards against pathological cases.
- **Datalog safety** is preserved: a head variable that is not ground (bound in the body) is not derived as a constant.

**`tl_kb_query_bool`** is a convenience: returns 1 if the query has at least one answer (True), 0 otherwise (False or error).

**Tests:** Test 13 — `Ancestor(Alice, x)` → exactly `{Bob, Charlie, Dana}`; ground queries `Ancestor(Alice, Charlie)`/`Ancestor(Alice, Dana)` → True; `Ancestor(Dana, Alice)` → False (directionality). Test 14 — unknown relation and no-matching-fact queries return empty (not an error). Test 15 — backward chaining on a fresh KB agrees with forward chaining: all 6 forward-derived Ancestor facts are answerable backward.

### Explicit Negation — TruthEngine Phase B1 (Aug 28, 2026)

The Datalog KB gained **strong negation** for the truth engine. These extend `tl_lang.h` only; `tl_lang.h` never knows the truth engine exists.

**Syntax:** `!` prefix on a fact, rule head, or body literal. `!P(a,b).` asserts an explicitly negated fact (TRUE only because asserted — never by default). `!Q(x) <- P(x).` derives negated head facts. `R(x) <- !Q(x).` joins over negated facts. `P` and `!P` may coexist; that coexistence IS the contradiction signal.

**The `neg` flag** is threaded through the AST (`TlStmt`, `TlLit`), KB structures (`TlFact`, `TlRelation`, `TlRule`), and tabling (`TlSubgoal`). `tl_kb_load` deduplicates base facts (including negated ones). Positive/negated facts form two disjoint spaces: a positive literal matches only positive facts, a `!`-literal matches only negated facts.

```c
/* Like tl_kb_match, but selects positive (want_neg=0) or explicitly
 * negated (want_neg=1) facts. tl_kb_match is match_neg with want_neg=0. */
const TlFact **tl_kb_match_neg(const TlKB *kb, const char *rel,
                               const char *const *pattern, size_t n_args,
                               int want_neg, size_t *out_n);

/* Query over explicitly negated facts/rules (want_neg=1) or positive ones
 * (want_neg=0). tl_kb_query is query_neg with want_neg=0. */
TlQueryResult tl_kb_query_neg(TlKB *kb, const char *rel,
                              const char *const *pattern, size_t n_args,
                              int want_neg);

/* Convenience negation variants of tl_kb_query_bool. */
int tl_kb_query_bool_neg(TlKB *kb, const char *rel,
                         const char *const *pattern, size_t n_args,
                         int want_neg);

/* Contradiction scan: reports every (P, !P) coexistence — the same
 * relation and argument tuple present both positively and as an explicitly
 * negated fact. This is the Contrary Facts / Falsehood signal the truth
 * engine consumes. Returns the total count (may exceed cap). */
typedef struct {
    const char     *rel;      /* relation symbol (interned in the KB) */
    const char *const *args;  /* KB-owned argument array of the negated fact */
    size_t          n_args;
} TlContradiction;

size_t tl_kb_contradictions(const TlKB *kb, TlContradiction *out, size_t cap);
```

**Tests:** Test 42 — parse `!P(a,b).` (fact neg flag), `Q(x) <- !P(x).` (body literal neg flag, head positive), `!Q(x) <- P(x).` (head neg flag). Test 43 — load `P(a,b). !P(a,b). !P(a,b). P(b,c).`: positive match = 2 (deduped), negated match = 1 (deduped). Test 44 — forward chaining: `!Q(x) <- P(x)` + `P(a),P(b)` derives 2 negated Q; `R(x) <- !Q(x)` derives 2 R via the negated-body join; no positive Q derived. Test 45 — contradiction primitive: `K(a,b). !K(a,b). K(b,c). !K(d,e).` → 1 contradiction with correct rel/args; clean corpus → 0. Test 46 — backward: `tl_kb_query_neg` over the negated rule head returns 2 answers; positive query sees none; negated ground query true, positive ground false. Total: 24 new checks (suite 280/280 PASS).

**Not implemented (deferrable):** stratified negation-as-failure in rule bodies (`!atom` = succeeds iff atom not provable). This is reserved for follow-up if the Phase A/B benchmark shows explicit negation + C-side completeness scans don't cover the injected outpoints. Strong negation is the right primitive for a truth engine because it distinguishes "false" from "unknown".

---

## Autodiff Engine — `tl_ad_*` (Target 4, §3.3)

The paper's §3.3 claim: _"the gradient of a tensor logic program is also a tensor logic program."_ The AD engine is a **reverse-mode autodiff** over parsed TL equations:

- **forward** executes each equation in order (products are einsum joins; indices not on the LHS are summed);
- **backward** propagates gradients from a loss tensor through the equations in reverse, accumulating into each variable's `grad`;
- **binary operators** `+ - * /` all work in forward AND backward (division has the analytic quotient-rule gradient). **Fixed (Aug 22, 2026):** the parser previously mapped `/` to `*` — a silent wrong-answer bug found by the Target 7 Bayes-net test (`Post = QE / PE` computed `QE * PE`);
- univariate nonlinearities (`step`/`sigmoid`/`relu`/`tanh`/`exp`/`ln`) have analytic derivatives. **Softmax** needs no engine support: it decomposes into pure TL equations — `E = exp(S); Z[p] = E[p,r]; C = E[p,r] / Z[p]` (exp → sum-by-contraction → divide) — validated by Test 30 (attention forward pass, rows sum to 1);
- **alternate projections** (`Y[j] = max= W[i,j].` / `avg=`, Aug 23, 2026): when an equation's RHS root is a `TL_EXPR_PROJ` node, forward evaluates the child over ALL combinations of the contracted indices and takes the MAX (or AVG) instead of accumulating a sum; backward routes the gradient uniformly over every combination (avg: `g / #combos`) or entirely to the argmax combination (max; ties route to the FIRST argmax — documented limitation);
- **capability guard** (`tl_ad_add_equation`, Aug 23, 2026): equations containing constructs the AD engine cannot evaluate are REJECTED AT LOAD TIME with a clear `ad->err` message instead of silently evaluating to nothing (the old silent-zero behavior was the silent-wrong-answer bug class). Rejected: slices (`lo:hi`), virtual indices (`*name`), `concat(...)`, and `max=`/`avg=` anywhere except as the whole RHS;
- `tl_ad_sgd_step` is the SGD optimizer as a registered procedural attachment (paper §3.1 allows procedural attachment).

```c
/* A named tensor variable. */
typedef struct {
    char       *name;           /* owned copy */
    TL_Tensor   val;            /* current value */
    TL_Tensor   grad;           /* accumulated gradient (same shape as val) */
    int         requires_grad;  /* 1 = updated by the SGD step */
    int         derived;        /* 1 = computed by an equation (not user data) */
} TlADVar;

typedef struct {
    TlADVar    *vars;           /* owned array */
    size_t      n_vars, cap_vars;
    TlStmt     *eqs;            /* owned deep copies of TL_STMT_EQUATION statements */
    size_t      n_eqs, cap_eqs;
    int         ok;             /* state flag */
    char        err[256];
} TlAD;

void tl_ad_init(TlAD *ad);
void tl_ad_free(TlAD *ad);
int  tl_ad_add_var(TlAD *ad, const char *name, int rank, const int *shape,
                   int requires_grad);      /* rank 0 = scalar, shape may be NULL */
int  tl_ad_find_var(const TlAD *ad, const char *name);
int  tl_ad_add_equation(TlAD *ad, const TlStmt *eq);  /* deep-copied */
int  tl_ad_load(TlAD *ad, const TlProgram *prog);     /* loads all TL_STMT_EQUATION */
int  tl_ad_forward(TlAD *ad);
int  tl_ad_backward(TlAD *ad, const char *loss_name); /* loss grad seeded with 1s */
void tl_ad_zero_grad(TlAD *ad);
void tl_ad_sgd_step(TlAD *ad, float lr);
```

**Usage pattern (trains a parsed 1-layer perceptron on AND, Test 19):**

```c
TlAD ad; tl_ad_init(&ad);
tl_ad_add_var(&ad, "W1", 0, NULL, 1);   /* requires_grad = 1 */
tl_ad_add_var(&ad, "X", 0, NULL, 0);    /* data */
/* ... parse "Z = W1 V1 + W2 V2 + B.  Out = sigmoid(Z).  Loss = (Out - T)^2." */
tl_ad_load(&ad, &p);
tl_ad_forward(&ad);
tl_ad_backward(&ad, "Loss");
tl_ad_sgd_step(&ad, lr);
```

**Semantics:**

- `tl_ad_backward("Loss")` fills `tl_tensor_fill(loss.grad, 1.0f)` first (loss gradient = 1s), then iterates equations in reverse, seeding each RHS reference's accumulated gradient via the chain rule. Products split gradients by the product rule (`d(l*r)/dl = r`, `d(l*r)/dr = l`); nested `+`/`-`/`*`/`/` and function calls propagate analytically.
- The einsum contraction (indices summed out) is handled naturally: the enumerator iterates over all LHS + contracted indices, so gradients accumulate over every contribution.
- `tl_ad_sgd_step` updates only variables with `requires_grad`, and is **not** normalized (no projection) — it is the raw paper-§3.3 SGD optimizer (procedural attachment).

**Tests:** Test 16 — `Y[i] = W[i] X[i]` gives `dY/dW = X`, `dY/dX = W` exactly. Test 17 — `Y[i,j] = M[i,k] X[k,j]` gives `dL/dM[i,k] = Σ_j X[k,j]` (exact). Test 18 — a parsed Tucker program `Recon[r,x,y] = EmbR[r,i,j] Emb[x,i] Emb[y,j]` + squared loss matches the hand-coded `tl_prog_backward` (`tensor_logic.h`) with relative error < 1e-4 on both `dEmbR` and `dEmb`. Test 19 — a parsed loss trains a 1-layer sigmoid perceptron to learn AND (all 4 correct, final loss < 0.1).

---

## Learning Engine (Target 5, §3.3)

The Learning Engine layers learning on top of the AD engine. It supports the paper's §3.3 program-structured learning:

- **Learn-by-default**: any tensor created with `requires_grad = 1` is learned from data by the SGD loop; data tensors are `requires_grad = 0`.
- **Predicate invention**: after learning a Tucker decomposition of a boolean database, `tl_predicate_invent` thresholds the reconstructed relation matrix into a Boolean tensor — the invented predicate.
- **Backprop through structure**: different examples route gradients to different equations via mask tensors (Test 22).

```c
/* Returns a Boolean tensor of shape (R, N, N) — the invented predicate.
 * Caller frees with tl_tensor_free. */
TL_Tensor tl_predicate_invent(const TL_Tensor *EmbR, const TL_Tensor *Emb,
                              float thresh);
```

**Usage pattern (predicate invention, Test 21):**

```c
/* Train a Tucker decomposition of the boolean DB (R relations, N entities, D dims). */
/* tl_train_program (tensor_logic.h) learns EmbR (R x D x D) and Emb (N x D). */
TL_Tensor pred = tl_predicate_invent(&EmbR, &Emb, 0.5f);
/* pred[r][x][y] = (Recon[r][x][y] >= thresh) ? 1.0 : 0.0 */
tl_tensor_free(&pred);
```

**Tests:** Test 20 — learn an unset `W`/`B` from data pairs (loss → 0, W→2, B→1). Test 21 — predicate invention (≥ 90% agreement on a 4-entity chain). Test 22 — backprop through structure with masks: each example routes its gradient to one of two independent 1-layer models; both learn their respective slopes and intercepts.

---

## KB Naming Convention (crucial)

> **Uppercase first letter → CONSTANT; lowercase → VARIABLE.**

This is enforced in `tl_kb_load` via `tl_name_is_constant()` (line 1277):

```c
static int tl_name_is_constant(const char *name) {
    return name && name[0] >= 'A' && name[0] <= 'Z';
}
```

So `Parent(Bob, Charlie)` has two constant arguments, while `Ancestor(x, y) <- Parent(x, y)` has two variables. This follows Datalog convention (paper §2.1). In the test suite, `Alice`/`Bob`/`Charlie` are always constants (uppercase), while `x`/`y`/`z` are variables.

---

## Build Wiring Note

`tl_lang_test.c` is **not** wired into `build/premake5.lua` — it is compiled directly via the VS Code task `build tl_lang_test` (`.vscode/tasks.json`, line 97) and debugged via the `Debug TL Lang Test` launch config (`.vscode/launch.json`, line 64). This follows the standalone-target pattern documented in `docs/memory/lessons_critical.md`. A pre-built binary `bin_tl_lang_test.exe` exists in the project root.

---

## Acceptance-Test Cross-Reference

| API area                                                                                | Test(s) in `src/tl_lang_test.c`         | Status |
| --------------------------------------------------------------------------------------- | --------------------------------------- | ------ |
| Tokenizer (all tokens)                                                                  | Test 1 (8 checks)                       | ✅     |
| Fact parse                                                                              | Test 2 (6 checks)                       | ✅     |
| Rule parse + body                                                                       | Test 3 (6 checks)                       | ✅     |
| Equation + bracket indices + `step`                                                     | Test 4 (5 checks)                       | ✅     |
| Query (`?`)                                                                             | Test 5 (4 checks)                       | ✅     |
| Multi-statement program                                                                 | Test 6 (4 checks)                       | ✅     |
| Error handling (missing dot, bad char)                                                  | Test 7 (2 checks)                       | ✅     |
| Tensor file round-trip                                                                  | Test 8 (4 checks)                       | ✅     |
| Text → Boolean matrix                                                                   | Test 9 (6 checks)                       | ✅     |
| Forward chaining (closure, directionality)                                              | Test 10 (10 checks), Test 12 (7 checks) | ✅     |
| Cyclic fixpoint termination                                                             | Test 11 (8 checks)                      | ✅     |
| Backward chaining (Ancestor, ground query)                                              | Test 13 (10 checks)                     | ✅     |
| Backward chaining (no match → empty)                                                    | Test 14 (6 checks)                      | ✅     |
| **Explicit negation (strong negation) — parse/KB/match/forward/backward/contradiction** | **Tests 42-46 (24 checks)**             | **✅** |
| Backward agrees with forward                                                            | Test 15 (4 checks)                      | ✅     |
| Autodiff: elementwise derivative                                                        | Test 16 (8 checks)                      | ✅     |
| Autodiff: matmul derivative                                                             | Test 17 (6 checks)                      | ✅     |
| Autodiff: Tucker grad vs `tl_prog_backward`                                             | Test 18 (8 checks)                      | ✅     |
| Autodiff: parsed loss trains AND perceptron                                             | Test 19 (5 checks)                      | ✅     |
| Learning: learn unset weight tensor                                                     | Test 20 (6 checks)                      | ✅     |
| Learning: predicate invention (Tucker)                                                  | Test 21 (3 checks)                      | ✅     |
| Learning: backprop through structure                                                    | Test 22 (8 checks)                      | ✅     |
| Engine: whole DB as one rank-3 tensor                                                   | Test 23 (6 checks)                      | ✅     |
| Engine: n-ary reduction + sequential decode                                             | Test 24 (8 checks)                      | ✅     |
| Engine: embedded-rule chaining fixpoint                                                 | Test 25 (4 checks)                      | ✅     |
| Engine: per-rule temperature                                                            | Test 26 (6 checks)                      | ✅     |
| Engine: interval denoising at depth 7                                                   | Test 27 (3 checks)                      | ✅     |
| Paradigm MLP (2-layer AND)                                                              | Test 28 (5 checks)                      | ✅     |
| Paradigm GNN (message passing ≥90%)                                                     | Test 29 (4 checks)                      | ✅     |
| Paradigm attention (softmax rows sum to 1)                                              | Test 30 (8 checks)                      | ✅     |
| Paradigm kernel machine (poly ≥90%)                                                     | Test 31 (4 checks)                      | ✅     |
| Paradigm Bayes net (P(Q\|E) vs hand value)                                              | Test 32 (8 checks)                      | ✅     |
| Projection `max=` forward                                                               | Test 33 (7 checks)                      | ✅     |
| Projection `avg=` forward + analytic grad                                               | Test 34 (12 checks)                     | ✅     |
| Projection `max=` backward (argmax routing)                                             | Test 35 (9 checks)                      | ✅     |
| AD guard rejects slice/virtual/concat/nested-proj                                       | Test 36 (8 checks)                      | ✅     |

**Total: 222 checks, all passing, exit code 0.**
