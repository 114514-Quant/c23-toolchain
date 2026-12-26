// FEATURES: libc.math.sinh
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(sinh(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(sinh(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(sinh(1.0), 0x1.2cd9fc44eb982p+0, 2)) return 3;
    if (!m2_ulp_d(sinh(-1.0), -0x1.2cd9fc44eb982p+0, 2)) return 4;
    if (!m2_ulp_d(sinh(0.5), 0x1.0acd00fe63b97p-1, 2)) return 5;
    if (!m2_ulp_d(sinh(2.0), 0x1.d03cf63b6e1a0p+1, 2)) return 6;
    if (!m2_ulp_d(sinh(10.0), 0x1.5829dced69992p+13, 2)) return 7;
    if (!m2_ulp_d(sinh(-10.0), -0x1.5829dced69992p+13, 2)) return 8;
    if (!m2_ulp_d(sinh(710.0), 0x1.3e21a464507fap+1023, 2)) return 9;
    if (!isinf(sinh(INFINITY)) || signbit(sinh(INFINITY))) return 10;
    if (!isinf(sinh(720.0)) || signbit(sinh(720.0))) return 11;
    if (!isinf(sinh(-INFINITY)) || !signbit(sinh(-INFINITY))) return 12;
    if (!isnan(sinh(NAN))) return 13;
    return 0;
}
