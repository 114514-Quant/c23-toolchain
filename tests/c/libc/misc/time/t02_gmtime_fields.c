// FEATURES: libc.time.gmtime libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t t = 951782400;              /* 2000-02-29 00:00:00 UTC, leap day */
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    if (tm->tm_year != 100) return 2;
    if (tm->tm_mon != 1) return 3;
    if (tm->tm_mday != 29) return 4;
    if (tm->tm_hour != 0 || tm->tm_min != 0 || tm->tm_sec != 0) return 5;
    if (tm->tm_wday != 2) return 6;    /* Tuesday */
    if (tm->tm_yday != 59) return 7;   /* 31 Jan + 28 days before Feb 29 */
    return 0;
}
