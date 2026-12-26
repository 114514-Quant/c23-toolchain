// FEATURES: libc.string.strrchr
// ORACLE: any
// C23 7.26.5.6: strrchr finds the last occurrence of c.
#include <string.h>

int main(void) {
    const char *s = "banana";

    if (strrchr(s, 'a') != s + 5) return 1;
    if (strrchr(s, 'b') != s) return 2;
    if (strrchr(s, 'x') != NULL) return 3;
    if (strrchr(s, 0) != s + 6) return 4;    /* the terminator is last */
    return 0;
}
