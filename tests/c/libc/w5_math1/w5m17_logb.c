/* ORACLE: glibc 2.34 (logb, C23 7.12.6.3; IEEE 754 logB: logb(+-inf) = +inf) */
// FEATURES: libc.math.logb libc.math.logbf libc.math.logbl libc.math.isinf
#include <math.h>
// EXIT: 0
int main(void) {
    if (logb(1.0) != 0.0) return 1;
    if (logb(2.5) != 1.0) return 2;
    if (logb(0.75) != -1.0) return 3;
    if (logb(0x1p-1074) != -1074.0) return 4;
    if (logb(0.0) != -(double)INFINITY) return 5;
    if (logb(-0.0) != -(double)INFINITY) return 6;
    if (logb((double)INFINITY) != (double)INFINITY) return 7;
    if (logb(-(double)INFINITY) != (double)INFINITY) return 8;
    if (!isnan(logb((double)NAN))) return 9;
    if (logbf(2.5f) != 1.0f) return 10;
    if (logbl(2.5L) != 1.0L) return 11;
    return 0;
}
