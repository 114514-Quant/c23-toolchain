/* t06_memstream_size.c — PH2-REV-LIBC defect repro (PH2-POSIX-STDIO).
 *
 * POSIX 2008 open_memstream(): *bufp and *sizep must be updated by each
 * successful write so that after fflush/fclose the caller sees the
 * accumulated output (glibc keeps *sizep in sync and NUL-terminates).
 * Current libc (libc/src/posix/stdio/memstream.c) sets *sizep = 0 at
 * creation and never updates it, so the caller always sees size 0.
 */
// FEATURES: libc.stdio_posix.open_memstream
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern FILE *open_memstream(char **, size_t *);

int main(void) {
    char *bp = NULL;
    size_t sz = 0;
    FILE *f = open_memstream(&bp, &sz);
    if (!f)
        return 9;
    if (fwrite("hello", 1, 5, f) != 5)
        return 2;
    fflush(f);
    /* POSIX: *bufp/*sizep are only guaranteed valid after fflush/fclose
     * (glibc leaves bp == NULL until the first flush). */
    if (bp == NULL)
        return 9;
    fclose(f);
    /* glibc: sz == 5, buffer holds "hello" NUL-terminated */
    if (sz != 5)
        return 1; /* current libc: *sizep stays 0 */
    if (bp == NULL || memcmp(bp, "hello", 5) != 0 || bp[5] != '\0')
        return 3;
    free(bp);
    return 0;
}
