// FEATURES: libc.string.strxfrm
// ORACLE: any
#include <string.h>

int main(void) {
    char d[16];
    char e[1] = {'Z'};
    char f[4];
    size_t r;

    /* in the "C" locale the transformation is the identity */
    if (strxfrm(d, "abcdef", sizeof d) != 6) return 1;
    if (strcmp(d, "abcdef") != 0) return 2;
    /* n == 0: s1 is untouched, the full length is returned */
    if (strxfrm(e, "abcdef", 0) != 6) return 3;
    if (e[0] != 'Z') return 4;
    /* truncated: the return value is still the full transformed length */
    r = strxfrm(f, "abcdef", 4);
    if (r != 6) return 5;
    return 0;
}
