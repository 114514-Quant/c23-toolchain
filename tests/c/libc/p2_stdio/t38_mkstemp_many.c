// FEATURES: libc.stdlib_posix.mkstemp
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    char t1[] = "t38aXXXXXX", t2[] = "t38aXXXXXX", t3[] = "t38aXXXXXX";
    int f1 = mkstemp(t1), f2 = mkstemp(t2), f3 = mkstemp(t3);
    if (f1 < 0 || f2 < 0 || f3 < 0) return 1;
    if (strcmp(t1, t2) == 0) return 1;    /* distinct names */
    if (strcmp(t1, t3) == 0 || strcmp(t2, t3) == 0) return 1;
    remove(t1); remove(t2); remove(t3);
    return 0;
}
