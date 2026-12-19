// FEATURES: libc.stdlib_posix.mkdtemp
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int main(void) {
    char tpl[] = "t14XXXXXX";
    char *d = mkdtemp(tpl);
    if (d == NULL) return 1;
    if (d != tpl) return 2;               /* returns the template */
    for (int i = 3; i < 9; i++)
        if (!((tpl[i] >= 'a' && tpl[i] <= 'z') ||
              (tpl[i] >= 'A' && tpl[i] <= 'Z') ||
              (tpl[i] >= '0' && tpl[i] <= '9')))
            return 3;                     /* suffix from [A-Za-z0-9] */
    char path[32];
    strcpy(path, tpl);
    strcat(path, "/f");
    FILE *f = fopen(path, "w");           /* usable as a directory */
    if (f == NULL) return 4;
    fclose(f);
    remove(path);
    return 0;
}
