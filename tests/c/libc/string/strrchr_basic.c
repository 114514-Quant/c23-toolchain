// FEATURES: libc.string.strrchr
// ORACLE: any
#include <string.h>

int main(void) {
    const char *s = "banana";

    if (strrchr(s, 'a') != s + 5) return 1;  /* last occurrence */
    if (strrchr(s, 'b') != s) return 2;
    if (strrchr(s, 'x') != NULL) return 3;
    if (strrchr(s, 0) != s + 6) return 4;    /* finds the terminator */
    if (strrchr("", 0) == NULL) return 5;
    return 0;
}
