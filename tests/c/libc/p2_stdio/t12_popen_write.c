// FEATURES: libc.stdio_posix.popen libc.stdio_posix.pclose
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>

int main(void) {
    FILE *f = popen("cat > t12.out", "w");
    if (f == NULL) return 1;
    if (fputs("via pipe\n", f) == EOF) return 2;
    if (pclose(f) != 0) return 3;

    FILE *r = fopen("t12.out", "r");
    if (r == NULL) return 4;
    char buf[32];
    if (fgets(buf, sizeof buf, r) == NULL) return 5;
    if (strcmp(buf, "via pipe\n") != 0) return 6;
    fclose(r);
    return 0;
}
