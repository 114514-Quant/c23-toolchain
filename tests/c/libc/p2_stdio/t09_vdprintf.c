// FEATURES: libc.stdio_posix.vdprintf
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static int emit(int fd, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vdprintf(fd, fmt, ap);
    va_end(ap);
    return r;
}

int main(void) {
    FILE *f = fopen("t09.dat", "w");
    if (f == NULL) return 1;
    int fd = fileno(f);
    if (emit(fd, "%d+%d=%d\n", 2, 3, 5) != 6) return 2;
    if (fclose(f) != 0) return 3;
    f = fopen("t09.dat", "r");
    if (f == NULL) return 4;
    char buf[32];
    if (fgets(buf, sizeof buf, f) == NULL) return 5;
    if (strcmp(buf, "2+3=5\n") != 0) return 6;
    fclose(f);
    return 0;
}
