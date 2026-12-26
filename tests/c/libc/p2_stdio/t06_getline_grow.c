// FEATURES: libc.stdio_posix.getline
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    FILE *w = fopen("t06.dat", "w");
    if (w == NULL) return 1;
    for (int i = 0; i < 1000; i++)
        fputs("0123456789", w);           /* 10000 bytes, one line */
    fputc('\n', w);
    fclose(w);

    FILE *f = fopen("t06.dat", "r");
    if (f == NULL) return 2;
    char *line = NULL;
    size_t n = 0;
    ssize_t len = getline(&line, &n, f);
    if (len != 10001) return 3;
    if (strlen(line) != 10001) return 4;
    if (line[0] != '0' || line[9999] != '9') return 5;
    free(line);
    fclose(f);
    return 0;
}
