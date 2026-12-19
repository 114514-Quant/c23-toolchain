// FEATURES: libc.string.memcpy
// ORACLE: any
// C23 7.26.1.1: memcpy with n == 0 copies nothing and returns s1.
#include <string.h>

int main(void) {
    char d[8] = "1234567";

    if (memcpy(d, "abc", 0) != d) return 1;  /* returns s1 */
    if (d[0] != '1' || d[6] != '7') return 2; /* buffer untouched */
    return 0;
}
