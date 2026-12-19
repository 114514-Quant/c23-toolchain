// FEATURES: libc.stdio_posix.popen libc.stdio_posix.pclose
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    FILE *f = popen("printf 'a\nb\nc\n'", "r");
    if (f == NULL) return 1;
    char buf[16];
    int lines = 0;
    while (fgets(buf, sizeof buf, f) != NULL)
        lines++;
    int st = pclose(f);
    if (lines != 3) return 2;
    if (st != 0) return 3;
    return 0;
}
