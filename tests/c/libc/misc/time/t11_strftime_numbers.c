// FEATURES: libc.time.strftime libc.time.timegm libc.time.struct_tm
// EXIT: 0
// ORACLE: any
#include <time.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static struct tm date(int y, int mo, int d) {
    struct tm tm;
    tm.tm_year = y - 1900;
    tm.tm_mon = mo - 1;
    tm.tm_mday = d;
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    tm.tm_wday = 0;
    tm.tm_yday = 0;
    tm.tm_isdst = 0;
    time_t t = timegm(&tm);
    gmtime_r(&t, &tm);                 /* fill tm_wday / tm_yday */
    return tm;
}

int main(void) {
    char buf[64];
    struct tm tm = date(2024, 1, 1);   /* Monday */
    strftime(buf, sizeof buf, "%j %w %U %W", &tm);
    if (!streq(buf, "001 1 00 01")) return 1;

    tm = date(2024, 7, 4);             /* Thursday */
    strftime(buf, sizeof buf, "%j %w %U %W", &tm);
    if (!streq(buf, "186 4 26 27")) return 2;

    tm = date(1999, 12, 31);           /* Friday */
    strftime(buf, sizeof buf, "%j %w %U %W", &tm);
    if (!streq(buf, "365 5 52 52")) return 3;

    tm = date(1970, 1, 1);             /* Thursday */
    strftime(buf, sizeof buf, "%j %w %U %W", &tm);
    if (!streq(buf, "001 4 00 00")) return 4;
    return 0;
}
