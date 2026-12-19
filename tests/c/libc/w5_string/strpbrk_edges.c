// FEATURES: libc.string.strpbrk
// ORACLE: any
// C23 7.26.5.5: strpbrk locates the first occurrence of any character
// from s2; an empty s2 yields NULL.
#include <string.h>

int main(void) {
    const char *s = "hello";

    if (strpbrk(s, "") != NULL) return 1;
    if (strpbrk(s, "le") != s + 1) return 2;
    if (strpbrk(s, "ol") != s + 2) return 3;
    if (strpbrk(s, "xyz") != NULL) return 4;
    if (strpbrk("", "a") != NULL) return 5;
    return 0;
}
