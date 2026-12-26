// FEATURES: libc.string.memset_explicit
// ORACLE: none   /* C23; host glibc (2.34) lacks memset_explicit - hand-checked */
#include <string.h>

int main(void) {
    unsigned char b[8];
    int i;

    /* same observable semantics as memset */
    if (memset_explicit(b, 0xAB, 8) != b) return 1;
    for (i = 0; i < 8; i++)
        if (b[i] != 0xAB) return 2;
    if (memset_explicit(b, 0, 0) != b) return 3;   /* n == 0 */
    if (b[0] != 0xAB) return 4;
    if (memset_explicit(b, 0, 8) != b) return 5;
    for (i = 0; i < 8; i++)
        if (b[i] != 0) return 6;
    return 0;
}
