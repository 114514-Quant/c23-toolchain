// FEATURES: libc.stdio_posix.popen libc.stdio_posix.pclose
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    FILE *f = popen("exit 3", "r");
    if (f == NULL) return 1;
    int st = pclose(f);
    if (st != (3 << 8)) return 2;         /* raw wait4 status */
    return 0;
}
