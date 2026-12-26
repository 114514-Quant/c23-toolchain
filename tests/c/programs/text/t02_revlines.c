// FEATURES: lang.prog.text lang.prog.data-structures lang.decl.pointer-declarator
// MODE: run
// EXIT: 0
// STDIN: t02_revlines.in
// ORACLE: none
// Reads every line of stdin (a '\n'-terminated run of bytes; a final line may
// lack the newline) into a growable array and prints them in reverse order,
// one per line.
#include <stdio.h>
#include <stdlib.h>

static char *read_line(void) {
    size_t cap = 64, n = 0;
    char *buf = malloc(cap);
    int c;
    if (!buf) return NULL;
    c = getchar();
    if (c == EOF) { free(buf); return NULL; }
    while (c != EOF && c != '\n') {
        if (n + 2 > cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        buf[n++] = (char)c;
        c = getchar();
    }
    buf[n] = '\0';
    return buf;
}

int main(void) {
    char **lines = NULL;
    size_t n = 0, cap = 0, i;
    char *ln;
    while ((ln = read_line()) != NULL) {
        if (n == cap) {
            size_t ncap = cap ? cap * 2 : 64;
            char **nl = realloc(lines, ncap * sizeof *nl);
            if (!nl) return 1;
            lines = nl;
            cap = ncap;
        }
        lines[n++] = ln;
    }
    for (i = n; i > 0; i--)
        printf("%s\n", lines[i - 1]);
    return 0;
}
