#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.getline
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D6: getline()/getdelim() must accept a non-NULL buffer
// with a zero *n capacity (glibc grows it), not reject it as EINVAL.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

int main(void) {
    FILE *w = fopen("t05.dat", "w");
    if (w == NULL) return 1;
    fputs("alpha\nbeta\n", w);
    fclose(w);

    FILE *f = fopen("t05.dat", "r");
    if (f == NULL) return 2;

    /* zero-capacity buffer: valid initial state */
    char *line = malloc(1);
    if (line == NULL) return 3;
    size_t n = 0;
    ssize_t len = getline(&line, &n, f);
    if (len != 6 || strcmp(line, "alpha\n") != 0)
        return 4;
    if (n < 6)
        return 5;

    /* continuation on the same buffer */
    len = getline(&line, &n, f);
    if (len != 5 || strcmp(line, "beta\n") != 0)
        return 6;

    /* EOF with nothing pending */
    len = getline(&line, &n, f);
    if (len != -1)
        return 7;

    free(line);
    fclose(f);
    return 0;
}
