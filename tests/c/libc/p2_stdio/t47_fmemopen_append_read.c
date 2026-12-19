// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>

int main(void) {
    /* "a" starts at the string end; "a+" can still read from the start */
    char buf[32];
    strcpy(buf, "abc");
    FILE *f = fmemopen(buf, 10, "a+");
    if (f == NULL) return 1;
    if (ftello(f) != 3) return 2;
    if (fputs("def", f) < 0) return 3;
    if (ftello(f) != 6) return 4;
    fclose(f);
    if (strcmp(buf, "abcdef") != 0) return 5;
    return 0;
}
