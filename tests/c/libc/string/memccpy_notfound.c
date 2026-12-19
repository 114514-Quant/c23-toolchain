// FEATURES: libc.string.memccpy
// ORACLE: any
#include <string.h>

int main(void) {
    char d[8] = "XXXXXXX";

    /* 'z' does not occur in the first 2 bytes: exactly n bytes are copied,
       NULL is returned */
    if (memccpy(d, "ab", 'z', 2) != NULL) return 1;
    if (d[0] != 'a' || d[1] != 'b') return 2;
    if (d[2] != 'X') return 3;               /* nothing beyond n bytes */
    /* c == 0 terminates the source string: found at index 2 */
    if (memccpy(d, "ab", 0, 8) != d + 3) return 4;
    if (d[2] != 0) return 5;
    return 0;
}
