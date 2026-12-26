// FEATURES: libc.string.strncmp
// ORACLE: any
#include <string.h>

int main(void) {
    if (strncmp("abcdef", "abcxyz", 3) != 0) return 1;  /* only n bytes */
    if (strncmp("abcdef", "abcxyz", 4) >= 0) return 2;
    if (strncmp("abc", "abc", 100) != 0) return 3;     /* n past the end */
    if (strncmp("abc", "abd", 0) != 0) return 4;       /* n == 0 */
    if (strncmp("", "a", 1) >= 0) return 5;
    if (strncmp("a", "", 1) <= 0) return 6;
    return 0;
}
