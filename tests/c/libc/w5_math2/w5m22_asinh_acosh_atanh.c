// FEATURES: libc.math.asinh libc.math.acosh libc.math.atanh
// C23 7.12.6.4-7.12.6.6 inverse hyperbolic
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_d(asinh(1.0), 0x1.c34366179d427p-1, 1)) return 1;
    if (!w5_ulp_d(asinh(0.5), 0x1.ecc2caec5160ap-2, 1)) return 2;
    if (!w5_eq_d(asinh(0.0), 0.0)) return 3;
    if (!w5_eq_d(asinh(-0.0), -0.0)) return 4;
    if (!w5_ulp_d(asinh(-1.0), -0x1.c34366179d427p-1, 1)) return 5;
    if (!w5_ulp_d(asinh(INFINITY), INFINITY, 0)) return 6;

    if (!w5_ulp_d(acosh(2.0), 0x1.5124271980434p+0, 1)) return 7;
    if (!w5_eq_d(acosh(1.0), 0.0)) return 8;
    /* domain: x < 1 -> NaN + invalid */
    errno = 0;
    if (!isnan(acosh(0.5))) return 9;
    if (!w5_raised(FE_INVALID)) return 10;
    /* domain: 0 < x < 1 for atanh */
    if (!w5_ulp_d(atanh(0.5), 0x1.193ea7aad030ap-1, 1)) return 11;
    if (!w5_eq_d(atanh(0.0), 0.0)) return 12;
    if (!w5_eq_d(atanh(-0.0), -0.0)) return 13;
    if (!w5_ulp_d(atanh(-0.5), -0x1.193ea7aad030ap-1, 1)) return 14;
    /* atanh(+-1) -> +-inf, divide-by-zero, ERANGE */
    errno = 0;
    if (!(isinf(atanh(1.0)) && atanh(1.0) > 0.0)) return 15;
    if (!w5_errno_is(ERANGE)) return 16;
    if (!w5_raised(FE_DIVBYZERO)) return 17;
    /* atanh(|x| > 1) -> NaN */
    if (!isnan(atanh(2.0))) return 18;
    return 0;
}
