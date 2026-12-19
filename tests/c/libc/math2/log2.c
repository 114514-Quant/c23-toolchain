// FEATURES: libc.math.log2
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(log2(1.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(log2(2.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(log2(4.0), 0x1.0000000000000p+1)) return 3;
    if (!m2_eq_d(log2(0.5), -0x1.0000000000000p+0)) return 4;
    if (!m2_eq_d(log2(0.25), -0x1.0000000000000p+1)) return 5;
    if (!m2_ulp_d(log2(3.0), 0x1.95c01a39fbd68p+0, 2)) return 6;
    if (!m2_ulp_d(log2(10.0), 0x1.a934f0979a371p+1, 2)) return 7;
    if (!m2_ulp_d(log2(0.1), -0x1.a934f0979a371p+1, 2)) return 8;
    if (!m2_ulp_d(log2(1e10), 0x1.09c1165ec0627p+5, 2)) return 9;
    if (!isinf(log2(0.0)) || !signbit(log2(0.0))) return 10;
    if (!isnan(log2(-1.0))) return 11;
    if (!isnan(log2(NAN))) return 12;
    if (!isinf(log2(INFINITY)) || signbit(log2(INFINITY))) return 13;
    return 0;
}
