#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D5: reading past the end of a read-mode fmemopen()
// stream must set the EOF indicator (feof), not the error indicator
// (ferror) — glibc maps "no more data" to a clean end-of-file.
#include <stdio.h>

int main(void) {
    char buf[] = "abc";
    FILE *f = fmemopen(buf, 3, "r");
    if (f == NULL) return 1;

    if (fgetc(f) != 'a' || fgetc(f) != 'b' || fgetc(f) != 'c')
        return 2;
    if (feof(f) || ferror(f))
        return 3;

    /* past the end: clean EOF, no error */
    if (fgetc(f) != EOF)
        return 4;
    if (!feof(f))
        return 5;
    if (ferror(f))
        return 6;

    /* still EOF on a further read */
    if (fgetc(f) != EOF)
        return 7;
    if (ferror(f))
        return 8;
    fclose(f);
    return 0;
}
