// FEATURES: libc.stdio_posix.getline libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char data[] = "x\nyy\nzzz";
    FILE *f = fmemopen(data, sizeof data - 1, "r");
    if (f == NULL) return 1;
    char *line = NULL;
    size_t n = 0;

    if (getline(&line, &n, f) != 2) return 2;
    if (strcmp(line, "x\n") != 0) return 3;
    if (getline(&line, &n, f) != 3) return 4;
    if (getline(&line, &n, f) != 3) return 5;   /* no trailing newline */
    if (strcmp(line, "zzz") != 0) return 6;
    if (getline(&line, &n, f) != -1) return 7;
    free(line);
    fclose(f);
    return 0;
}
