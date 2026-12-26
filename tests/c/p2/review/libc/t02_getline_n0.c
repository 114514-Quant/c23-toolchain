/* t02_getline_n0.c — PH2-REV-LIBC defect repro (PH2-POSIX-STDIO).
 *
 * POSIX 2008 getline()/getdelim(): "*lineptr may be NULL, *n == 0, or both"
 * — the implementation must allocate.  glibc also accepts a non-NULL
 * *lineptr with *n == 0 (it allocates 120 bytes) and a NULL *lineptr with
 * any *n.  Current libc (libc/src/posix/stdio/getline.c) only allocates
 * when *lineptr == NULL; with a non-NULL buffer and *n == 0 it computes
 * ncap = 0, calls realloc(ptr, 0) -> NULL -> ENOMEM, so a valid
 * "malloc(1); n = 0" start fails with -1/ENOMEM.
 */
// FEATURES: libc.stdio_posix.getline libc.stdio_posix.getdelim
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef long ssize_t;
extern ssize_t getdelim(char **restrict, size_t *restrict, int, FILE *);
extern ssize_t getline(char **restrict, size_t *restrict, FILE *);

int main(void) {
    const char *fn = "rv_t02.tmp";
    FILE *w = fopen(fn, "w");
    if (!w)
        return 9;
    fputs("hello\nworld\n", w);
    fclose(w);
    FILE *f = fopen(fn, "r");
    if (!f)
        return 9;
    remove(fn);

    /* case 1: non-NULL buffer with *n == 0 (glibc allocates and succeeds) */
    char *p = malloc(1);
    size_t n = 0;
    long r = getdelim(&p, &n, '\n', f);
    if (r != 6 || p == NULL || strcmp(p, "hello\n") != 0)
        return 1;

    /* case 2: normal continuation with a grown buffer */
    r = getline(&p, &n, f);
    if (r != 6 || strcmp(p, "world\n") != 0)
        return 2;

    /* case 3: NULL buffer with nonzero *n (glibc allocates; libc EINVALs) */
    char *q = NULL;
    size_t nq = 64;
    rewind(f);
    r = getline(&q, &nq, f);
    if (r != 6 || q == NULL || strcmp(q, "hello\n") != 0)
        return 3;
    free(p);
    free(q);
    fclose(f);
    return 0;
}
