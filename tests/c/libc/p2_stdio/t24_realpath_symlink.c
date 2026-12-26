// FEATURES: libc.stdlib_posix.realpath
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    FILE *f = fopen("t24_target.txt", "w");
    if (f == NULL) return 1;
    fputs("linked", f);
    fclose(f);

    FILE *p = popen("ln -s t24_target.txt t24_link.txt", "w");
    if (p == NULL) return 2;
    if (pclose(p) != 0) return 3;

    char *r = realpath("t24_link.txt", NULL);
    if (r == NULL) return 4;
    size_t n = strlen(r);
    if (n < 15 || strcmp(r + n - 15, "/t24_target.txt") != 0) return 5;
    free(r);
    return 0;
}
