#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.unistd.getopt libc.stdlib_posix.setenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D1: POSIXLY_CORRECT in the environment disables the
// permutation (glibc semantics): option parsing stops at the first
// non-option.
#include <stdlib.h>
#include <string.h>

extern int getopt(int, char *const[], const char *);
extern int optind;

int main(void) {
    if (setenv("POSIXLY_CORRECT", "1", 1) != 0)
        return 1;
    char *av[6] = {"p", "foo", "-x", "-y", "2", NULL};
    if (getopt(5, av, "xy:") != -1)
        return 2;
    if (optind != 1)
        return 3;
    if (strcmp(av[1], "foo") != 0 || strcmp(av[2], "-x") != 0)
        return 4;
    return 0;
}
