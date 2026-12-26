// FEATURES: libc.string.memmove
// ORACLE: any
// C23 7.26.1.3: memmove copies as if through a temporary, so overlapping
// regions work in both directions.
#include <string.h>

int main(void) {
    char b[16];

    /* shift right: destination above source */
    strcpy(b, "abcdef");
    if (memmove(b + 2, b, 4) != b + 2) return 1;
    if (b[0] != 'a' || b[1] != 'b') return 2;  /* untouched */
    if (b[2] != 'a' || b[3] != 'b' || b[4] != 'c' || b[5] != 'd') return 3;

    /* shift left: destination below source */
    strcpy(b, "abcdef");
    if (memmove(b, b + 2, 4) != b) return 4;
    if (b[0] != 'c' || b[1] != 'd' || b[2] != 'e' || b[3] != 'f') return 5;
    if (b[4] != 'e' || b[5] != 'f') return 6;  /* beyond n: untouched */
    return 0;
}
