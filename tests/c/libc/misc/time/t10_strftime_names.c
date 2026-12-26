// FEATURES: libc.time.strftime libc.time.struct_tm
// EXIT: 0
// ORACLE: any
#include <time.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    time_t t = 951782400;              /* Tue 2000-02-29 00:00:00 UTC */
    struct tm tm;
    if (gmtime_r(&t, &tm) == 0) return 1;
    char buf[64];
    size_t n = strftime(buf, sizeof buf, "%a %A %b %B %p", &tm);
    if (n != 27) return 2;
    if (!streq(buf, "Tue Tuesday Feb February AM")) return 3;

    t = 1234567890;                    /* Fri 2009-02-13 23:31:30 UTC */
    if (gmtime_r(&t, &tm) == 0) return 4;
    n = strftime(buf, sizeof buf, "%a %A %b %B %p", &tm);
    if (!streq(buf, "Fri Friday Feb February PM")) return 5;

    t = 1600000000;                    /* Sun 2020-09-13 12:26:40 UTC */
    if (gmtime_r(&t, &tm) == 0) return 6;
    n = strftime(buf, sizeof buf, "%A %B %p", &tm);
    if (!streq(buf, "Sunday September PM")) return 7;
    return 0;
}
