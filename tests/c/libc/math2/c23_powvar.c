// FEATURES: libc.math.pown
// FEATURES: libc.math.powr
// FEATURES: libc.math.rootn
// FEATURES: libc.math.rsqrt
// EXIT: 0
// ORACLE: none
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(pown(2.0, 3), 0x1.0000000000000p+3)) return 1;
    if (!m2_eq_d(pown(2.0, 0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(pown(-2.0, 3), -0x1.0000000000000p+3)) return 3;
    if (!m2_eq_d(pown(-2.0, 2), 0x1.0000000000000p+2)) return 4;
    if (!m2_eq_d(pown(2.0, -3), 0x1.0000000000000p-3)) return 5;
    if (!m2_eq_d(pown(0.5, 2), 0x1.0000000000000p-2)) return 6;
    if (!m2_eq_d(pown(1.0, 1000), 0x1.0000000000000p+0)) return 7;
    if (!m2_ulp_d(pown(1.1, 10), 0x1.4bffc0c03023ep+1, 2)) return 8;
    if (!m2_ulp_d(pown(2.5, 7), 0x1.312d000000000p+9, 2)) return 9;
    if (!m2_ulp_d(pown(0.7, 5), 0x1.5835158b827f8p-3, 2)) return 10;
    if (!m2_eq_d(powr(2.0, 3.0), 0x1.0000000000000p+3)) return 11;
    if (!m2_eq_d(powr(4.0, 0.5), 0x1.0000000000000p+1)) return 12;
    if (!m2_eq_d(powr(1.0, 5.0), 0x1.0000000000000p+0)) return 13;
    if (!m2_eq_d(powr(2.0, 0.0), 0x1.0000000000000p+0)) return 14;
    if (!m2_eq_d(powr(0.5, -2.0), 0x1.0000000000000p+2)) return 15;
    if (!m2_ulp_d(powr(2.0, 0.5), 0x1.6a09e667f3bcdp+0, 2)) return 16;
    if (!m2_ulp_d(powr(10.0, -1.5), 0x1.030dc4ea03a72p-5, 2)) return 17;
    if (!m2_ulp_d(powr(0.9, 100.0), 0x1.bda056ed49410p-16, 2)) return 18;
    if (!m2_eq_d(powr(0.5, INFINITY), 0x0.0p+0)) return 19;
    if (!m2_eq_d(powr(2.0, -INFINITY), 0x0.0p+0)) return 20;
    if (!isinf(powr(2.0, INFINITY)) || signbit(powr(2.0, INFINITY))) return 21;
    if (!isinf(powr(0.5, -INFINITY)) || signbit(powr(0.5, -INFINITY))) return 22;
    if (!isnan(powr(-2.0, 3.0))) return 23;
    if (!isnan(powr(NAN, 1.0))) return 24;
    if (!m2_eq_d(rootn(8.0, 3), 0x1.0000000000000p+1)) return 25;
    if (!m2_eq_d(rootn(-8.0, 3), -0x1.0000000000000p+1)) return 26;
    if (!m2_eq_d(rootn(16.0, 4), 0x1.0000000000000p+1)) return 27;
    if (!m2_eq_d(rootn(1.0, 5), 0x1.0000000000000p+0)) return 28;
    if (!m2_eq_d(rootn(0.0, 3), 0x0.0p+0)) return 29;
    if (!m2_eq_d(rootn(-0.0, 3), -0x0.0p+0)) return 30;
    if (!m2_ulp_d(rootn(2.0, 3), 0x1.428a2f98d728bp+0, 2)) return 31;
    if (!m2_ulp_d(rootn(5.0, 2), 0x1.1e3779b97f4a8p+1, 2)) return 32;
    if (!m2_ulp_d(rootn(-2.0, 3), -0x1.428a2f98d728bp+0, 2)) return 33;
    if (!m2_ulp_d(rootn(10.0, 7), 0x1.63b5fa0a45a06p+0, 2)) return 34;
    if (!isnan(rootn(-1.0, 4))) return 35;
    if (!isnan(rootn(-1.0, 2))) return 36;
    if (!isnan(rootn(NAN, 3))) return 37;
    if (!m2_eq_d(rsqrt(1.0), 0x1.0000000000000p+0)) return 38;
    if (!m2_eq_d(rsqrt(4.0), 0x1.0000000000000p-1)) return 39;
    if (!m2_eq_d(rsqrt(0.25), 0x1.0000000000000p+1)) return 40;
    if (!m2_eq_d(rsqrt(16.0), 0x1.0000000000000p-2)) return 41;
    if (!m2_ulp_d(rsqrt(2.0), 0x1.6a09e667f3bcdp-1, 2)) return 42;
    if (!m2_ulp_d(rsqrt(3.0), 0x1.279a74590331cp-1, 2)) return 43;
    if (!m2_ulp_d(rsqrt(0.5), 0x1.6a09e667f3bcdp+0, 2)) return 44;
    if (!m2_ulp_d(rsqrt(1e-10), 0x1.86a0000000000p+16, 2)) return 45;
    if (!m2_eq_d(rsqrt(INFINITY), 0x0.0p+0)) return 46;
    if (!isinf(rsqrt(0.0)) || signbit(rsqrt(0.0))) return 47;
    if (!isinf(rsqrt(-0.0)) || !signbit(rsqrt(-0.0))) return 48;
    if (!isnan(rsqrt(-1.0))) return 49;
    if (!isnan(rsqrt(-INFINITY))) return 50;
    if (!isnan(rsqrt(NAN))) return 51;
    return 0;
}
