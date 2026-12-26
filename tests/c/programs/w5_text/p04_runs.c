// p04_runs.c -- run-length reports over grouped lines (uniq -c style).
// p04_runs.c: works on a list of already-grouped lines in two passes.
// Pass one collapses every run of equal adjacent lines into one report
// line "<count> <line>" with the count right-aligned in a field of
// three. Pass two re-encodes every distinct line as a character
// run-length string ("aaabbb" becomes "a3b3"); the encoding is only
// shown when it is strictly shorter than the original, otherwise the
// line is reported as incompressible. A final summary lists the number
// of runs, the longest run, the input lines and how many lines could be
// compressed.

// FEATURES: lang.prog.text lang.expr.arith lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <string.h>

static const char *lines[] = {
    "alpha", "alpha", "alpha", "beta", "beta",
    "gamma", "gamma", "gamma", "gamma", "delta",
    "delta", "epsilon", "zeta", "zeta", "mississippi",
    "bookkeeper", "bookkeeper", "aabbbcccc",
};

#define NLINES ((int)(sizeof lines / sizeof lines[0]))

/* Encode src as character run lengths into dst ("aaabbb" -> "a3b3").
 * Returns the length of dst. */
static int rle_encode(const char *src, char *dst) {
    int out = 0;
    for (int i = 0; src[i];) {
        int j = i;
        while (src[j] == src[i])
            j++;
        int run = j - i;
        dst[out++] = src[i];
        out += sprintf(dst + out, "%d", run);
        i = j;
    }
    dst[out] = 0;
    return out;
}

int main(void) {
    /* pass one: collapse adjacent equal lines */
    int runs = 0, maxrun = 0;
    const char *distinct[16];
    int ndistinct = 0;
    printf("runs:\n");
    for (int i = 0; i < NLINES;) {
        int j = i;
        while (j < NLINES && strcmp(lines[j], lines[i]) == 0)
            j++;
        int len = j - i;
        printf("%3d %s\n", len, lines[i]);
        runs++;
        if (len > maxrun)
            maxrun = len;
        if (ndistinct == 0 || strcmp(distinct[ndistinct - 1], lines[i]) != 0)
            distinct[ndistinct++] = lines[i];
        i = j;
    }
    /* pass two: character run-length encoding of each distinct line */
    int compressed = 0;
    printf("rle:\n");
    for (int k = 0; k < ndistinct; k++) {
        char buf[128];
        int n = rle_encode(distinct[k], buf);
        if (n > 0 && n < (int)strlen(distinct[k])) {
            printf("rle %s: %s\n", distinct[k], buf);
            compressed++;
        } else {
            printf("rle %s: (incompressible)\n", distinct[k]);
        }
    }
    printf("runs %d maxrun %d lines %d distinct %d compressed %d\n",
           runs, maxrun, NLINES, ndistinct, compressed);
    /* total input bytes, counting the newline of every line */
    int bytes = 0;
    for (int i = 0; i < NLINES; i++)
        bytes += (int)strlen(lines[i]) + 1;
    printf("bytes %d\n", bytes);
    return 0;
}
