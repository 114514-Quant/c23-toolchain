/* t05_fmemopen_eof.c — PH2-REV-LIBC defect repro (PH2-POSIX-STDIO).
 *
 * POSIX 2008 fmemopen(): reading past the end of a read-mode memory stream
 * is end-of-file — the EOF indicator must be set (glibc behavior).
 * Current libc (libc/src/posix/stdio/memstream.c) maps "no more data" to a
 * failed read() on fd -1, which raises the ERROR indicator instead, so
 * feof() stays clear and ferror() is set.
 */
// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern FILE *fmemopen(void *, size_t, const char *);

int main(void) {
    char buf[2] = {'a', 'b'};
    FILE *f = fmemopen(buf, 2, "r");
    if (!f)
        return 9;
    if (fgetc(f) != 'a' || fgetc(f) != 'b')
        return 2;
    if (fgetc(f) != EOF)
        return 3;
    /* glibc: EOF indicator set, error indicator clear */
    if (feof(f) == 0)
        return 1; /* current libc: ERROR indicator raised instead */
    if (ferror(f) != 0)
        return 4;
    fclose(f);
    return 0;
}
