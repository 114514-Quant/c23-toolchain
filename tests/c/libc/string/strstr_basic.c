// FEATURES: libc.string.strstr
// ORACLE: any
#include <string.h>

int main(void) {
    const char *h = "abcdef";

    if (strstr(h, "abc") != h) return 1;          /* at the start */
    if (strstr(h, "cde") != h + 2) return 2;     /* in the middle */
    if (strstr(h, "def") != h + 3) return 3;     /* at the end */
    if (strstr(h, "abcdef") != h) return 4;      /* whole string */
    if (strstr(h, "") != h) return 5;            /* empty needle */
    if (strstr("", "") == NULL) return 6;
    return 0;
}
