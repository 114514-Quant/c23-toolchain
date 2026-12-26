// FEATURES: libc.stdio_posix.dprintf
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    if (dprintf(1, "dprintf %d %s\n", 7, "ok") < 0) return 1;
    return 0;
}
