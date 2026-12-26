// FEATURES: libc.string.strndup
// ORACLE: any
// C23 7.26.3.4: strndup copies at most n characters (never more than the
// length of s) and always terminates the copy.
#include <string.h>

int main(void) {
    char *p;

    p = strndup("abcdef", 3);
    if (p == NULL) return 1;
    if (p[0] != 'a' || p[1] != 'b' || p[2] != 'c' || p[3] != 0) return 2;

    p = strndup("abc", 10);                  /* n longer than s */
    if (p == NULL) return 3;
    if (p[0] != 'a' || p[2] != 'c' || p[3] != 0) return 4;

    p = strndup("abc", 0);                   /* n == 0: empty string */
    if (p == NULL) return 5;
    if (p[0] != 0) return 6;
    return 0;
}
