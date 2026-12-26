// FEATURES: libc.math.log1p
// C23 7.12.6.9 log1p: accurate near zero, domain x < -1
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(log1p(0.0), 0.0)) return 1;
    if (!w5_eq_d(log1p(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(log1p(1.0), 0x1.62e42fefa39efp-1, 1)) return 3;   /* log 2 */
    if (!w5_eq_d(log1p(expm1(1.0)), 1.0)) return 4;
    /* accuracy near zero: log1p(1e-17) must not be 0 */
    if (!w5_ulp_d(log1p(1e-17), 0x1.70ef54646d497p-57, 4)) return 5;
    if (!w5_ulp_d(log1p(-1e-20), -0x1.79ca10c924223p-67, 8)) return 6;
    if (!w5_ulp_d(log1p(0.75), 0x1.1e85f5e7040d0p-1, 1)) return 7;
    if (!w5_ulp_d(log1p(-0.5), -0x1.62e42fefa39efp-1, 1)) return 8;
    if (!w5_ulp_d(log1p(1e300), 0x1.5963447f87fb5p+9, 2)) return 9;
    /* domain: x < -1 is NaN + EDOM */
    errno = 0;
    if (!isnan(log1p(-2.0))) return 10;
    if (!w5_errno_is(EDOM)) return 11;
    /* x = -1: -inf + divide-by-zero */
    errno = 0;
    if (!w5_eq_d(log1p(-1.0), -INFINITY)) return 12;
    if (!w5_errno_is(ERANGE)) return 13;
    if (!isnan(log1p(-INFINITY))) return 14;
    if (!w5_eq_d(log1p(INFINITY), INFINITY)) return 15;
    if (!isnan(log1p(NAN))) return 16;
    return 0;
}
