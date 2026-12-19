// FEATURES: libc.string.strncat
// ORACLE: any
#include <string.h>

int main(void) {
    char b[16] = "foo";

    /* at most n characters are appended, then one null is stored */
    if (strncat(b, "barbaz", 3) != b) return 1;
    if (b[3] != 'b' || b[4] != 'a' || b[5] != 'r') return 2;
    if (b[6] != 0) return 3;                 /* always terminated */
    if (b[7] != 0) return 4;                 /* nothing beyond the terminator */
    return 0;
}
