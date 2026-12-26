// FEATURES: libc.math.hypot
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(hypot(3.0, 4.0), 0x1.4000000000000p+2)) return 1;
    if (!m2_eq_d(hypot(5.0, 12.0), 0x1.a000000000000p+3)) return 2;
    if (!m2_eq_d(hypot(0.0, 0.0), 0x0.0p+0)) return 3;
    if (!m2_eq_d(hypot(-0.0, -0.0), 0x0.0p+0)) return 4;
    if (!m2_eq_d(hypot(0.0, -5.0), 0x1.4000000000000p+2)) return 5;
    if (!m2_ulp_d(hypot(1.0, 1.0), 0x1.6a09e667f3bcdp+0, 2)) return 6;
    if (!m2_ulp_d(hypot(3.0, 5.0), 0x1.752e50db3a3a2p+2, 2)) return 7;
    if (!m2_ulp_d(hypot(1e300, 1e300), 0x1.0e4d50f99b211p+997, 2)) return 8;
    if (!m2_ulp_d(hypot(1e-300, 1e-300), 0x1.e4e8d12762225p-997, 2)) return 9;
    if (!isinf(hypot(INFINITY, 0.0)) || signbit(hypot(INFINITY, 0.0))) return 10;
    if (!isinf(hypot(-INFINITY, 3.0)) || signbit(hypot(-INFINITY, 3.0))) return 11;
    if (!isinf(hypot(INFINITY, NAN)) || signbit(hypot(INFINITY, NAN))) return 12;
    if (!isinf(hypot(NAN, INFINITY)) || signbit(hypot(NAN, INFINITY))) return 13;
    if (!isnan(hypot(NAN, 1.0))) return 14;
    if (!isnan(hypot(1.0, NAN))) return 15;
    return 0;
}
