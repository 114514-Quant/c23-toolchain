// FEATURES: libc.math.log10
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(log10(1.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(log10(10.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(log10(100.0), 0x1.0000000000000p+1)) return 3;
    if (!m2_eq_d(log10(1000.0), 0x1.8000000000000p+1)) return 4;
    if (!m2_eq_d(log10(0.1), -0x1.0000000000000p+0)) return 5;
    if (!m2_eq_d(log10(0.001), -0x1.8000000000000p+1)) return 6;
    if (!m2_ulp_d(log10(2.0), 0x1.34413509f79ffp-2, 2)) return 7;
    if (!m2_ulp_d(log10(3.0), 0x1.e8927964fd5fdp-2, 2)) return 8;
    if (!m2_ulp_d(log10(0.5), -0x1.34413509f79ffp-2, 2)) return 9;
    if (!m2_ulp_d(log10(1e10), 0x1.4000000000000p+3, 2)) return 10;
    if (!isinf(log10(0.0)) || !signbit(log10(0.0))) return 11;
    if (!isnan(log10(-1.0))) return 12;
    if (!isnan(log10(NAN))) return 13;
    if (!isinf(log10(INFINITY)) || signbit(log10(INFINITY))) return 14;
    return 0;
}
