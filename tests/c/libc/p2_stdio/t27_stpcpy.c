// FEATURES: libc.string_posix.stpcpy libc.string_posix.stpncpy
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <string.h>

int main(void) {
    char buf[32];
    char *end = stpcpy(buf, "hello");
    if (end != buf + 5) return 1;
    if (buf[5] != '\0') return 2;
    if (strcmp(buf, "hello") != 0) return 3;

    char b2[16];
    char *e2 = stpncpy(b2, "abc", 8);
    if (e2 != b2 + 3) return 4;           /* points at the NUL */
    if (b2[3] != '\0' || b2[7] != '\0') return 5;  /* padded */

    char b3[4];
    char *e3 = stpncpy(b3, "abcdef", 4);
    if (e3 != b3 + 4) return 6;           /* truncated: dst + n */
    if (b3[0] != 'a' || b3[3] != 'd') return 7;
    return 0;
}
