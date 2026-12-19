// FEATURES: libc.string.strcoll
// ORACLE: any
#include <string.h>

int main(void) {
    /* in the "C" locale strcoll compares exactly like strcmp */
    if (strcoll("abc", "abc") != 0) return 1;
    if (strcoll("abc", "abd") >= 0) return 2;
    if (strcoll("abd", "abc") <= 0) return 3;
    if (strcoll("abc", "abcd") >= 0) return 4;
    if (strcoll("", "") != 0) return 5;
    /* sign agreement with strcmp on the same operands */
    if ((strcoll("b", "a") > 0) != (strcmp("b", "a") > 0)) return 6;
    return 0;
}
