// FEATURES: libc.stdlib_posix.unsetenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>
#include <errno.h>

int main(void) {
    if (setenv("T21_A", "1", 1) != 0) return 1;
    if (setenv("T21_B", "2", 1) != 0) return 2;
    if (getenv("T21_A") == NULL || getenv("T21_B") == NULL) return 3;

    if (unsetenv("T21_A") != 0) return 4;
    if (getenv("T21_A") != NULL) return 5;
    if (getenv("T21_B") == NULL) return 6;   /* sibling survives */

    /* removing a missing name succeeds */
    if (unsetenv("T21_MISSING") != 0) return 7;

    /* invalid names */
    if (unsetenv("bad=name") != -1) return 8;
    if (unsetenv("") != -1) return 9;
    return 0;
}
