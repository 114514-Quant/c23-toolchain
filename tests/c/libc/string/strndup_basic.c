// FEATURES: libc.string.strndup
// ORACLE: any
#include <string.h>

int main(void) {
    char *d = strndup("abcdef", 3);

    if (d == NULL) return 1;
    if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c') return 2;
    if (d[3] != 0) return 3;                   /* always null-terminated */
    {
        /* n larger than the source: the whole string is copied */
        char *e = strndup("xy", 10);
        if (e == NULL) return 4;
        if (e[0] != 'x' || e[1] != 'y' || e[2] != 0) return 5;
    }
    {
        /* n == 0: an empty string is returned */
        char *f = strndup("ab", 0);
        if (f == NULL) return 6;
        if (f[0] != 0) return 7;
    }
    return 0;
}
