// FEATURES: libc.math.cbrt libc.math.cbrtf libc.math.cbrtl libc.math.hypot libc.math.hypotf libc.math.hypotl
#include <math.h>
// EXIT: 0
int main(void) {
    if (cbrt(8.0) != 2.0) return 1;
    if (cbrt(-8.0) != -2.0) return 2;
    if (cbrt(0.0) != 0.0) return 3;
    if (cbrtf(64.0f) != 4.0f) return 4;
    if (cbrtf(-8.0f) != -2.0f) return 5;
    if (cbrtl(125.0L) != 5.0L) return 6;
    if (cbrtl(-1.0L) != -1.0L) return 7;
    if (cbrt(1.0) != 1.0) return 8;
    if (hypot(3.0, 4.0) != 5.0) return 9;
    if (hypot(5.0, 12.0) != 13.0) return 10;
    if (hypot(0.0, 0.0) != 0.0) return 11;
    if (hypotf(3.0f, 4.0f) != 5.0f) return 12;
    if (hypotl(6.0L, 8.0L) != 10.0L) return 13;
    /* no overflow for large args */
    if (hypot(1e300, 1e300) < 1e300) return 14;
    if (hypot(INFINITY, 1.0) != INFINITY) return 15;
    return 0;
}
