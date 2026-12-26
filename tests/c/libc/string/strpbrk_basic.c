// FEATURES: libc.string.strpbrk
// ORACLE: any
#include <string.h>

int main(void) {
    const char *s = "hello";

    if (strpbrk(s, "le") != s + 1) return 1;   /* 'e' at index 1 comes first */
    if (strpbrk(s, "o") != s + 4) return 2;
    if (strpbrk(s, "xyz") != NULL) return 3;
    if (strpbrk(s, "") != NULL) return 4;      /* empty set */
    if (strpbrk("", "a") != NULL) return 5;
    return 0;
}
