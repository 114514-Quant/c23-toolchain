// FEATURES: libc.math.log
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(log(1.0), 0x0.0p+0)) return 1;
    if (!m2_ulp_d(log(2.0), 0x1.62e42fefa39efp-1, 2)) return 2;
    if (!m2_ulp_d(log(0.5), -0x1.62e42fefa39efp-1, 2)) return 3;
    if (!m2_ulp_d(log(10.0), 0x1.26bb1bbb55516p+1, 2)) return 4;
    if (!m2_ulp_d(log(3.0), 0x1.193ea7aad030bp+0, 2)) return 5;
    if (!m2_ulp_d(log(1e10), 0x1.7069e2aa2aa5bp+4, 2)) return 6;
    if (!m2_ulp_d(log(1e300), 0x1.5963447f87fb5p+9, 2)) return 7;
    if (!m2_ulp_d(log(0.001), -0x1.ba18a998fffa0p+2, 2)) return 8;
    if (!m2_ulp_d(log(1.5), 0x1.9f323ecbf984cp-2, 2)) return 9;
    if (!isinf(log(0.0)) || !signbit(log(0.0))) return 10;
    if (!isinf(log(-0.0)) || !signbit(log(-0.0))) return 11;
    if (!isnan(log(-1.0))) return 12;
    if (!isnan(log(-INFINITY))) return 13;
    if (!isnan(log(NAN))) return 14;
    if (!isinf(log(INFINITY)) || signbit(log(INFINITY))) return 15;
    return 0;
}
