#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.getline libc.stdio_posix.getdelim
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D6: getline()/getdelim() must accept a NULL *lineptr
// regardless of the initial *n (glibc allocates the first buffer).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

int main(void) {
    FILE *w = fopen("t04.dat", "w");
    if (w == NULL) return 1;
    fputs("one\ntwo\n", w);
    fclose(w);

    FILE *f = fopen("t04.dat", "r");
    if (f == NULL) return 2;

    /* NULL buffer with a non-zero initial *n */
    char *line = NULL;
    size_t n = 64;
    ssize_t len = getline(&line, &n, f);
    if (len != 4 || line == NULL || strcmp(line, "one\n") != 0)
        return 3;
    if (n < 4)
        return 4;

    /* NULL buffer with *n == 0 */
    char *line2 = NULL;
    size_t n2 = 0;
    len = getline(&line2, &n2, f);
    if (len != 4 || line2 == NULL || strcmp(line2, "two\n") != 0)
        return 5;

    /* getdelim with a NULL buffer too */
    rewind(f);
    char *line3 = NULL;
    size_t n3 = 0;
    len = getdelim(&line3, &n3, '\n', f);
    if (len != 4 || line3 == NULL || strcmp(line3, "one\n") != 0)
        return 6;

    free(line);
    free(line2);
    free(line3);
    fclose(f);
    return 0;
}
