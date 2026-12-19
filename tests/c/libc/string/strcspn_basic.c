// FEATURES: libc.string.strcspn
// ORACLE: any
#include <string.h>

int main(void) {
    if (strcspn("abcde", "dc") != 2) return 1;    /* 'c' at index 2 */
    if (strcspn("abcde", "") != 5) return 2;      /* empty set: whole string */
    if (strcspn("abcde", "xyz") != 5) return 3;   /* no member found */
    if (strcspn("", "abc") != 0) return 4;
    if (strcspn("hello", "h") != 0) return 5;     /* first char matches */
    return 0;
}
