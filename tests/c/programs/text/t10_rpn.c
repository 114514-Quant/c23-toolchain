// FEATURES: lang.prog.interpreter lang.stmt.break-continue lang.decl.array-declarator
// MODE: run
// EXIT: 0
// STDIN: t10_rpn.in
// ORACLE: none
// Reverse Polish notation calculator: one expression per line, tokens are
// non-negative integers or the operators + - * / %, separated by spaces.
// Stack underflow, division/modulo by zero, an unknown token or leftover
// operands print "ERR" for that line. All input lines here are valid.
#include <stdio.h>
#include <stddef.h>

#define STACK_MAX 256

int main(void) {
    char line[4096];
    size_t n = 0;
    int c, eof = 0;
    while (!eof) {
        c = getchar();
        if (c == EOF) { eof = 1; c = '\n'; }
        if (c == '\n') {
            line[n] = '\0';
            if (n > 0) {
                long stack[STACK_MAX];
                size_t sp = 0, i = 0;
                int bad = 0;
                while (line[i]) {
                    if (line[i] == ' ' || line[i] == '\t') { i++; continue; }
                    if (line[i] >= '0' && line[i] <= '9') {
                        long v = 0;
                        while (line[i] >= '0' && line[i] <= '9')
                            v = v * 10 + (line[i++] - '0');
                        if (sp == STACK_MAX) { bad = 1; break; }
                        stack[sp++] = v;
                    } else {
                        char op = line[i++];
                        long a, b;
                        if (sp < 2) { bad = 1; break; }
                        b = stack[--sp];
                        a = stack[--sp];
                        if (op == '+') stack[sp++] = a + b;
                        else if (op == '-') stack[sp++] = a - b;
                        else if (op == '*') stack[sp++] = a * b;
                        else if (op == '/') {
                            if (b == 0) { bad = 1; break; }
                            stack[sp++] = a / b;
                        } else if (op == '%') {
                            if (b == 0) { bad = 1; break; }
                            stack[sp++] = a % b;
                        } else { bad = 1; break; }
                    }
                }
                if (!bad && sp != 1) bad = 1;
                if (bad) printf("ERR\n");
                else printf("%ld\n", stack[0]);
            }
            n = 0;
        } else {
            if (n + 1 < sizeof line) line[n++] = (char)c;
        }
    }
    return 0;
}
