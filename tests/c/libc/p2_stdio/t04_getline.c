// FEATURES: libc.stdio_posix.getline
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    FILE *w = fopen("t04.dat", "w");
    if (w == NULL) return 1;
    fputs("alpha\nbeta\ngamma\n", w);
    fclose(w);

    FILE *f = fopen("t04.dat", "r");
    if (f == NULL) return 2;
    char *line = NULL;
    size_t n = 0;
    ssize_t len;

    len = getline(&line, &n, f);
    if (len != 6 || strcmp(line, "alpha\n") != 0) return 3;
    len = getline(&line, &n, f);
    if (len != 5 || strcmp(line, "beta\n") != 0) return 4;
    len = getline(&line, &n, f);
    if (len != 6 || strcmp(line, "gamma\n") != 0) return 5;
    len = getline(&line, &n, f);          /* EOF with nothing pending */
    if (len != -1) return 6;
    if (line == NULL) return 7;           /* buffer still owned by caller */
    free(line);
    fclose(f);
    return 0;
}
