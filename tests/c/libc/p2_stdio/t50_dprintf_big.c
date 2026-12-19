// FEATURES: libc.stdio_posix.dprintf
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    /* output larger than any single buffer: exercises the write loop */
    for (int i = 0; i < 200; i++)
        if (dprintf(1, "line %03d\n", i) < 0) return 1;
    return 0;
}
