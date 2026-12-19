// FEATURES: libc.time.strftime libc.time.struct_tm
// EXIT: 0
// ORACLE: any
#include <time.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    time_t t = 1704067200;             /* 2024-01-01 00:00:00 UTC */
    struct tm tm;
    if (gmtime_r(&t, &tm) == 0) return 1;

    char buf[64];
    size_t n = strftime(buf, sizeof buf, "%Y-%m-%d", &tm);
    if (n != 10) return 2;
    if (!streq(buf, "2024-01-01")) return 3;

    char small[11];
    if (strftime(small, 10, "%Y-%m-%d", &tm) != 0) return 4;  /* no room for NUL */
    if (strftime(small, 11, "%Y-%m-%d", &tm) != 10) return 5; /* exact fit */
    if (!streq(small, "2024-01-01")) return 6;

    if (strftime(small, 1, "%Y", &tm) != 0) return 7;         /* max 0/1: never fits */
    if (strftime(buf, 0, "%Y", &tm) != 0) return 8;
    return 0;
}
