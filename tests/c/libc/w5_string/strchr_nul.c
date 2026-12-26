// FEATURES: libc.string.strchr
// ORACLE: any
// C23 7.26.5.2: strchr finds the first occurrence; c == 0 matches the
// terminating null.
#include <string.h>

int main(void) {
    const char *s = "hello";

    if (strchr(s, 'l') != s + 2) return 1;
    if (strchr(s, 'h') != s) return 2;
    if (strchr(s, 'x') != NULL) return 3;
    if (strchr(s, 0) != s + 5) return 4;     /* the terminator */
    if (strchr("", 'a') != NULL) return 5;
    if (strchr("", 0) == NULL) return 6;
    return 0;
}
