// FEATURES: libc.string.strstr
// ORACLE: any
#include <string.h>

int main(void) {
    if (strstr("abcdef", "deg") != NULL) return 1;    /* no match */
    if (strstr("abcdef", "abcdefx") != NULL) return 2; /* needle longer */
    if (strstr("", "a") != NULL) return 3;
    if (strstr("ab", "b") == NULL) return 4;          /* last position matches */
    return 0;
}
