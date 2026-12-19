// FEATURES: libc.strings.bzero libc.strings.bcmp libc.strings.bcopy libc.strings.index libc.strings.rindex libc.strings.ffs
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stddef.h>
#include <strings.h>

int main(void) {
    char buf[16];
    for (int i = 0; i < 16; i++) buf[i] = 'A';
    bzero(buf + 2, 4);
    for (int i = 0; i < 16; i++) {
        if (i >= 2 && i < 6) { if (buf[i] != 0) return 1; }
        else if (buf[i] != 'A') return 2;
    }

    char x[8] = "abcdefg";
    char y[8];
    bcopy(x + 1, x, 5);                   /* overlapping, forward */
    if (x[0] != 'b' || x[1] != 'c' || x[2] != 'd') return 3;

    bcopy("hello", y, 6);
    if (y[0] != 'h' || y[4] != 'o' || y[5] != 0) return 4;
    if (bcmp(y, "hello", 5) != 0) return 5;
    if (bcmp(y, "hellp", 5) == 0) return 6;

    if (index("hello", 'l') != (char *)0) {
        char *p = index("hello", 'l');
        if (p == NULL || p[0] != 'l' || p[1] != 'l') return 7;
    } else return 7;
    if (index("hello", 'z') != NULL) return 8;
    char *q = rindex("hello", 'l');
    if (q == NULL || q[1] != 'o') return 9;
    if (rindex("hello", 'z') != NULL) return 10;

    if (ffs(0) != 0) return 11;
    if (ffs(1) != 1) return 12;
    if (ffs(8) != 4) return 13;
    if (ffs(0x1000) != 13) return 14;
    if (ffs(-2147483647 - 1) != 32) return 15;  /* INT_MIN: bit 32 */
    return 0;
}
