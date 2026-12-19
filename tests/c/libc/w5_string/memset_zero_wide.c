// FEATURES: libc.string.memset
// ORACLE: any
// C23 7.26.6.1: memset with n == 0 changes nothing; c is converted to
// unsigned char, so 0x141 fills with 0x41.
#include <string.h>

int main(void) {
    char b[8] = "1234567";

    if (memset(b, 'x', 0) != b) return 1;
    if (b[0] != '1' || b[6] != '7') return 2;
    if (memset(b, 0x141, 4) != b) return 3;  /* truncates to 'A' */
    if (b[0] != 'A' || b[3] != 'A') return 4;
    if (b[4] != '5' || b[6] != '7') return 5; /* beyond n untouched */
    return 0;
}
