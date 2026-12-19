// FEATURES: libc.math.cos
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(cos(0.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(cos(-0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_ulp_d(cos(1.0), 0x1.14a280fb5068cp-1, 2)) return 3;
    if (!m2_ulp_d(cos(-1.0), 0x1.14a280fb5068cp-1, 2)) return 4;
    if (!m2_ulp_d(cos(0.5), 0x1.c1528065b7d50p-1, 2)) return 5;
    if (!m2_ulp_d(cos(2.0), -0x1.aa22657537205p-2, 2)) return 6;
    if (!m2_ulp_d(cos(3.0), -0x1.fae04be85e5d2p-1, 2)) return 7;
    if (!m2_ulp_d(cos(10.0), -0x1.ad9ac890c6b1fp-1, 2)) return 8;
    if (!m2_ulp_d(cos(1e6), 0x1.df9df9906d32cp-1, 2)) return 9;
    if (!isnan(cos(INFINITY))) return 10;
    if (!isnan(cos(NAN))) return 11;
    return 0;
}
