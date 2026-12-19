// FEATURES: libc.string.strcspn
// ORACLE: any
// C23 7.26.5.3: strcspn returns the length of the initial span consisting
// of characters NOT from s2.
#include <string.h>

int main(void) {
    if (strcspn("abcde", "") != 5) return 1; /* nothing can stop it */
    if (strcspn("", "abc") != 0) return 2;
    if (strcspn("abcde", "dc") != 2) return 3;
    if (strcspn("abcde", "xyz") != 5) return 4;
    return 0;
}
