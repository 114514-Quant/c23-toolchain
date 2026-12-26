// FEATURES: libc.string.strcmp
// ORACLE: any
#include <string.h>

int main(void) {
    /* a string is less than any string it is a prefix of */
    if (strcmp("abc", "abcd") >= 0) return 1;
    if (strcmp("abcd", "abc") <= 0) return 2;
    if (strcmp("", "a") >= 0) return 3;
    if (strcmp("a", "") <= 0) return 4;
    return 0;
}
