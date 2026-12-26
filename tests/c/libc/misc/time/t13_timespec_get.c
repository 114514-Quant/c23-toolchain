// FEATURES: libc.time.timespec_get libc.time.timespec_getres libc.time.struct_timespec libc.time.TIME_UTC
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) return 1;
    if (ts.tv_sec < 1600000000) return 2;          /* later than 2020-09-13 */
    if (ts.tv_nsec < 0 || ts.tv_nsec > 999999999) return 3;

    struct timespec res;
    if (timespec_getres(&res, TIME_UTC) != TIME_UTC) return 4;
    if (res.tv_sec < 0 || res.tv_nsec < 0) return 5;
    if (res.tv_sec == 0 && res.tv_nsec == 0) return 6;

    if (timespec_get(&ts, 0) != 0) return 7;       /* invalid base -> 0 */
    if (timespec_get(&ts, 999) != 0) return 8;
    return 0;
}
