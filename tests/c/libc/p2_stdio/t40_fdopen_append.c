// FEATURES: libc.stdio_posix.fdopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char tpl[] = "t40XXXXXX";
    int fd = mkstemp(tpl);
    if (fd < 0) return 1;
    if (dprintf(fd, "abc") != 3) return 2;   /* raw fd write, unbuffered */

    FILE *f = fdopen(fd, "a");            /* append: writes go to the end */
    if (f == NULL) return 3;
    if (ftello(f) != 3) return 4;
    if (fputs("def", f) < 0) return 5;
    if (fclose(f) != 0) return 6;

    f = fopen(tpl, "r");
    if (f == NULL) return 7;
    char buf[8] = {0};
    if (fread(buf, 1, 6, f) != 6) return 8;
    if (strcmp(buf, "abcdef") != 0) return 9;
    fclose(f);
    remove(tpl);
    return 0;
}
