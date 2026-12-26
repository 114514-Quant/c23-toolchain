// p04_forth.c -- a small Forth interpreter with user words and control flow.
// FEATURES: lang.prog.interpreter lang.prog.text lang.expr.bitwise
// MODE: run
// EXIT: 0
// ORACLE: any
//
// Words: arithmetic (+ - * / mod), stack ops (dup drop swap over depth),
// comparisons (< > =), bitwise (and or xor), output (.), definitions via
// ": name ... ;", variables via "variable" / @ / !, and if/else/then.
// The script is a fixed string; each "." prints one number per line.

#include <stdio.h>
#include <string.h>

#define STACK_MAX 64
#define MAXWORDS 16
#define MAXBODY 256

typedef struct {
    char name[16];
    const char *body;
    int body_len;
} Word;

static long stack[STACK_MAX];
static int sp;
static long vars[16];
static char var_names[16][16];
static int nvars;
static Word words[MAXWORDS];
static int nwords;

static void push(long v) {
    if (sp >= STACK_MAX) { printf("overflow\n"); sp = -1; }
    else stack[sp++] = v;
}

static long pop(void) {
    if (sp <= 0) { printf("underflow\n"); sp = -1; return 0; }
    return stack[--sp];
}

static int find_word(const char *tok, int len) {
    for (int i = 0; i < nwords; i++)
        if ((int)strlen(words[i].name) == len && strncmp(words[i].name, tok, len) == 0)
            return i;
    return -1;
}

static int var_index(const char *tok, int len) {
    for (int i = 0; i < nvars; i++)
        if ((int)strlen(var_names[i]) == len && strncmp(var_names[i], tok, len) == 0)
            return i;
    if (nvars < 16 && len < 16) {
        memcpy(var_names[nvars], tok, len);
        var_names[nvars][len] = 0;
        return nvars++;
    }
    return 0;
}

/* run tokens in [p, end); returns 1 on success, 0 on error */
static int run_range(const char *p, const char *end);

static int is_space(char c) { return c == ' ' || c == '\n' || c == '\t'; }

/* fetch next token; returns 0 when the range is exhausted */
static int next_tok(const char **p, const char *end, const char **tok, int *len) {
    while (*p < end && is_space(**p)) (*p)++;
    if (*p >= end) return 0;
    *tok = *p;
    while (*p < end && !is_space(**p)) (*p)++;
    *len = (int)(*p - *tok);
    return 1;
}

static int tok_is(const char *tok, int len, const char *word) {
    return (int)strlen(word) == len && strncmp(tok, word, len) == 0;
}

/* find the token index offset of the matching "then" for an "if" at *p */
static int find_then(const char *p, const char *end) {
    const char *q = p, *tok; int len, depth = 0;
    while (next_tok(&q, end, &tok, &len)) {
        if (tok_is(tok, len, "if")) depth++;
        else if (tok_is(tok, len, "then")) {
            if (--depth == 0) return 1;
        }
    }
    return 0;
}

