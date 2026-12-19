// FEATURES: libc.time.asctime libc.time.gmtime libc.time.struct_tm
// EXIT: 0
// ORACLE: any
#include <time.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    time_t t = 0;
    char *s = asctime(gmtime(&t));
    if (s == 0) return 1;
    if (!streq(s, "Thu Jan  1 00:00:00 1970\n")) return 2;

    t = 951782400;                     /* 2000-02-29 00:00:00 UTC */
    s = asctime(gmtime(&t));
    if (s == 0) return 3;
    if (!streq(s, "Tue Feb 29 00:00:00 2000\n")) return 4;
    return 0;
}
