// FEATURES: libc.string.memcpy
// ORACLE: any
// C23 7.26.1.1: byte-exact copy for odd (unaligned) offsets and sizes.
#include <string.h>

int main(void) {
    static const char pat[32] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
        16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
    };
    char d[40];
    int i;

    /* odd source offset */
    if (memcpy(d, pat + 3, 17) != d) return 1;
    for (i = 0; i < 17; i++)
        if ((unsigned char)d[i] != (unsigned char)(3 + i)) return 2;

    /* odd destination offset */
    if (memcpy(d + 5, pat + 1, 9) != d + 5) return 3;
    for (i = 0; i < 9; i++)
        if ((unsigned char)d[5 + i] != (unsigned char)(1 + i)) return 4;

    /* single byte at an odd offset */
    d[1] = 0;
    memcpy(d + 1, pat + 30, 1);
    if (d[1] != 30) return 5;
    return 0;
}
