// FEATURES: libc.string.strcmp
// ORACLE: any
// C23 7.26.2.2: strcmp compares as unsigned char and stops at the first
// difference or at the terminating null.
#include <string.h>

int main(void) {
    static const char a[2] = {(char)0x80, 0};
    static const char b[2] = {0x01, 0};

    if (strcmp(a, b) <= 0) return 1;         /* 0x80 > 0x01 unsigned */
    if (strcmp(b, a) >= 0) return 2;
    if (strcmp("abc", "abc") != 0) return 3;
    if (strcmp("abc\0d", "abc") != 0) return 4; /* embedded null ends it */
    if (strcmp("", "a") >= 0) return 5;
    if (strcmp("a", "") <= 0) return 6;
    return 0;
}
