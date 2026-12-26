// FEATURES: libc.stdio_posix.fseeko libc.stdio_posix.ftello
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>

int main(void) {
    FILE *f = fopen("t03.dat", "w+");
    if (f == NULL) return 1;
    if (fputs("0123456789", f) < 0) return 2;
    if (ftello(f) != 10) return 3;
    if (fseeko(f, (off_t)4, SEEK_SET) != 0) return 4;
    if (ftello(f) != 4) return 5;
    if (fgetc(f) != '4') return 6;
    if (fseeko(f, (off_t)2, SEEK_CUR) != 0) return 7;
    if (ftello(f) != 7) return 8;
    if (fseeko(f, (off_t)-3, SEEK_END) != 0) return 9;
    if (ftello(f) != 7) return 10;
    if (fseeko(f, (off_t)100000, SEEK_SET) != 0) return 11;
    if (ftello(f) != 100000) return 12;
    if (fputc('x', f) == EOF) return 13;
    if (fclose(f) != 0) return 14;
    return 0;
}
