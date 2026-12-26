/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.fabs libc.math.fabsf libc.math.fabsl libc.math.nan libc.math.signbit
#include <math.h>
#include <float.h>
// EXIT: 0
int main(void) {
    if (fabs(-0.0) != 0.0) return 1;
    if (signbit(fabs(-0.0))) return 2;
    if (fabs(-1.5) != 1.5) return 3;
    if (fabs(-DBL_TRUE_MIN) != DBL_TRUE_MIN) return 4;
    if (fabs(-DBL_MAX) != DBL_MAX) return 5;
    if (fabs(-(double)INFINITY) != (double)INFINITY) return 6;
    if (!isnan(fabs((double)NAN))) return 7;
    if (signbit(fabs(-(double)NAN))) return 8;
    if (fabsf(-0.0f) != 0.0f) return 9;
    if (signbit(fabsf(-0.0f))) return 10;
    if (fabsf(-1.5f) != 1.5f) return 11;
    if (fabsf(-FLT_TRUE_MIN) != FLT_TRUE_MIN) return 12;
    if (fabsl(-0.0L) != 0.0L) return 13;
    if (signbit(fabsl(-0.0L))) return 14;
    if (fabsl(-1.5L) != 1.5L) return 15;
    if (fabsl(-LDBL_TRUE_MIN) != LDBL_TRUE_MIN) return 16;
    if (!isnan(nan(""))) return 17;
    if (!isnan(nan("1"))) return 18;
    if (!isnan(nanf(""))) return 19;
    if (!isnan(nanl(""))) return 20;
    return 0;
}