static int run_range(const char *p, const char *end) {
    const char *tok; int len;
    while (next_tok(&p, end, &tok, &len)) {
        if (tok[0] >= '0' && tok[0] <= '9') {
            long v = 0;
            for (int i = 0; i < len; i++) {
                if (tok[i] < '0' || tok[i] > '9') { printf("badnum\n"); return 0; }
                v = v * 10 + (tok[i] - '0');
            }
            push(v);
            if (sp < 0) return 0;
            continue;
        }
        if (tok_is(tok, len, "+")) { long b = pop(), a = pop(); push(a + b); }
        else if (tok_is(tok, len, "-")) { long b = pop(), a = pop(); push(a - b); }
        else if (tok_is(tok, len, "*")) { long b = pop(), a = pop(); push(a * b); }
        else if (tok_is(tok, len, "/")) { long b = pop(), a = pop(); push(b ? a / b : -1); }
        else if (tok_is(tok, len, "mod")) { long b = pop(), a = pop(); push(a % b); }
        else if (tok_is(tok, len, "dup")) { long a = pop(); push(a); push(a); }
        else if (tok_is(tok, len, "drop")) { pop(); }
        else if (tok_is(tok, len, "swap")) { long b = pop(), a = pop(); push(b); push(a); }
        else if (tok_is(tok, len, "over")) { long b = pop(), a = pop(); push(a); push(b); push(a); }
        else if (tok_is(tok, len, "depth")) { push(sp); }
        else if (tok_is(tok, len, ".")) { printf("%ld\n", pop()); }
        else if (tok_is(tok, len, "<")) { long b = pop(), a = pop(); push(a < b); }
        else if (tok_is(tok, len, ">")) { long b = pop(), a = pop(); push(a > b); }
        else if (tok_is(tok, len, "=")) { long b = pop(), a = pop(); push(a == b); }
        else if (tok_is(tok, len, "and")) { long b = pop(), a = pop(); push(a & b); }
        else if (tok_is(tok, len, "or")) { long b = pop(), a = pop(); push(a | b); }
        else if (tok_is(tok, len, "xor")) { long b = pop(), a = pop(); push(a ^ b); }
        else if (tok_is(tok, len, "if")) {
            long c = pop();
            /* locate matching else/then */
            const char *q = p, *t2; int l2, depth = 0;
            const char *else_at = 0, *then_at = 0, *then_end = 0;
            while (next_tok(&q, end, &t2, &l2)) {
                if (tok_is(t2, l2, "if")) depth++;
                else if (tok_is(t2, l2, "then")) {
                    if (depth == 0) { then_at = t2; then_end = q; break; }
                    depth--;
                } else if (tok_is(t2, l2, "else") && depth == 0) { else_at = t2; }
            }
            if (!then_at) { printf("no then\n"); return 0; }
            if (c != 0) {
                /* execute up to else (or then) */
                const char *bend = else_at ? else_at : then_at;
                while (bend > p && is_space(bend[-1])) bend--;
                if (!run_range(p, bend)) return 0;
            } else if (else_at) {
                const char *bend = then_at;
                while (bend > else_at && is_space(bend[-1])) bend--;
                if (!run_range(else_at, bend)) return 0;
            }
            p = then_end;
        }
        else if (tok_is(tok, len, "variable")) {
            if (!next_tok(&p, end, &tok, &len)) return 0;
            vars[var_index(tok, len)] = 0;
            push(var_index(tok, len));
        }
        else if (tok_is(tok, len, "@")) { long a = pop(); push(vars[a]); }
        else if (tok_is(tok, len, "!")) { long a = pop(), v = pop(); vars[a] = v; }
        else if (tok_is(tok, len, ":")) {
            if (!next_tok(&p, end, &tok, &len)) return 0;
            const char *q = p, *t2; int l2;
            while (next_tok(&q, end, &t2, &l2) && !tok_is(t2, l2, ";")) {}
            if (q > end) return 0;
            if (nwords < MAXWORDS) {
                int n = len < 15 ? len : 15;
                memcpy(words[nwords].name, tok, n);
                words[nwords].name[n] = 0;
                words[nwords].body = p;
                words[nwords].body_len = (int)((q - 1) - p);
                while (words[nwords].body_len > 0 && is_space(words[nwords].body[words[nwords].body_len - 1]))
                    words[nwords].body_len--;
                nwords++;
            }
            p = q;
        }
        else if (tok_is(tok, len, ";")) {
            /* end of a definition at top level: ignore */
        }
        else {
            int wi = find_word(tok, len);
            if (wi >= 0) {
                if (!run_range(words[wi].body, words[wi].body + words[wi].body_len)) return 0;
                continue;
            }
            int vi = -1;
            for (int i = 0; i < nvars; i++)
                if ((int)strlen(var_names[i]) == len && strncmp(var_names[i], tok, len) == 0) vi = i;
            if (vi >= 0) { push(vi); continue; }
            printf("unknown\n");
            return 0;
        }
        if (sp < 0) return 0;
    }
    return 1;
}

int main(void) {
    static const char script[] =
        "5 3 + . \n"                    /* 8 */
        "12 4 * . \n"                   /* 48 */
        "100 7 mod . \n"                /* 2 */
        "2 10 xor . \n"                 /* 8 */
        "6 3 and . \n"                  /* 2 */
        "9 dup * . \n"                  /* 81 */
        "1 2 3 depth . \n"              /* 3 */
        "1 2 swap . . \n"               /* 1 then 2 */
        "10 4 over . . . \n"            /* 4 10 10 */
        ": sq dup * ; 7 sq . \n"        /* 49 */
        ": sumsq dup * swap dup * + ; 3 4 sumsq . \n" /* 25 */
        "1 2 < . 2 1 < . 3 3 = . \n"    /* 1 0 1 */
        "variable i 1 i ! : cd i @ 6 < if i @ . i @ 1 + i ! cd then ; cd 42 . \n" /* 1..5 then 42 */
        "42 . \n";                      /* 42 */
    if (!run_range(script, script + sizeof(script) - 1)) printf("aborted\n");
    printf("depth %d\n", sp);
    return 0;
}
