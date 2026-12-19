// FEATURES: libc.string_posix.strcasestr
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _GNU_SOURCE 1 /* memmem()/strcasestr() are GNU extensions */
#include <string.h>

int main(void) {
    const char h[] = "The Quick Brown Fox";
    if (strcasestr(h, "quick") != h + 4) return 1;
    if (strcasestr(h, "QUICK") != h + 4) return 2;
    if (strcasestr(h, "brown fox") != h + 10) return 3;
    if (strcasestr(h, "zebra") != NULL) return 4;
    if (strcasestr(h, "") != h) return 5;          /* empty needle */
    if (strcasestr("", "a") != NULL) return 6;
    if (strcasestr("aaa", "aaaa") != NULL) return 7;
    return 0;
}
