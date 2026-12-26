// FEATURES: libc.string.strncmp
// ORACLE: any
// C23 7.26.2.4: strncmp compares at most n characters; n == 0 returns 0.
#include <string.h>

int main(void) {
    if (strncmp("abcdef", "abcxyz", 0) != 0) return 1;
    if (strncmp("abcdef", "abcxyz", 3) != 0) return 2;
    if (strncmp("abcdef", "abcxyz", 4) >= 0) return 3;  /* 'd' < 'x' */
    if (strncmp("abc", "abc", 100) != 0) return 4;      /* n past the end */
    if (strncmp("", "a", 1) >= 0) return 5;
    if (strncmp("a", "", 1) <= 0) return 6;
    return 0;
}
