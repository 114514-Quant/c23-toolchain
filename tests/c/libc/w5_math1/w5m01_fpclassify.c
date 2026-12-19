/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.fpclassify libc.math.FP_INFINITE libc.math.FP_NAN libc.math.FP_NORMAL libc.math.FP_SUBNORMAL libc.math.FP_ZERO libc.math.isfinite libc.math.isinf libc.math.isnan libc.math.isnormal libc.math.issubnormal libc.math.iscanonical
#include <math.h>
#include <float.h>
// EXIT: 0
int main(void) {
    volatile double vdz = 0.0;
    volatile float vfz = 0.0f;
    volatile long double vlz = 0.0L;

    /* double */
    if (fpclassify(0.0) != FP_ZERO) return 1;
    if (fpclassify(-0.0) != FP_ZERO) return 2;
    if (fpclassify(1.0) != FP_NORMAL) return 3;
    if (fpclassify(-1.5) != FP_NORMAL) return 4;
    if (fpclassify(DBL_MIN) != FP_NORMAL) return 5;
    if (fpclassify(DBL_MAX) != FP_NORMAL) return 6;
    if (fpclassify(DBL_TRUE_MIN) != FP_SUBNORMAL) return 7;
    if (fpclassify(0x1p-1023) != FP_SUBNORMAL) return 8;
    if (fpclassify((double)INFINITY) != FP_INFINITE) return 9;
    if (fpclassify(-(double)INFINITY) != FP_INFINITE) return 10;
    if (fpclassify((double)NAN) != FP_NAN) return 11;

    /* float */
    if (fpclassify(0.0f) != FP_ZERO) return 12;
    if (fpclassify(1.0f) != FP_NORMAL) return 13;
    if (fpclassify(FLT_MIN) != FP_NORMAL) return 14;
    if (fpclassify(FLT_TRUE_MIN) != FP_SUBNORMAL) return 15;
    if (fpclassify((float)INFINITY) != FP_INFINITE) return 16;
    if (fpclassify((float)NAN) != FP_NAN) return 17;

    /* long double */
    if (fpclassify(0.0L) != FP_ZERO) return 18;
    if (fpclassify(1.0L) != FP_NORMAL) return 19;
    if (fpclassify(LDBL_MIN) != FP_NORMAL) return 20;
    if (fpclassify(LDBL_TRUE_MIN) != FP_SUBNORMAL) return 21;
    if (fpclassify(1.0L / vlz) != FP_INFINITE) return 22;
    if (fpclassify(vlz / vlz) != FP_NAN) return 23;

    /* classification macros agree with fpclassify */
    if (!isfinite(1.0) || !isfinite(DBL_TRUE_MIN)) return 24;
    if (isfinite((double)INFINITY) || isfinite((double)NAN)) return 25;
    if (!isinf((double)INFINITY) || isinf(1.0)) return 26;
    if (!isnan((double)NAN) || isnan(1.0)) return 27;
    if (!isnormal(1.0) || isnormal(LDBL_TRUE_MIN) || isnormal(0.0)) return 28;
    if (!issubnormal(LDBL_TRUE_MIN) || issubnormal(LDBL_MIN)) return 29;
    if (!iszero(0.0) || !iszero(-0.0) || iszero(1.0)) return 30;
    if (!iscanonical(1.0) || !iscanonical(LDBL_TRUE_MIN)) return 31;
    if (!isfinite(1.0f) || !isfinite(1.0L)) return 32;
    if (!isinf((double)INFINITY) || !isnan((double)NAN)) return 33;
    return 0;
}
