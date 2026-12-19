// FEATURES: libc.time.gmtime libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t t = 2000000000;             /* 2033-05-18 03:33:20 UTC */
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    if (tm->tm_year != 133) return 2;
    if (tm->tm_mon != 4) return 3;
    if (tm->tm_mday != 18) return 4;
    if (tm->tm_hour != 3 || tm->tm_min != 33 || tm->tm_sec != 20) return 5;
    if (tm->tm_wday != 3) return 6;    /* Wednesday */
    if (tm->tm_yday != 137) return 7;

    t = 1234567890;                    /* 2009-02-13 23:31:30 UTC */
    tm = gmtime(&t);
    if (tm == 0) return 8;
    if (tm->tm_year != 109 || tm->tm_mon != 1 || tm->tm_mday != 13) return 9;
    if (tm->tm_hour != 23 || tm->tm_min != 31 || tm->tm_sec != 30) return 10;
    if (tm->tm_wday != 5 || tm->tm_yday != 43) return 11;   /* Friday */
    return 0;
}
