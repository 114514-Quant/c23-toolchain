#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.open_memstream
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D4: fclose() on an open_memstream() stream must
// publish the final *bufp and *sizep (glibc semantics), NUL terminated.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    char *bp = NULL;
    size_t sz = 0;
    FILE *f = open_memstream(&bp, &sz);
    if (f == NULL) return 1;

    if (fputs("abc", f) == EOF) return 2;
    if (fprintf(f, "defgh") < 0) return 3;
    /* no explicit flush: fclose must do the publication */
    if (fclose(f) != 0) return 4;
    if (sz != 8) return 5;
    if (bp == NULL) return 6;
    if (memcmp(bp, "abc", 3) != 0) return 7;
    if (bp[8] != '\0') return 8;
    free(bp);
    return 0;
}
