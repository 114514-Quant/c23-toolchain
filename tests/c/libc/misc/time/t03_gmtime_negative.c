// FEATURES: libc.time.gmtime libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t t = -1;                     /* 1969-12-31 23:59:59 UTC */
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    if (tm->tm_year != 69) return 2;
    if (tm->tm_mon != 11) return 3;
    if (tm->tm_mday != 31) return 4;
    if (tm->tm_hour != 23 || tm->tm_min != 59 || tm->tm_sec != 59) return 5;
    if (tm->tm_wday != 3) return 6;    /* Wednesday */
    if (tm->tm_yday != 364) return 7;  /* 1969 is not a leap year */
    return 0;
}
