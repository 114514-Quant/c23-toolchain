// FEATURES: libc.string.memchr
// ORACLE: any
// C23 7.26.5.1: memchr finds c (converted to unsigned char) within the
// first n bytes; n == 0 finds nothing.
#include <string.h>

int main(void) {
    static const char b[6] = {'a', 'b', 'c', 'a', 'b', 0};

    if (memchr(b, 'a', 6) != b) return 1;
    if (memchr(b + 1, 'a', 2) != NULL) return 2;
    if (memchr(b + 3, 'a', 3) != b + 3) return 3;
    if (memchr(b, 'c', 2) != NULL) return 4; /* 'c' is at index 2 >= n */
    if (memchr(b, 0, 6) != b + 5) return 5;
    if (memchr(b, 'a', 0) != NULL) return 6;
    return 0;
}
