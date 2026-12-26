// FEATURES: libc.stdlib_posix.realpath
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>

int main(void) {
    char *p = realpath("/tmp", NULL);
    if (p == NULL) return 1;
    if (strcmp(p, "/tmp") != 0) return 2;
    free(p);

    p = realpath("/tmp/../tmp", NULL);
    if (p == NULL) return 3;
    if (strcmp(p, "/tmp") != 0) return 4;
    free(p);

    p = realpath("/./tmp", NULL);
    if (p == NULL) return 5;
    if (strcmp(p, "/tmp") != 0) return 6;
    free(p);

    p = realpath("/no/such/path-xyzzy", NULL);
    if (p != NULL) return 7;              /* ENOENT */

    p = realpath(".", NULL);              /* relative: absolute result */
    if (p == NULL) return 8;
    if (p[0] != '/') return 9;
    free(p);
    return 0;
}
