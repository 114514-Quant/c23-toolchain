// FEATURES: libc.string_posix.strtok_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <string.h>
#include <stdio.h>

int main(void) {
    char line[] = "a,bb,,ccc";
    char *save = NULL;
    char *t = strtok_r(line, ",", &save);
    if (t == NULL || strcmp(t, "a") != 0) return 1;
    t = strtok_r(NULL, ",", &save);
    if (t == NULL || strcmp(t, "bb") != 0) return 2;
    t = strtok_r(NULL, ",", &save);       /* empty field skipped */
    if (t == NULL || strcmp(t, "ccc") != 0) return 3;
    t = strtok_r(NULL, ",", &save);
    if (t != NULL) return 4;

    /* reentrant: two independent walks with independent save pointers */
    char s1[] = "x:y:z", s2[] = "x:y:z";
    char *sv1 = NULL, *sv2 = NULL;
    int n1 = 0, n2 = 0;
    for (char *p = strtok_r(s1, ":", &sv1); p; p = strtok_r(NULL, ":", &sv1))
        n1++;
    for (char *p = strtok_r(s2, ":", &sv2); p; p = strtok_r(NULL, ":", &sv2))
        n2++;
    if (n1 != 3 || n2 != 3) return 5;
    return 0;
}
