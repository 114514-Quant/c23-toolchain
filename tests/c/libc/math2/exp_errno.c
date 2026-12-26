// FEATURES: libc.math.exp
// EXIT: 0
// ORACLE: any
// exp() range errors: overflow to +inf and underflow to +0.0 must set
// errno = ERANGE (C23 7.12.1p5, math_errhandling & MATH_ERRNO), including
// the specialcase path for 709.78 < |x| < 1024 that the |x| >= 1024 check
// misses; finite results (normal or nonzero subnormal) must not touch errno.
#include <errno.h>
#include <math.h>
#include "aux/util.h"

int main(void) {
    /* overflow: +inf with ERANGE */
    errno = 0;
    if (!isinf(exp(710.0)) || signbit(exp(710.0))) return 1;
    if (errno != ERANGE) return 2;
    errno = 0;
    if (!isinf(exp(800.0)) || signbit(exp(800.0))) return 3;
    if (errno != ERANGE) return 4;
    if (!isinf(exp(1024.0)) || signbit(exp(1024.0))) return 5;
    if (errno != ERANGE) return 6;

    /* underflow: +0.0 with ERANGE */
    errno = 0;
    if (!m2_eq_d(exp(-746.0), 0x0.0p+0)) return 7;
    if (errno != ERANGE) return 8;
    errno = 0;
    if (!m2_eq_d(exp(-800.0), 0x0.0p+0)) return 9;
    if (errno != ERANGE) return 10;
    errno = 0;
    if (!m2_eq_d(exp(-1024.0), 0x0.0p+0)) return 11;
    if (errno != ERANGE) return 12;

    /* normal values: no errno */
    errno = 0;
    if (!m2_eq_d(exp(0.0), 0x1.0000000000000p+0)) return 13;
    if (errno != 0) return 14;
    errno = 0;
    if (!m2_ulp_d(exp(700.0), 0x1.d945df4f8ec8ep+1009, 2)) return 15;
    if (errno != 0) return 16;
    errno = 0;
    if (!m2_ulp_d(exp(-700.0), 0x1.14f2b0fb9307fp-1010, 2)) return 17;
    if (errno != 0) return 18;

    /* subnormal but nonzero: still no errno */
    errno = 0;
    if (!m2_ulp_d(exp(-720.0), 0x0.0000993b4dc95p-1022, 2)) return 19;
    if (errno != 0) return 20;
    return 0;
}
