// FEATURES: libc.math.exp
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(exp(0.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(exp(-0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_ulp_d(exp(1.0), 0x1.5bf0a8b145769p+1, 2)) return 3;
    if (!m2_ulp_d(exp(-1.0), 0x1.78b56362cef38p-2, 2)) return 4;
    if (!m2_ulp_d(exp(0.5), 0x1.a61298e1e069cp+0, 2)) return 5;
    if (!m2_ulp_d(exp(2.0), 0x1.d8e64b8d4ddaep+2, 2)) return 6;
    if (!m2_ulp_d(exp(10.0), 0x1.5829dcf950560p+14, 2)) return 7;
    if (!m2_ulp_d(exp(-10.0), 0x1.7cd79b5647c9bp-15, 2)) return 8;
    if (!m2_ulp_d(exp(0.001), 0x1.0041919b7ee34p+0, 2)) return 9;
    if (!m2_ulp_d(exp(-0.001), 0x1.ff7cfe56f1a9ep-1, 2)) return 10;
    if (!m2_ulp_d(exp(100.0), 0x1.3494a9b171bf5p+144, 2)) return 11;
    if (!m2_ulp_d(exp(-100.0), 0x1.a8c1f14e2af5dp-145, 2)) return 12;
    if (!m2_ulp_d(exp(709.0), 0x1.d422d2be5dc9bp+1022, 2)) return 13;
    if (!m2_ulp_d(exp(-709.0), 0x0.8bfe55de02338p-1022, 2)) return 14;
    if (!isinf(exp(INFINITY)) || signbit(exp(INFINITY))) return 15;
    if (!isinf(exp(710.0)) || signbit(exp(710.0))) return 16;
    if (!m2_eq_d(exp(-INFINITY), 0x0.0p+0)) return 17;
    if (!m2_eq_d(exp(-746.0), 0x0.0p+0)) return 18;
    if (!isnan(exp(NAN))) return 19;
    return 0;
}
