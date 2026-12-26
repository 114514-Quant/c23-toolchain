// FEATURES: libc.math.fdim libc.math.fdimf libc.math.fdiml
#include <math.h>
// EXIT: 0
int main(void) {
    if (fdim(3.0, 2.0) != 1.0) return 1;
    if (fdim(2.0, 3.0) != 0.0) return 2;
    if (fdim(2.0, 2.0) != 0.0) return 3;
    if (fdim(-2.0, -3.0) != 1.0) return 4;
    if (fdim(-3.0, -2.0) != 0.0) return 5;
    if (fdimf(2.5f, 1.25f) != 1.25f) return 6;
    if (fdimf(1.0f, 2.0f) != 0.0f) return 7;
    if (fdiml(3.5L, 1.0L) != 2.5L) return 8;
    if (fdiml(1.0L, 3.5L) != 0.0L) return 9;
    /* NaN -> NaN */
    if (!isnan(fdim(NAN, 1.0))) return 10;
    if (!isnan(fdim(1.0, NAN))) return 11;
    if (!isnan(fdimf(NAN, 1.0f))) return 12;
    return 0;
}
