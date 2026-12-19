// FEATURES: libc.string.memchr
// ORACLE: any
#include <string.h>

int main(void) {
    const char s[] = "hello";

    if (memchr(s, 'l', 5) != s + 2) return 1;   /* first occurrence */
    if (memchr(s, 'h', 5) != s) return 2;
    if (memchr(s, 'o', 4) != NULL) return 3;   /* 'o' lies beyond the first 4 bytes */
    if (memchr(s, 'o', 5) != s + 4) return 4;
    if (memchr(s, 'x', 5) != NULL) return 5;
    if (memchr(s, 'h', 0) != NULL) return 6;    /* n == 0 */
    if (memchr("", 0, 1) == NULL) return 7;     /* finds the null byte */
    return 0;
}
