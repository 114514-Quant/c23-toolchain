// FEATURES: libc.string.memcmp
// ORACLE: any
#include <string.h>

int main(void) {
    if (memcmp("abc", "abc", 3) != 0) return 1;
    if (memcmp("abc", "abd", 3) >= 0) return 2;   /* 'c' < 'd' */
    if (memcmp("abd", "abc", 3) <= 0) return 3;
    if (memcmp("abc", "abd", 2) != 0) return 4;  /* only the first n bytes */
    if (memcmp("abc", "abd", 0) != 0) return 5;  /* n == 0 */
    {
        const unsigned char a[2] = {0, 1};
        const unsigned char b[2] = {0, 2};
        if (memcmp(a, b, 2) >= 0) return 6;      /* embedded nulls are compared */
    }
    return 0;
}
