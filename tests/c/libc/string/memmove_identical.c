// FEATURES: libc.string.memmove
// ORACLE: any
#include <string.h>

int main(void) {
    char b[8] = "abcdefg";

    /* identical source and destination is allowed for memmove */
    if (memmove(b, b, 5) != b) return 1;
    if (b[0] != 'a' || b[4] != 'e' || b[5] != 'f') return 2;
    /* n == 0: no bytes are accessed */
    if (memmove(b + 1, b + 3, 0) != b + 1) return 3;
    if (b[1] != 'b') return 4;
    return 0;
}
