// FEATURES: libc.string.memcmp
// ORACLE: any
// C23 7.26.2.1: memcmp compares as unsigned char; n == 0 returns 0.
#include <string.h>

int main(void) {
    static const char hi[2] = {(char)0xFF, 0};
    static const char lo[2] = {0x01, 0};

    if (memcmp(lo, hi, 1) >= 0) return 1;    /* 0x01 < 0xFF unsigned */
    if (memcmp(hi, lo, 1) <= 0) return 2;
    if (memcmp(lo, lo, 0) != 0) return 3;
    if (memcmp("abc", "abc", 3) != 0) return 4;
    if (memcmp("abc", "abd", 2) != 0) return 5; /* difference at byte 3 */
    return 0;
}
