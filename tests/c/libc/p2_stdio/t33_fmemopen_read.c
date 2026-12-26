// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>

int main(void) {
    char data[] = "line one\nline two\n";
    FILE *f = fmemopen(data, sizeof data - 1, "r");
    if (f == NULL) return 1;
    if (ftello(f) != 0) return 2;

    char buf[32];
    if (fgets(buf, sizeof buf, f) == NULL) return 3;
    if (strcmp(buf, "line one\n") != 0) return 4;
    if (ftello(f) != 9) return 5;

    if (fgetc(f) != 'l') return 6;
    if (fgetc(f) != 'i') return 7;
    if (ftello(f) != 11) return 8;

    /* drain to EOF */
    int c, last = 0;
    while ((c = fgetc(f)) != EOF)
        last = c;
    if (last != '\n') return 9;
    if (ftello(f) != 18) return 10;
    fclose(f);
    return 0;
}
