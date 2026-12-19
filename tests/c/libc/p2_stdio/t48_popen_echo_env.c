// FEATURES: libc.stdio_posix.popen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    /* the child inherits the (modified) environment */
    if (setenv("T48_MSG", "fromenv", 1) != 0) return 1;
    FILE *f = popen("printf '%s' \"$T48_MSG\"", "r");
    if (f == NULL) return 2;
    char buf[32] = {0};
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    int st = pclose(f);
    if (n != 7 || strcmp(buf, "fromenv") != 0) return 3;
    if (st != 0) return 4;
    return 0;
}
