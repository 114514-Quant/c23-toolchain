// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    /* NULL buffer: fmemopen allocates it */
    FILE *f = fmemopen(NULL, 64, "w");
    if (f == NULL) return 1;
    if (fputs("allocated", f) < 0) return 2;
    if (ftello(f) != 9) return 3;
    fclose(f);

    /* binary mode ('b'): no NUL maintenance */
    char b[8] = {'1','2','3',0,0,0,0,0};
    f = fmemopen(b, 3, "w+");
    if (f == NULL) return 4;
    if (fputs("xy", f) < 0) return 5;
    fclose(f);
    if (b[0] != 'x' || b[1] != 'y') return 6;
    return 0;
}
