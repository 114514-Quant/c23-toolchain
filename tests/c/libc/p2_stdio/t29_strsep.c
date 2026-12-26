// FEATURES: libc.string_posix.strsep
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <string.h>

int main(void) {
    char line[] = "a,bb,,ccc";
    char *p = line;
    char *t = strsep(&p, ",");
    if (t == NULL || strcmp(t, "a") != 0) return 1;
    t = strsep(&p, ",");
    if (t == NULL || strcmp(t, "bb") != 0) return 2;
    t = strsep(&p, ",");                  /* empty field, unlike strtok */
    if (t == NULL || t[0] != '\0') return 3;
    t = strsep(&p, ",");
    if (t == NULL || strcmp(t, "ccc") != 0) return 4;
    /* no trailing delimiter: the remainder was returned once, now NULL */
    t = strsep(&p, ",");
    if (t != NULL) return 5;
    t = strsep(&p, ",");
    if (t != NULL) return 6;              /* stays NULL */
    return 0;
}
