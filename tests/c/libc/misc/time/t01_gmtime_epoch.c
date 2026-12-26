// FEATURES: libc.time.gmtime libc.time.struct_tm libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t t = 0;
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    if (tm->tm_year != 70) return 2;   /* 1970 - 1900 */
    if (tm->tm_mon != 0) return 3;
    if (tm->tm_mday != 1) return 4;
    if (tm->tm_hour != 0 || tm->tm_min != 0 || tm->tm_sec != 0) return 5;
    if (tm->tm_wday != 4) return 6;   /* Thursday */
    if (tm->tm_yday != 0) return 7;
    return 0;
}
