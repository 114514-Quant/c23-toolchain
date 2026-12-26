/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.fpclassify libc.math.FP_INFINITE libc.math.FP_NAN libc.math.FP_NORMAL libc.math.FP_SUBNORMAL libc.math.FP_ZERO libc.math.isfinite libc.math.isinf libc.math.isnan libc.math.isnormal libc.math.issubnormal libc.math.iszero libc.math.iscanonical
#include <math.h>
#include <float.h>
// EXIT: 0
int main(void) {
    /* normal */
    if (fpclassify(1.0) != FP_NORMAL) return 1;
    if (!isnormal(1.0)) return 2;
    if (isfinite(1.0) == 0) return 3;
    if (isinf(1.0)) return 4;
    if (isnan(1.0)) return 5;
    if (!iscanonical(1.0)) return 6;

    /* zero */
    if (fpclassify(0.0) != FP_ZERO) return 7;
    if (!iszero(0.0)) return 8;
    if (!iszero(-0.0)) return 9;
    if (isnormal(0.0)) return 10;

    /* infinity */
    if (fpclassify(INFINITY) != FP_INFINITE) return 11;
    if (!isinf(INFINITY)) return 12;
    if (isfinite(INFINITY)) return 13;
    if (isnormal(INFINITY)) return 14;

    /* NaN */
    if (fpclassify(NAN) != FP_NAN) return 15;
    if (!isnan(NAN)) return 16;
    if (isinf(NAN)) return 17;
    if (isnormal(NAN)) return 18;

    /* subnormal */
    if (fpclassify(5e-324) != FP_SUBNORMAL) return 19;
    if (!issubnormal(5e-324)) return 20;
    if (isnormal(5e-324)) return 21;
    if (fpclassify(DBL_MIN) != FP_NORMAL) return 22;

    /* float and long double arguments */
    if (fpclassify(1.0f) != FP_NORMAL) return 23;
    if (fpclassify(1.0L) != FP_NORMAL) return 24;
    if (!isnan(NAN + 0.0f)) return 25;
    if (isinf(1.0L/0.0L) == 0) return 26;
    return 0;
}
