// FEATURES: libc.string.strcmp
// ORACLE: any
#include <string.h>

int main(void) {
    if (strcmp("", "") != 0) return 1;
    if (strcmp("a", "a") != 0) return 2;
    if (strcmp("abc", "abd") >= 0) return 3;
    if (strcmp("abd", "abc") <= 0) return 4;
    if (strcmp("A", "a") >= 0) return 5;      /* 'A' < 'a' in the C locale */
    {
        /* comparison stops at the first null */
        const char a[4] = {'a', 0, 'x', 0};
        if (strcmp(a, "a") != 0) return 6;
    }
    return 0;
}
