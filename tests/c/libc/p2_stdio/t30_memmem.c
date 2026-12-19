// FEATURES: libc.string_posix.memmem
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _GNU_SOURCE 1 /* memmem()/strcasestr() are GNU extensions */
#include <string.h>

int main(void) {
    const char h[] = "abcabcabd";
    if (memmem(h, 9, "cab", 3) != h + 2) return 1;
    if (memmem(h, 9, "abd", 3) != h + 6) return 2;
    if (memmem(h, 9, "xyz", 3) != NULL) return 3;
    if (memmem(h, 9, "abcabcabde", 10) != NULL) return 4;  /* needle longer */
    if (memmem(h, 9, "", 0) != h) return 5;                /* empty needle */
    if (memmem(h, 0, "a", 1) != NULL) return 6;
    if (memmem(h, 9, "abcabcabd", 9) != h) return 7;
    return 0;
}
