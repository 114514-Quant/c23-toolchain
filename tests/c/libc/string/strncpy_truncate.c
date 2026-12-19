// FEATURES: libc.string.strncpy
// ORACLE: any
#include <string.h>

int main(void) {
    char d[4] = "XXXX";

    /* source at least as long as n: no null terminator is stored */
    strncpy(d, "abcdef", 3);
    if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c') return 1;
    if (d[3] != 'X') return 2;               /* untouched */
    /* n == 0: nothing is copied */
    if (strncpy(d, "ab", 0) != d) return 3;
    if (d[0] != 'a') return 4;
    return 0;
}
