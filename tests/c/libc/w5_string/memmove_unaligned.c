// FEATURES: libc.string.memmove
// ORACLE: any
// C23 7.26.1.3: byte-exact copy at odd offsets, forward and backward.
#include <string.h>

int main(void) {
    static const char pat[24] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
        12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
    };
    char d[32];
    int i;

    if (memmove(d, pat + 5, 13) != d) return 1;
    for (i = 0; i < 13; i++)
        if ((unsigned char)d[i] != (unsigned char)(5 + i)) return 2;

    /* backward copy: destination above source, odd offsets */
    if (memmove(d + 7, d + 1, 9) != d + 7) return 3;
    for (i = 0; i < 9; i++)
        if ((unsigned char)d[i + 7] != (unsigned char)(6 + i)) return 4;
    return 0;
}
