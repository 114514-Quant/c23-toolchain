// FEATURES: libc.time.timegm libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

static time_t mk(int y, int mo, int d, int h, int mi, int s) {
    struct tm tm;
    tm.tm_year = y - 1900;
    tm.tm_mon = mo - 1;
    tm.tm_mday = d;
    tm.tm_hour = h;
    tm.tm_min = mi;
    tm.tm_sec = s;
    tm.tm_wday = 0;
    tm.tm_yday = 0;
    tm.tm_isdst = 0;
    return timegm(&tm);
}

int main(void) {
    if (mk(1970, 1, 1, 0, 0, 0) != 0) return 1;
    if (mk(1970, 1, 1, 1, 0, 0) != 3600) return 2;
    if (mk(1969, 12, 31, 23, 59, 59) != -1) return 3;
    if (mk(2000, 2, 29, 12, 34, 56) != 951827696) return 4;
    if (mk(2020, 1, 1, 0, 0, 0) != 1577836800) return 5;
    if (mk(2038, 1, 19, 3, 14, 8) != 2147483648) return 6;  /* past 32-bit INT32_MAX */

    /* inverse of gmtime */
    time_t t = 1600000000;
    struct tm tm;
    if (gmtime_r(&t, &tm) == 0) return 7;
    if (timegm(&tm) != t) return 8;
    return 0;
}
