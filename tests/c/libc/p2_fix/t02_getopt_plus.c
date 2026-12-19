#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.unistd.getopt
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D1: a '+'-prefixed optstring disables the permutation
// (glibc semantics): option parsing stops at the first non-option.
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char *av[6] = {"p", "foo", "-x", "-y", "2", NULL};
    if (getopt(5, av, "+xy:") != -1)
        return 1;
    if (optind != 1)
        return 2;
    /* argv untouched: the non-option stays in place */
    if (strcmp(av[1], "foo") != 0 || strcmp(av[2], "-x") != 0)
        return 3;
    return 0;
}
