// FEATURES: lang.prog.interpreter lang.func.recursion lang.expr.conditional
// MODE: run
// EXIT: 1
// STDIN: t09_calc.in
// ORACLE: none
// Integer expression calculator: one expression per line, with + - * / %
// ( ) and unary minus. C semantics: / and % truncate toward zero; a division
// by zero, a malformed expression or trailing garbage prints "ERR" for that
// line. The program exits 1 when at least one line failed, 0 otherwise.
#include <stdio.h>

static const char *src;
static int err;

static long expr(void);

static void skip_ws(void) {
    while (*src == ' ' || *src == '\t') src++;
}

static long primary(void) {
    long v;
    skip_ws();
    if (*src == '(') {
        src++;
        v = expr();
        skip_ws();
        if (*src == ')') src++;
        else err = 1;
        return v;
    }
    if (*src == '-') {
        src++;
        return -primary();
    }
    if (*src >= '0' && *src <= '9') {
        v = 0;
        while (*src >= '0' && *src <= '9') {
            v = v * 10 + (*src - '0');
            src++;
        }
        return v;
    }
    err = 1;
    return 0;
}

static long term(void) {
    long v = primary();
    for (;;) {
        skip_ws();
        if (*src == '*' || *src == '/' || *src == '%') {
            char op = *src;
            long r;
            src++;
            r = primary();
            if (op == '*') {
                v *= r;
            } else if (r == 0) {
                err = 1;
                return 0;
            } else if (op == '/') {
                v /= r;
            } else {
                v %= r;
            }
        } else {
            return v;
        }
    }
}

static long expr(void) {
    long v = term();
    for (;;) {
        skip_ws();
        if (*src == '+' || *src == '-') {
            char op = *src;
            long r;
            src++;
            r = term();
            if (op == '+') v += r;
            else v -= r;
        } else {
            return v;
        }
    }
}

static long eval_line(const char *s) {
    long v;
    src = s;
    err = 0;
    v = expr();
    skip_ws();
    if (*src) err = 1;
    return err ? 0 : v;
}

int main(void) {
    char line[1024];
    size_t n = 0;
    int c, failed = 0, eof = 0;
    while (!eof) {
        c = getchar();
        if (c == EOF) { eof = 1; c = '\n'; }
        if (c != '\n') {
            if (n + 1 < sizeof line) line[n++] = (char)c;
            continue;
        }
        line[n] = '\0';
        if (n > 0) {
            long v = eval_line(line);
            if (err) { printf("ERR\n"); failed = 1; }
            else printf("%ld\n", v);
        }
        n = 0;
    }
    return failed ? 1 : 0;
}
