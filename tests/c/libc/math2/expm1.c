// FEATURES: libc.math.expm1
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(expm1(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(expm1(-0.0), -0x0.0p+0)) return 2;
    if (!m2_eq_d(expm1(-INFINITY), -0x1.0000000000000p+0)) return 3;
    if (!m2_ulp_d(expm1(1.0), 0x1.b7e151628aed2p+0, 2)) return 4;
    if (!m2_ulp_d(expm1(-1.0), -0x1.43a54e4e98864p-1, 2)) return 5;
    if (!m2_ulp_d(expm1(0.5), 0x1.4c2531c3c0d38p-1, 2)) return 6;
    if (!m2_ulp_d(expm1(2.0), 0x1.98e64b8d4ddaep+2, 2)) return 7;
    if (!m2_ulp_d(expm1(10.0), 0x1.5825dcf950560p+14, 2)) return 8;
    if (!(fabs(expm1(1e-10) - 1e-10) <= 0x1.79ca10c924223p-67)) return 9;
    if (!(fabs(expm1(-1e-10) + 1e-10) <= 0x1.79ca10c924223p-67)) return 10;
    if (!isinf(expm1(INFINITY)) || signbit(expm1(INFINITY))) return 11;
    if (!isnan(expm1(NAN))) return 12;
    return 0;
}
