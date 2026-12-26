// FEATURES: libc.math.sinh libc.math.cosh
// C23 7.12.6.1-7.12.6.2 sinh/cosh
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_d(sinh(0.5), 0x1.0acd00fe63b97p-1, 1)) return 1;
    if (!w5_ulp_d(cosh(0.5), 0x1.20ac1862ae8d0p+0, 1)) return 2;
    if (!w5_ulp_d(sinh(2.0), 0x1.d03cf63b6e1a0p+1, 1)) return 3;
    if (!w5_ulp_d(cosh(2.0), 0x1.e18fa0df2d9bcp+1, 1)) return 4;
    if (!w5_ulp_d(sinh(-1.0), -0x1.2cd9fc44eb982p+0, 1)) return 5;
    if (!w5_eq_d(sinh(-0.0), -0.0)) return 6;
    if (!w5_eq_d(cosh(-0.0), 1.0)) return 7;
    if (!w5_ulp_d(sinh(0.0), 0.0, 0)) return 8;
    if (!w5_ulp_d(cosh(0.0), 1.0, 0)) return 9;
    /* odd/even identities */
    if (!w5_ulp_d(sinh(-0.5) + sinh(0.5), 0.0, 0)) return 10;
    if (!w5_ulp_d(cosh(-0.5) - cosh(0.5), 0.0, 0)) return 11;
    /* cosh(x) >= 1, |sinh(x)| < cosh(x) */
    if (!(cosh(0.5) >= 1.0)) return 12;
    if (!(fabs(sinh(0.5)) < cosh(0.5))) return 13;
    /* large argument overflows to inf with ERANGE */
    errno = 0;
    if (!isinf(sinh(1000.0))) return 14;
    if (!w5_errno_is(ERANGE)) return 15;
    errno = 0;
    if (!isinf(cosh(1000.0))) return 16;
    if (!w5_errno_is(ERANGE)) return 17;
    /* inf */
    if (!(isinf(sinh(INFINITY)) && sinh(INFINITY) > 0.0)) return 18;
    if (!(isinf(cosh(-INFINITY)) && cosh(-INFINITY) > 0.0)) return 19;
    return 0;
}
