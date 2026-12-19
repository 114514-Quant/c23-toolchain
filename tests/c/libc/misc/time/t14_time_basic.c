// FEATURES: libc.time.time libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t a = time(0);
    if (a == (time_t)-1) return 1;
    if (a < 1600000000) return 2;                  /* later than 2020-09-13 */

    time_t b = 0;
    if (time(&b) != b) return 3;
    if (b < a) return 4;

    time_t c = time(&b);
    if (c != b) return 5;
    if (c < a) return 6;
    return 0;
}
