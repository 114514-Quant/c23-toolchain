// FEATURES: libc.stdlib_posix.setenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

extern char **environ;

int main(void) {
    char names[10][8];
    for (int i = 0; i < 10; i++) {
        snprintf(names[i], sizeof names[i], "T44_%d", i);
        char val[8];
        snprintf(val, sizeof val, "v%d", i);
        if (setenv(names[i], val, 1) != 0) return 1;
    }
    for (int i = 0; i < 10; i++) {
        char val[8];
        snprintf(val, sizeof val, "v%d", i);
        const char *g = getenv(names[i]);
        if (g == NULL || strcmp(g, val) != 0) return 2;
    }
    /* overwrite the middle one */
    if (setenv("T44_5", "new", 1) != 0) return 3;
    if (strcmp(getenv("T44_5"), "new") != 0) return 4;
    if (strcmp(getenv("T44_4"), "v4") != 0) return 5;
    return 0;
}
