// FEATURES: libc.math.exp2
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(exp2(0.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(exp2(-0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(exp2(1.0), 0x1.0000000000000p+1)) return 3;
    if (!m2_eq_d(exp2(2.0), 0x1.0000000000000p+2)) return 4;
    if (!m2_eq_d(exp2(10.0), 0x1.0000000000000p+10)) return 5;
    if (!m2_eq_d(exp2(63.0), 0x1.0000000000000p+63)) return 6;
    if (!m2_eq_d(exp2(-1.0), 0x1.0000000000000p-1)) return 7;
    if (!m2_eq_d(exp2(-2.0), 0x1.0000000000000p-2)) return 8;
    if (!m2_ulp_d(exp2(0.5), 0x1.6a09e667f3bcdp+0, 2)) return 9;
    if (!m2_ulp_d(exp2(-0.5), 0x1.6a09e667f3bcdp-1, 2)) return 10;
    if (!m2_ulp_d(exp2(3.5), 0x1.6a09e667f3bcdp+3, 2)) return 11;
    if (!m2_ulp_d(exp2(100.0), 0x1.0000000000000p+100, 2)) return 12;
    if (!m2_ulp_d(exp2(-100.0), 0x1.0000000000000p-100, 2)) return 13;
    if (!isinf(exp2(INFINITY)) || signbit(exp2(INFINITY))) return 14;
    if (!isinf(exp2(1025.0)) || signbit(exp2(1025.0))) return 15;
    if (!m2_eq_d(exp2(-INFINITY), 0x0.0p+0)) return 16;
    if (!m2_eq_d(exp2(-1075.0), 0x0.0p+0)) return 17;
    if (!isnan(exp2(NAN))) return 18;
    return 0;
}
