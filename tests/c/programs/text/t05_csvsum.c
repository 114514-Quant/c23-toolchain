// FEATURES: lang.prog.text lang.expr.arith lang.stmt.if
// MODE: run
// EXIT: 0
// STDIN: t05_csvsum.in
// ORACLE: none
// CSV column summary: every non-empty line holds comma-separated integers
// (optional spaces around numbers). All rows must have the same number of
// columns as the first row. Prints the per-column totals as a single CSV line.
// A malformed row or a ragged row prints "ERR" and exits 1.
#include <stdio.h>

#define MAXCOLS 64

static long parse_int(const char **p, int *ok) {
    long v = 0;
    int neg = 0, any = 0;
    const char *s = *p;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; any = 1; }
    while (*s == ' ' || *s == '\t') s++;
    *p = s;
    *ok = any;
    return neg ? -v : v;
}

int main(void) {
    long sum[MAXCOLS] = {0};
    int ncols = -1, c, i;
    long row[MAXCOLS];
    char line[4096];
    size_t ln = 0;
    int eof = 0, bad = 0;

    while (!eof) {
        c = getchar();
        if (c == EOF) eof = 1, c = '\n';
        if (c != '\n') {
            if (ln + 1 < sizeof line) line[ln++] = (char)c;
            continue;
        }
        if (ln == 0) continue; /* skip empty lines */
        line[ln] = '\0';
        {
            const char *p = line;
            int n = 0;
            while (*p) {
                int ok = 1;
                long v;
                if (n >= MAXCOLS) { bad = 1; break; }
                v = parse_int(&p, &ok);
                if (!ok) { bad = 1; break; }
                row[n++] = v;
                if (*p == ',') p++;
                else if (*p) { bad = 1; break; }
            }
            if (!bad) {
                if (ncols < 0) ncols = n;
                if (n != ncols) bad = 1;
                else for (i = 0; i < n; i++) sum[i] += row[i];
            }
        }
        ln = 0;
        if (bad) break;
    }
    if (bad || ncols <= 0) {
        printf("ERR\n");
        return 1;
    }
    for (i = 0; i < ncols; i++)
        printf(i ? ",%ld" : "%ld", sum[i]);
    printf("\n");
    return 0;
}
