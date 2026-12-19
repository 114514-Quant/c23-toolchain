/* ORACLE: glibc 2.34 (fdim, C23 7.12.14.1) */
// FEATURES: libc.math.fdim libc.math.fdimf libc.math.fdiml libc.math.isnan
#include <math.h>
// EXIT: 0
int main(void) {
    if (fdim(3.0, 2.0) != 1.0) return 1;
    if (fdim(2.0, 3.0) != 0.0) return 2;
    if (fdim(-2.0, -3.0) != 1.0) return 3;
    if (fdim(-2.0, -1.0) != 0.0) return 4;
    if (fdim(2.0, 2.0) != 0.0) return 5;
    if (signbit(fdim(2.0, 2.0))) return 6;
    if (fdim(1.0, -1.0) != 2.0) return 7;
    if (fdim(-1.0, 1.0) != 0.0) return 8;
    if (!isnan(fdim((double)NAN, 1.0))) return 9;
    if (!isnan(fdim(1.0, (double)NAN))) return 10;
    if (fdimf(3.0f, 2.0f) != 1.0f) return 11;
    if (fdimf(2.0f, 3.0f) != 0.0f) return 12;
    if (!isnan(fdimf((float)NAN, 1.0f))) return 13;
    if (fdiml(3.0L, 2.0L) != 1.0L) return 14;
    if (fdiml(2.0L, 3.0L) != 0.0L) return 15;
    return 0;
}
