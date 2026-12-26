// FEATURES: libc.math.cosh
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(cosh(0.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(cosh(-0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_ulp_d(cosh(1.0), 0x1.8b07551d9f550p+0, 2)) return 3;
    if (!m2_ulp_d(cosh(0.5), 0x1.20ac1862ae8d0p+0, 2)) return 4;
    if (!m2_ulp_d(cosh(2.0), 0x1.e18fa0df2d9bcp+1, 2)) return 5;
    if (!m2_ulp_d(cosh(10.0), 0x1.5829dd053712ep+13, 2)) return 6;
    if (!m2_ulp_d(cosh(-3.0), 0x1.422a497d6185ep+3, 2)) return 7;
    if (!isinf(cosh(INFINITY)) || signbit(cosh(INFINITY))) return 8;
    if (!isinf(cosh(720.0)) || signbit(cosh(720.0))) return 9;
    if (!isnan(cosh(NAN))) return 10;
    return 0;
}
