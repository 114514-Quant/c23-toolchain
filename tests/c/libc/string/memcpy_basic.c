// FEATURES: libc.string.memcpy
// ORACLE: any
#include <string.h>

int main(void) {
    char d[8];
    if (memcpy(d, "abcdef", 7) != d) return 1;      /* returns dst */
    if (d[0] != 'a' || d[3] != 'd' || d[6] != 0) return 2;
    if (memcpy(d, "xy", 0) != d) return 3;           /* n == 0: no-op, returns dst */
    if (d[0] != 'a') return 4;                       /* nothing was copied */
    return 0;
}
