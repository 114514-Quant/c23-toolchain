// FEATURES: libc.string.memcmp
// ORACLE: any
#include <string.h>

int main(void) {
    /* the first differing byte decides the sign; only the sign is specified */
    if (memcmp("\x01\x02", "\x01\x03", 2) >= 0) return 1;
    if (memcmp("\x01\x03", "\x01\x02", 2) <= 0) return 2;
    if (memcmp("\xff", "\x01", 1) <= 0) return 3;   /* compared as unsigned char */
    if (memcmp("a\x00", "a\x01", 2) >= 0) return 4;
    return 0;
}
