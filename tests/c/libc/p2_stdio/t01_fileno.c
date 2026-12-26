// FEATURES: libc.stdio_posix.fileno
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    FILE *f = fopen("t01.dat", "w");
    if (f == NULL) return 1;
    if (fileno(f) < 3) return 2;          /* not one of the std streams */
    if (fileno(stdin) != 0) return 3;
    if (fileno(stdout) != 1) return 4;
    if (fileno(stderr) != 2) return 5;
    if (fclose(f) != 0) return 6;
    return 0;
}
