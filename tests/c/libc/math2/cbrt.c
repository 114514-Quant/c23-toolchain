// FEATURES: libc.math.cbrt
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(cbrt(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(cbrt(-0.0), -0x0.0p+0)) return 2;
    if (!m2_eq_d(cbrt(1.0), 0x1.0000000000000p+0)) return 3;
    if (!m2_eq_d(cbrt(-1.0), -0x1.0000000000000p+0)) return 4;
    if (!m2_eq_d(cbrt(8.0), 0x1.0000000000000p+1)) return 5;
    if (!m2_eq_d(cbrt(-8.0), -0x1.0000000000000p+1)) return 6;
    if (!m2_ulp_d(cbrt(27.0), 0x1.8000000000001p+1, 2)) return 7;
    if (!m2_eq_d(cbrt(1000.0), 0x1.4000000000000p+3)) return 8;
    if (!m2_ulp_d(cbrt(2.0), 0x1.428a2f98d728cp+0, 2)) return 9;
    if (!m2_ulp_d(cbrt(-2.0), -0x1.428a2f98d728cp+0, 2)) return 10;
    if (!m2_ulp_d(cbrt(10.0), 0x1.13c484138704ep+1, 2)) return 11;
    if (!m2_ulp_d(cbrt(0.001), 0x1.999999999999ap-4, 2)) return 12;
    if (!m2_ulp_d(cbrt(1e9), 0x1.f400000000000p+9, 2)) return 13;
    if (!m2_ulp_d(cbrt(0.5), 0x1.965fea53d6e3dp-1, 2)) return 14;
    if (!isinf(cbrt(INFINITY)) || signbit(cbrt(INFINITY))) return 15;
    if (!isinf(cbrt(-INFINITY)) || !signbit(cbrt(-INFINITY))) return 16;
    if (!isnan(cbrt(NAN))) return 17;
    return 0;
}
