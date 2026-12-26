// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>

int main(void) {
    char buf[32];
    memset(buf, 0, sizeof buf);

    FILE *f = fmemopen(buf, sizeof buf - 8, "w");
    if (f == NULL) return 1;
    if (fputs("hello", f) < 0) return 2;
    if (ftello(f) != 5) return 3;
    if (fputs(" world", f) < 0) return 4;
    if (ftello(f) != 11) return 5;
    fclose(f);
    if (strcmp(buf, "hello world") != 0) return 6;

    /* append mode starts at the string end */
    char abuf[32];
    strcpy(abuf, "abc");
    f = fmemopen(abuf, sizeof abuf - 8, "a");
    if (f == NULL) return 7;
    if (ftello(f) != 3) return 8;
    if (fputs("def", f) < 0) return 9;
    if (ftello(f) != 6) return 10;
    fclose(f);
    if (strcmp(abuf, "abcdef") != 0) return 11;
    return 0;
}
