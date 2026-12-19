// FEATURES: libc.stdlib_posix.putenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
/* putenv() semantics per glibc: the string is NOT copied (it becomes part
 * of the environment, so later changes through the original buffer are
 * visible), and a string without '=' removes the name. */
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>

int main(void) {
    static char e1[] = "T22_VAR=direct";
    if (putenv(e1) != 0) return 1;
    const char *v = getenv("T22_VAR");
    if (v == NULL || strcmp(v, "direct") != 0) return 2;

    /* putenv does not copy: mutating the buffer mutates the environment */
    memcpy(e1, "T22_VAR=mutate", 14);
    v = getenv("T22_VAR");
    if (v == NULL || strcmp(v, "mutate") != 0) return 3;

    /* replacing an existing name */
    static char e2[] = "T22_VAR=replaced";
    if (putenv(e2) != 0) return 4;
    v = getenv("T22_VAR");
    if (v == NULL || strcmp(v, "replaced") != 0) return 5;

    /* a string without '=' removes the name instead (glibc) */
    if (setenv("T22_RM", "gone", 1) != 0) return 6;
    if (putenv("T22_RM") != 0) return 7;
    if (getenv("T22_RM") != NULL) return 8;
    if (putenv("T22_ABSENT") != 0) return 9;
    return 0;
}
