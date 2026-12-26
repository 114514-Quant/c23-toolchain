// FEATURES: libc.stdio_posix.fdopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char tpl[] = "t02XXXXXX";
    int fd = mkstemp(tpl);
    if (fd < 0) return 1;
    FILE *w = fdopen(fd, "w");
    if (w == NULL) return 2;
    if (fprintf(w, "fdopen works\n") < 0) return 3;
    if (fclose(w) != 0) return 4;

    FILE *r = fopen(tpl, "r");
    if (r == NULL) return 5;
    char buf[64];
    if (fgets(buf, sizeof buf, r) == NULL) return 6;
    if (strcmp(buf, "fdopen works\n") != 0) return 7;
    fclose(r);
    remove(tpl);
    return 0;
}
