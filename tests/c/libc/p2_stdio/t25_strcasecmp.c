// FEATURES: libc.strings.strcasecmp libc.strings.strncasecmp
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <strings.h>
#include <string.h>

int main(void) {
    if (strcasecmp("abc", "ABC") != 0) return 1;
    if (strcasecmp("", "") != 0) return 2;
    if (strcasecmp("a", "b") >= 0) return 3;
    if (strcasecmp("b", "a") <= 0) return 4;
    if (strcasecmp("abc", "abd") >= 0) return 5;
    if (strcasecmp("ABCDEF", "abcdefX") >= 0) return 6;  /* shorter < longer */
    if (strcasecmp("Hello", "helLo!") >= 0) return 7;

    if (strncasecmp("ABCDEF", "abcxyz", 3) != 0) return 8;
    if (strncasecmp("ABCDEF", "abcxyz", 4) >= 0) return 9;
    if (strncasecmp("abc", "abc", 100) != 0) return 10;
    if (strncasecmp("a", "b", 0) != 0) return 11;        /* n = 0: equal */
    return 0;
}
