// FEATURES: libc.stdlib_posix.setenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>
#include <errno.h>

int main(void) {
    if (setenv("T20_VAR", "hello", 1) != 0) return 1;
    const char *v = getenv("T20_VAR");
    if (v == NULL || strcmp(v, "hello") != 0) return 2;

    /* overwrite=0 keeps the old value */
    if (setenv("T20_VAR", "other", 0) != 0) return 3;
    v = getenv("T20_VAR");
    if (v == NULL || strcmp(v, "hello") != 0) return 4;

    /* overwrite=1 replaces */
    if (setenv("T20_VAR", "other", 1) != 0) return 5;
    v = getenv("T20_VAR");
    if (v == NULL || strcmp(v, "other") != 0) return 6;

    /* empty value is legal */
    if (setenv("T20_EMPTY", "", 1) != 0) return 7;
    v = getenv("T20_EMPTY");
    if (v == NULL || v[0] != '\0') return 8;

    /* '=' in the name is EINVAL */
    errno = 0;
    if (setenv("bad=name", "x", 1) != -1) return 9;
    if (errno != EINVAL) return 10;

    /* empty name is EINVAL */
    if (setenv("", "x", 1) != -1) return 11;
    return 0;
}
