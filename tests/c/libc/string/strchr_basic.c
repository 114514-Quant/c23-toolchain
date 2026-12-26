// FEATURES: libc.string.strchr
// ORACLE: any
#include <string.h>

int main(void) {
    const char *s = "hello";

    if (strchr(s, 'l') != s + 2) return 1;   /* first occurrence */
    if (strchr(s, 'h') != s) return 2;
    if (strchr(s, 'x') != NULL) return 3;    /* not found */
    if (strchr("", 'a') != NULL) return 4;
    return 0;
}
