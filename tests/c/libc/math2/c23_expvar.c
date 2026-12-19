// FEATURES: libc.math.exp2m1
// FEATURES: libc.math.exp10m1
// FEATURES: libc.math.log2p1
// FEATURES: libc.math.exp2m1f
// FEATURES: libc.math.exp10m1f
// FEATURES: libc.math.log2p1f
// EXIT: 0
// ORACLE: none
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(exp2m1(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(exp2m1(-0.0), -0x0.0p+0)) return 2;
    if (!m2_eq_d(exp2m1(1.0), 0x1.0000000000000p+0)) return 3;
    if (!m2_eq_d(exp2m1(2.0), 0x1.8000000000000p+1)) return 4;
    if (!m2_eq_d(exp2m1(-1.0), -0x1.0000000000000p-1)) return 5;
    if (!m2_eq_d(exp10m1(0.0), 0x0.0p+0)) return 6;
    if (!m2_eq_d(exp10m1(1.0), 0x1.2000000000000p+3)) return 7;
    if (!m2_eq_d(exp10m1(2.0), 0x1.8c00000000000p+6)) return 8;
    if (!m2_eq_d(log2p1(0.0), 0x0.0p+0)) return 9;
    if (!m2_eq_d(log2p1(-0.0), -0x0.0p+0)) return 10;
    if (!m2_eq_d(log2p1(1.0), 0x1.0000000000000p+0)) return 11;
    if (!m2_eq_d(log2p1(3.0), 0x1.0000000000000p+1)) return 12;
    if (!m2_eq_d(log2p1(7.0), 0x1.8000000000000p+1)) return 13;
    if (!m2_ulp_d(exp2m1(0.5), 0x1.a827999fcef32p-2, 2)) return 14;
    if (!m2_ulp_d(exp2m1(-0.5), -0x1.2bec333018867p-2, 2)) return 15;
    if (!m2_ulp_d(exp2m1(10.0), 0x1.ff80000000000p+9, 2)) return 16;
    if (!m2_ulp_d(exp10m1(0.5), 0x1.14c583ada5b53p+1, 2)) return 17;
    if (!m2_ulp_d(exp10m1(-0.5), -0x1.5e1764edbdb79p-1, 2)) return 18;
    if (!m2_ulp_d(exp10m1(10.0), 0x1.2a05f1ff80000p+33, 2)) return 19;
    if (!m2_ulp_d(exp10m1(-1.0), -0x1.ccccccccccccdp-1, 2)) return 20;
    if (!m2_ulp_d(log2p1(0.5), 0x1.2b803473f7ad1p-1, 2)) return 21;
    if (!m2_ulp_d(log2p1(-0.5), -0x1.0000000000000p+0, 2)) return 22;
    if (!m2_ulp_d(log2p1(10.0), 0x1.bacea7c065d42p+1, 2)) return 23;
    if (!(fabs(exp2m1(1e-10) - 6.931471805599453e-11) <= 0x1.d83c94fb6d2acp-64)) return 24;
    if (!m2_eq_f(exp2m1f(0.0f), 0x0.0p+0f)) return 25;
    if (!m2_eq_f(exp2m1f(1.0f), 0x1.0000000000000p+0f)) return 26;
    if (!m2_eq_f(log2p1f(1.0f), 0x1.0000000000000p+0f)) return 27;
    if (!m2_ulp_f(exp2m1f(0.5f), 0x1.a8279a0000000p-2f, 2)) return 28;
    if (!m2_ulp_f(exp10m1f(0.5f), 0x1.14c5840000000p+1f, 2)) return 29;
    if (!m2_ulp_f(log2p1f(0.5f), 0x1.2b80340000000p-1f, 2)) return 30;
    if (!m2_eq_d(exp2m1(-INFINITY), -0x1.0000000000000p+0)) return 31;
    if (!m2_eq_d(exp10m1(-INFINITY), -0x1.0000000000000p+0)) return 32;
    if (!isinf(exp2m1(INFINITY)) || signbit(exp2m1(INFINITY))) return 33;
    if (!isinf(exp10m1(INFINITY)) || signbit(exp10m1(INFINITY))) return 34;
    if (!isinf(log2p1(INFINITY)) || signbit(log2p1(INFINITY))) return 35;
    if (!isinf(log2p1(-1.0)) || !signbit(log2p1(-1.0))) return 36;
    if (!isnan(log2p1(-2.0))) return 37;
    if (!isnan(exp2m1(NAN))) return 38;
    if (!isnan(exp10m1(NAN))) return 39;
    if (!isnan(log2p1(NAN))) return 40;
    return 0;
}
