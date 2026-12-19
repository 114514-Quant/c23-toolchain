// FEATURES: libc.math.cbrt libc.math.sqrt
// C23 7.12.7.1 cbrt, 7.12.7.5 sqrt
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    /* cbrt: odd function, defined for negatives */
    if (cbrt(8.0) != 2.0) return 1;
    if (!w5_ulp_d(cbrt(-27.0), -3.0, 1)) return 2;   /* cbrt need not be correctly rounded */
    if (!w5_ulp_d(cbrt(2.0), 0x1.428a2f98d728bp+0, 1)) return 3;
    if (!w5_ulp_d(cbrt(-2.0), -0x1.428a2f98d728bp+0, 1)) return 4;
    if (!w5_ulp_d(cbrt(1e10), 0x1.0d4de8fb11dabp+11, 2)) return 5;
    if (cbrt(0.0) != 0.0) return 6;
    if (cbrt(-0.0) != -0.0) return 7;
    if (!w5_ulp_d(cbrt(1e18), 1e6, 4)) return 8;
    /* cbrt(x)^3 ~ x */
    if (!w5_ulp_d(cbrt(100.0) * cbrt(100.0) * cbrt(100.0), 100.0, 8)) return 9;

    /* sqrt */
    if (sqrt(4.0) != 2.0) return 10;
    if (sqrt(9.0) != 3.0) return 11;
    if (!w5_ulp_d(sqrt(2.0), 0x1.6a09e667f3bcdp+0, 1)) return 12;
    if (!w5_ulp_d(sqrt(1e300), 0x1.38d352e5096afp+498, 2)) return 13;
    if (sqrt(0.0) != 0.0) return 14;
    if (!w5_eq_d(sqrt(-0.0), -0.0)) return 15;
    /* domain: x < 0 -> NaN + invalid */
    errno = 0;
    if (!isnan(sqrt(-1.0))) return 16;
    if (!w5_raised(FE_INVALID)) return 17;
    /* sqrt(x)^2 ~ x */
    if (!w5_ulp_d(sqrt(10.0) * sqrt(10.0), 10.0, 2)) return 18;
    return 0;
}
