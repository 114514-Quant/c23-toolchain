// p01_expr.c -- recursive-descent interpreter for an integer expression language.
// FEATURES: lang.prog.interpreter lang.func.recursion lang.expr.relational
// MODE: run
// EXIT: 0
// ORACLE: any
//
// The "program" is a fixed list of statements of the form
//   let <name> = <expr>;
//   print <expr>;
// Expressions use + - * / %, unary minus, parentheses, integer literals and
// variables.  The tokenizer, the precedence-climbing parser and the evaluator
// are separate passes; evaluation aborts the whole program with an "error"
// line on division/modulo by zero.

#include <stdio.h>
#include <string.h>

#define MAXVARS 16
#define MAXTOKS 64

typedef enum { T_NUM, T_IDENT, T_PLUS, T_MINUS, T_STAR, T_SLASH, T_PCT,
               T_LP, T_RP, T_SEMI, T_EQ, T_KW_LET, T_KW_PRINT, T_END } TokKind;

typedef struct {
    TokKind kind;
    long num;
    char name[16];
} Token;

typedef struct { char name[16]; long val; } Var;

static Var vars[MAXVARS];
static int nvars;
static int failed;

static void reset_vars(void) { nvars = 0; failed = 0; }

static Var *var_find(const char *name) {
    for (int i = 0; i < nvars; i++)
        if (strcmp(vars[i].name, name) == 0) return &vars[i];
    return 0;
}

static void var_set(const char *name, long val) {
    Var *v = var_find(name);
    if (v) { v->val = val; return; }
    if (nvars == MAXVARS) { failed = 1; return; }
    strcpy(vars[nvars].name, name);
    vars[nvars].val = val;
    nvars++;
}

/* ---- tokenizer ---- */

static int is_digit(char c) { return c >= '0' && c <= '9'; }
static int is_ident0(char c) { return (c >= 'a' && c <= 'z') || c == '_'; }
static int is_ident1(char c) { return is_ident0(c) || is_digit(c); }

static int tokenize(const char *src, Token *out, int max) {
    int n = 0;
    while (*src) {
        if (*src == ' ' || *src == '\t' || *src == '\n') { src++; continue; }
        if (n >= max) return -1;
        Token *t = &out[n];
        if (is_digit(*src)) {
            long v = 0;
            while (is_digit(*src)) { v = v * 10 + (*src - '0'); src++; }
            t->kind = T_NUM; t->num = v;
        } else if (is_ident0(*src)) {
            int i = 0;
            while (is_ident1(*src) && i < 15) t->name[i++] = *src++;
            t->name[i] = 0;
            while (is_ident1(*src)) src++;
            if (strcmp(t->name, "let") == 0) t->kind = T_KW_LET;
            else if (strcmp(t->name, "print") == 0) t->kind = T_KW_PRINT;
            else t->kind = T_IDENT;
        } else {
            switch (*src) {
            case '+': t->kind = T_PLUS; break;
            case '-': t->kind = T_MINUS; break;
            case '*': t->kind = T_STAR; break;
            case '/': t->kind = T_SLASH; break;
            case '%': t->kind = T_PCT; break;
            case '(': t->kind = T_LP; break;
            case ')': t->kind = T_RP; break;
            case ';': t->kind = T_SEMI; break;
            case '=': t->kind = T_EQ; break;
            default: return -1;
            }
            src++;
        }
        n++;
    }
    return n;
}

/* ---- parser + evaluator (combined, precedence climbing) ---- */

typedef struct { Token *toks; int pos, len; } Parser;

static long parse_expr(Parser *p);

static long parse_primary(Parser *p) {
    Token *t = &p->toks[p->pos];
    if (t->kind == T_NUM) { p->pos++; return t->num; }
    if (t->kind == T_IDENT) {
        p->pos++;
        Var *v = var_find(t->name);
        if (!v) { failed = 1; return 0; }
        return v->val;
    }
    if (t->kind == T_LP) {
        p->pos++;
        long v = parse_expr(p);
        if (p->toks[p->pos].kind == T_RP) p->pos++;
        else failed = 1;
        return v;
    }
    if (t->kind == T_MINUS) {
        p->pos++;
        return -parse_primary(p);
    }
    failed = 1;
    return 0;
}

static long parse_term(Parser *p) {
    long v = parse_primary(p);
    while (!failed) {
        TokKind k = p->toks[p->pos].kind;
        if (k != T_STAR && k != T_SLASH && k != T_PCT) break;
        p->pos++;
        long r = parse_primary(p);
        if (failed) break;
        if (k == T_STAR) v = v * r;
        else if (r == 0) { failed = 1; return 0; }
        else if (k == T_SLASH) v = v / r;
        else v = v % r;
    }
    return v;
}

static long parse_expr(Parser *p) {
    long v = parse_term(p);
    while (!failed) {
        TokKind k = p->toks[p->pos].kind;
        if (k != T_PLUS && k != T_MINUS) break;
        p->pos++;
        long r = parse_term(p);
        if (failed) break;
        v = (k == T_PLUS) ? v + r : v - r;
    }
    return v;
}

static void run_line(const char *src) {
    Token toks[MAXTOKS];
    int n = tokenize(src, toks, MAXTOKS);
    if (n <= 0) { printf("tokenize error\n"); return; }
    Parser p = { toks, 0, n };
    if (toks[0].kind == T_KW_LET) {
        p.pos = 1;
        if (toks[1].kind != T_IDENT || toks[2].kind != T_EQ) { printf("syntax error\n"); return; }
        p.pos = 3;
        long v = parse_expr(&p);
        if (!failed) var_set(toks[1].name, v);
    } else if (toks[0].kind == T_IDENT && toks[1].kind == T_EQ) {
        p.pos = 2;
        long v = parse_expr(&p);
        if (!failed) var_set(toks[0].name, v);
    } else if (toks[0].kind == T_KW_PRINT) {
        p.pos = 1;
        long v = parse_expr(&p);
        if (!failed) printf("%ld\n", v);
    } else {
        printf("syntax error\n");
        return;
    }
    if (failed) printf("error\n");
}

int main(void) {
    static const char *prog[] = {
        "let a = 6 * 7 - 2;",
        "print a;",
        "let b = (a + 8) / 4;",
        "print b;",
        "let x = 100;",
        "let y = x * 2 - a;",
        "print y;",
        "print 17 % 5 + 40 / 6;",
        "print -3 + 10 * 2;",
        "print ((1 + 2) * (3 + 4) - 5) % 11;",
        "let n = 1;",
        "let acc = 0;",
        "n = n + 1;",
        "acc = acc + n * n;",
        "n = n + 1;",
        "acc = acc + n * n;",
        "n = n + 1;",
        "acc = acc + n * n;",
        "print acc;",
        "print 1 / 0;",
        "print 5;",
    };
    reset_vars();
    for (unsigned i = 0; i < sizeof(prog) / sizeof(prog[0]); i++) {
        if (failed) break;
        run_line(prog[i]);
    }
    return 0;
}
