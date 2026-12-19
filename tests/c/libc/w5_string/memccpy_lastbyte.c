// FEATURES: libc.string.memccpy
// ORACLE: any
// C23 7.26.1.2: the stop character may be the last of the n bytes; the
// returned pointer is one past the copy of c. c is converted to unsigned
// char, so 0x141 must match 0x41.
#include <string.h>

int main(void) {
    char d[8];

    if (memccpy(d, "abcdef", 'f', 6) != d + 6) return 1;
    if (d[5] != 'f') return 2;
    if (memccpy(d, "xAy", 0x141, 3) != d + 2) return 3;
    if (d[0] != 'x' || d[1] != 'A') return 4;
    return 0;
}
