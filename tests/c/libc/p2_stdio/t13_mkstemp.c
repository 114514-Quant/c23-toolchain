// FEATURES: libc.stdlib_posix.mkstemp
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char tpl[] = "t13XXXXXX";
    int fd = mkstemp(tpl);
    if (fd < 0) return 1;
    if (strlen(tpl) != 9) return 2;
    for (int i = 3; i < 9; i++)
        if (!((tpl[i] >= 'a' && tpl[i] <= 'z') ||
              (tpl[i] >= 'A' && tpl[i] <= 'Z') ||
              (tpl[i] >= '0' && tpl[i] <= '9')))
            return 3;                     /* suffix from [A-Za-z0-9] */
    FILE *f = fdopen(fd, "w");            /* the fd is writable */
    if (f == NULL) return 4;
    if (fprintf(f, "x") != 1) return 5;
    if (fclose(f) != 0) return 6;
    FILE *r = fopen(tpl, "r");            /* file exists on disk */
    if (r == NULL) return 7;
    fclose(r);
    remove(tpl);
    /* bad template: no XXXXXX suffix */
    char bad[] = "nope";
    if (mkstemp(bad) != -1) return 7;
    return 0;
}
