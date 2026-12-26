// FEATURES: libc.string.strspn
// ORACLE: any
#include <string.h>

int main(void) {
    if (strspn("abcde", "cba") != 3) return 1;   /* a, b, c all in the set */
    if (strspn("abcde", "ab") != 2) return 2;     /* 'c' not in the set */
    if (strspn("abcde", "") != 0) return 3;       /* empty set */
    if (strspn("", "abc") != 0) return 4;         /* empty string */
    if (strspn("xyz", "xyzabc") != 3) return 5;   /* whole string */
    return 0;
}
