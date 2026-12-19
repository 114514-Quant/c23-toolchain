// FEATURES: libc.string.strncpy
// ORACLE: any
// C23 7.26.2.5: if s2 is exactly n characters, strncpy writes no null
// terminator; the destination beyond n bytes is untouched.
#include <string.h>

int main(void) {
    char d[8];
    int i;

    for (i = 0; i < 8; i++)
        d[i] = 'Q';
    if (strncpy(d, "abcde", 5) != d) return 1;
    if (d[0] != 'a' || d[4] != 'e') return 2;
    if (d[5] != 'Q') return 3;               /* no terminator written */

    if (strncpy(d, "ab", 5) != d) return 4;
    if (d[0] != 'a' || d[1] != 'b') return 5;
    if (d[2] != 0 || d[4] != 0) return 6;    /* zero-padded */
    if (d[5] != 'Q') return 7;               /* padding stops at n */
    return 0;
}
