// FEATURES: libc.string.memset_explicit
// ORACLE: any
// C23 7.26.6.2: memset_explicit behaves like memset (n == 0: no-op) but
// stores through volatile lvalues so the fill cannot be elided.
#include <string.h>

int main(void) {
    char b[8] = "1234567";

    if (memset_explicit(b, 'q', 0) != b) return 1;
    if (b[0] != '1' || b[6] != '7') return 2;
    if (memset_explicit(b, 0xA5, 7) != b) return 3;
    if ((unsigned char)b[0] != 0xA5 || (unsigned char)b[6] != 0xA5) return 4;
    return 0;
}
