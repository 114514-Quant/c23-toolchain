// FEATURES: libc.string.memmove
// ORACLE: any
// C23 7.26.1.3: memmove with n == 0 and with s1 == s2 copies nothing.
#include <string.h>

int main(void) {
    char b[8] = "abcdefg";

    if (memmove(b, b, 0) != b) return 1;
    if (b[0] != 'a' || b[6] != 'g') return 2;
    if (memmove(b, b, 7) != b) return 3;     /* identical: no-op */
    if (b[0] != 'a' || b[6] != 'g') return 4;
    return 0;
}
