// FEATURES: libc.stdio_posix.getdelim
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    FILE *w = fopen("t05.dat", "w");
    if (w == NULL) return 1;
    fputs("one:two:three:", w);
    fclose(w);

    FILE *f = fopen("t05.dat", "r");
    if (f == NULL) return 2;
    char *line = NULL;
    size_t n = 0;
    ssize_t len;

    len = getdelim(&line, &n, ':', f);
    if (len != 4 || strcmp(line, "one:") != 0) return 3;
    len = getdelim(&line, &n, ':', f);
    if (len != 4 || strcmp(line, "two:") != 0) return 4;
    len = getdelim(&line, &n, ':', f);
    if (len != 6 || strcmp(line, "three:") != 0) return 5;
    len = getdelim(&line, &n, ':', f);    /* EOF: no trailing delimiter */
    if (len != -1) return 6;
    free(line);
    fclose(f);
    return 0;
}
