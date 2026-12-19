// FEATURES: libc.stdio_posix.popen libc.stdio_posix.pclose
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    /* child writes to stderr, which is NOT captured: parent sees EOF */
    FILE *f = popen("echo hi 1>&2", "r");
    if (f == NULL) return 1;
    char buf[16];
    if (fgets(buf, sizeof buf, f) != NULL) return 2;
    if (pclose(f) != 0) return 3;
    return 0;
}
