// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>

int main(void) {
    char data[] = "ab";
    FILE *f = fmemopen(data, 2, "r");
    if (f == NULL) return 1;
    if (fgetc(f) != 'a') return 2;
    if (fgetc(f) != 'b') return 3;
    if (fgetc(f) != EOF) /* past the end */
        return 4;
    fclose(f);
    return 0;
}
