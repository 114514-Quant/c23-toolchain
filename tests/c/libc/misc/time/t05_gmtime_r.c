// FEATURES: libc.time.gmtime_r libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t t = 951782400;              /* 2000-02-29 00:00:00 UTC */
    struct tm tm;
    struct tm *r = gmtime_r(&t, &tm);
    if (r != &tm) return 1;
    if (tm.tm_year != 100 || tm.tm_mon != 1 || tm.tm_mday != 29) return 2;
    if (tm.tm_hour != 0 || tm.tm_min != 0 || tm.tm_sec != 0) return 3;
    if (tm.tm_wday != 2 || tm.tm_yday != 59) return 4;

    /* two live results at once, unlike gmtime's single static object */
    time_t u = 0;
    struct tm a, b;
    if (gmtime_r(&t, &a) == 0 || gmtime_r(&u, &b) == 0) return 5;
    if (a.tm_year != 100 || b.tm_year != 70) return 6;
    if (a.tm_mday != 29 || b.tm_mday != 1) return 7;
    return 0;
}
