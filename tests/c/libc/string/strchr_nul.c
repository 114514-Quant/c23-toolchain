// FEATURES: libc.string.strchr
// ORACLE: any
#include <string.h>

int main(void) {
    const char *s = "hello";

    /* searching for 0 finds the terminating null character */
    if (strchr(s, 0) != s + 5) return 1;
    if (strchr("", 0) == NULL) return 2;
    return 0;
}
