#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D5: a read-mode fmemopen() stream serves its content
// with correct positions (ftell) and partial reads.
#include <stdio.h>
#include <string.h>

int main(void) {
    char buf[16];
    memset(buf, 0, sizeof buf);
    memcpy(buf, "hello", 5);

    FILE *f = fmemopen(buf, 5, "r");
    if (f == NULL) return 1;

    char rd[8];
    memset(rd, 0, sizeof rd);
    size_t got = fread(rd, 1, 3, f);
    if (got != 3 || memcmp(rd, "hel", 3) != 0)
        return 2;
    if (ftell(f) != 3)
        return 3;

    /* read to the exact end */
    got = fread(rd + 3, 1, 2, f);
    if (got != 2 || memcmp(rd, "hello", 5) != 0)
        return 4;
    if (ftell(f) != 5)
        return 5;

    /* at the end: EOF, not an error */
    if (fgetc(f) != EOF)
        return 6;
    if (!feof(f) || ferror(f))
        return 7;
    fclose(f);
    return 0;
}
