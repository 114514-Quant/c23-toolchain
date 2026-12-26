// FEATURES: libc.string.memccpy
// ORACLE: any
#include <string.h>

int main(void) {
    char d[16];
    char *r;

    r = memccpy(d, "abcdef", 'c', 16);
    if (r == NULL) return 1;                 /* 'c' found */
    if (r != d + 3) return 2;               /* pointer just past the copied 'c' */
    if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c') return 3;
    r = memccpy(d, "xyz", 'z', 3);
    if (r != d + 3) return 4;                /* found at the last of n bytes */
    if (d[2] != 'z') return 5;
    r = memccpy(d, "abc", 'a', 0);
    if (r != NULL) return 6;                 /* n == 0: nothing copied */
    return 0;
}
