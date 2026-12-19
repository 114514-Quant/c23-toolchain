// FEATURES: libc.string.strstr
// ORACLE: any
// C23 7.26.5.8: strstr locates the first occurrence of s2 in s1; an empty
// s2 matches the start of s1.
#include <string.h>

int main(void) {
    const char *s = "abcabc";

    if (strstr(s, "") != s) return 1;
    if (strstr("", "a") != NULL) return 2;
    if (strstr("", "") == NULL) return 3;
    if (strstr(s, "cab") != s + 2) return 4;
    if (strstr(s, "abc") != s) return 5;
    if (strstr(s, "xyz") != NULL) return 6;
    if (strstr(s, "abcabcx") != NULL) return 7; /* needle longer */
    return 0;
}
