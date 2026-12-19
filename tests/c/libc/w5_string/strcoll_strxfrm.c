// FEATURES: libc.string.strcoll libc.string.strxfrm
// ORACLE: any
// C23 7.26.2.6 / 7.26.1.10: in the "C" locale strcoll compares like
// strcmp and strxfrm is the identity transformation returning
// strlen(s2); with n == 0 the destination is untouched.
#include <string.h>

int main(void) {
    char d[8];

    if (strcoll("abc", "abd") >= 0) return 1;
    if (strcoll("abc", "abc") != 0) return 2;
    if (strcoll("b", "a") <= 0) return 3;

    if (strxfrm(d, "abc", sizeof d) != 3) return 4;
    if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != 0) return 5;
    if (strxfrm(d, "abcdef", 0) != 6) return 6; /* n == 0: d untouched */
    return 0;
}
