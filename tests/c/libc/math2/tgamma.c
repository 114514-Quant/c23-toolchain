// FEATURES: libc.math.tgamma
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(tgamma(1.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(tgamma(2.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(tgamma(3.0), 0x1.0000000000000p+1)) return 3;
    if (!m2_eq_d(tgamma(4.0), 0x1.8000000000000p+2)) return 4;
    if (!m2_eq_d(tgamma(5.0), 0x1.8000000000000p+4)) return 5;
    if (!m2_ulp_d(tgamma(0.5), 0x1.c5bf891b4ef6bp+0, 2)) return 6;
    if (!m2_ulp_d(tgamma(-0.5), -0x1.c5bf891b4ef6ap+1, 2)) return 7;
    if (!m2_ulp_d(tgamma(1.5), 0x1.c5bf891b4ef6bp-1, 2)) return 8;
    if (!m2_ulp_d(tgamma(-1.5), 0x1.2e7fb0bcdf4f2p+1, 2)) return 9;
    if (!m2_ulp_d(tgamma(2.5), 0x1.544fa6d47b390p+0, 2)) return 10;
    if (!m2_ulp_d(tgamma(10.5), 0x1.14ade639225c9p+20, 2)) return 11;
    if (!m2_ulp_d(tgamma(0.1), 0x1.306ea7b280d87p+3, 2)) return 12;
    if (!isinf(tgamma(0.0)) || signbit(tgamma(0.0))) return 13;
    if (!isinf(tgamma(-0.0)) || !signbit(tgamma(-0.0))) return 14;
    if (!isinf(tgamma(INFINITY)) || signbit(tgamma(INFINITY))) return 15;
    if (!isnan(tgamma(-1.0))) return 16;
    if (!isnan(tgamma(-2.0))) return 17;
    if (!isnan(tgamma(-INFINITY))) return 18;
    if (!isnan(tgamma(NAN))) return 19;
    return 0;
}
