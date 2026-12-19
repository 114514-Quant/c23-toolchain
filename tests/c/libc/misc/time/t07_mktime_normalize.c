// FEATURES: libc.time.mktime libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

static struct tm mk(int y, int mo, int d, int h, int mi, int s) {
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
    return tm;
}

int main(void) {
    /* out-of-range fields normalize; comparisons are between mktime calls on
       the same local time scale, so they hold in any time zone */
    struct tm a = mk(2020, 1, 1, 0, 0, 0);
    time_t t1 = mktime(&a);
    if (t1 == (time_t)-1) return 1;

    struct tm b = mk(2019, 12, 32, 0, 0, 0);   /* Dec 32 -> Jan 1 */
    time_t t2 = mktime(&b);
    if (t2 != t1) return 2;
    if (b.tm_year != 120 || b.tm_mon != 0 || b.tm_mday != 1) return 3;
    if (b.tm_hour != 0 || b.tm_min != 0 || b.tm_sec != 0) return 4;

    struct tm c = mk(2020, 1, 1, 25, 61, 61);  /* 25:61:61 -> next day 02:02:01 */
    time_t t3 = mktime(&c);
    if (t3 - t1 != 93721) return 5;            /* 25*3600 + 61*60 + 61 */
    if (c.tm_mday != 2 || c.tm_hour != 2 || c.tm_min != 2 || c.tm_sec != 1) return 6;
    if (c.tm_mon != 0 || c.tm_year != 120) return 7;

    struct tm d = mk(2020, 3, 0, 0, 0, 0);     /* day 0 -> last day of Feb */
    time_t t4 = mktime(&d);
    if (d.tm_mday != 29 || d.tm_mon != 1 || d.tm_year != 120) return 8;  /* 2020 leap */
    if (t4 - t1 != 59 * 86400) return 9;       /* Feb 29 is 59 days after Jan 1 */
    return 0;
}
