// FEATURES: libc.string.memset
// ORACLE: any
#include <string.h>

int main(void) {
    char b[8] = "xxxxxxxx";
    int i;

    if (memset(b, 'a', 3) != b) return 1;   /* returns dst */
    if (b[0] != 'a' || b[2] != 'a') return 2;
    if (b[3] != 'x') return 3;               /* beyond n untouched */
    if (memset(b, 'b', 0) != b) return 4;    /* n == 0 */
    if (b[0] != 'a') return 5;
    if (memset(b, 0, 8) != b) return 6;
    for (i = 0; i < 8; i++)
        if (b[i] != 0) return 7;
    return 0;
}
