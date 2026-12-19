// FEATURES: libc.string.strspn
// ORACLE: any
// C23 7.26.5.7: strspn returns the length of the initial span consisting
// of characters from s2.
#include <string.h>

int main(void) {
    if (strspn("abcde", "") != 0) return 1;
    if (strspn("", "abc") != 0) return 2;
    if (strspn("abcde", "cba") != 3) return 3;
    if (strspn("abcde", "abcde") != 5) return 4;
    if (strspn("xyz", "abc") != 0) return 5;
    return 0;
}
