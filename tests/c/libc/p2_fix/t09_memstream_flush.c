#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.open_memstream
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D4: open_memstream() must update *bufp and *sizep
// after every successful fflush() (glibc publishes the pair at flush
// time), and the buffer must stay NUL terminated.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    char *bp = NULL;
    size_t sz = 0;
    FILE *f = open_memstream(&bp, &sz);
    if (f == NULL) return 1;

    if (fprintf(f, "hello") < 0) return 2;
    if (fflush(f) != 0) return 3;
    if (sz != 5) return 4;
    if (bp == NULL) return 5;
    if (memcmp(bp, "hello", 5) != 0) return 6;
    if (bp[5] != '\0') return 7;

    /* more output after a flush: the pair tracks it */
    if (fprintf(f, " world") < 0) return 8;
    if (fflush(f) != 0) return 9;
    if (sz != 11) return 10;
    if (memcmp(bp, "hello world", 11) != 0) return 11;
    if (bp[11] != '\0') return 12;

    fclose(f);
    if (sz != 11) return 13;
    if (memcmp(bp, "hello world", 11) != 0) return 14;
    free(bp);
    return 0;
}
