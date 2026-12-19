/* ORACLE: glibc 2.34 (ilogb, C23 7.12.6.4; FP_ILOGB0=INT_MIN, FP_ILOGBNAN=INT_MAX) */
// FEATURES: libc.math.ilogb libc.math.ilogbf libc.math.ilogbl libc.math.llogb libc.math.llogbf libc.math.llogbl
#include <limits.h>
#include <math.h>
// EXIT: 0
int main(void) {
    if (ilogb(1.0) != 0) return 1;
    if (ilogb(2.0) != 1) return 2;
    if (ilogb(0.5) != -1) return 3;
    if (ilogb(0.75) != -1) return 4;
    if (ilogb(0x1p-1074) != -1074) return 5;
    if (ilogb(0.0) != FP_ILOGB0) return 6;
    if (ilogb(-0.0) != FP_ILOGB0) return 7;
    if (ilogb((double)INFINITY) != INT_MAX) return 8;
    if (ilogb((double)NAN) != FP_ILOGBNAN) return 9;
    if (ilogbf(2.0f) != 1) return 10;
    if (ilogbl(2.0L) != 1) return 11;
    if (llogb(2.0) != 1) return 12;
    if (llogbf(2.0f) != 1) return 13;
    if (llogbl(2.0L) != 1) return 14;
    return 0;
}
