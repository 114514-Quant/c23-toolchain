// FEATURES: libc.math.logf
// FEATURES: libc.math.log2f
// FEATURES: libc.math.log10f
// FEATURES: libc.math.log1pf
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_f(logf(1.0f), 0x0.0p+0f)) return 1;
    if (!m2_eq_f(log2f(8.0f), 0x1.8000000000000p+1f)) return 2;
    if (!m2_eq_f(log10f(1000.0f), 0x1.8000000000000p+1f)) return 3;
    if (!m2_eq_f(log1pf(0.0f), 0x0.0p+0f)) return 4;
    if (!m2_ulp_f(logf(2.0f), 0x1.62e4300000000p-1f, 2)) return 5;
    if (!m2_ulp_f(logf(0.5f), -0x1.62e4300000000p-1f, 2)) return 6;
    if (!m2_ulp_f(log2f(3.0f), 0x1.95c01a0000000p+0f, 2)) return 7;
    if (!m2_ulp_f(log10f(2.0f), 0x1.3441360000000p-2f, 2)) return 8;
    if (!m2_ulp_f(log1pf(1.0f), 0x1.62e4300000000p-1f, 2)) return 9;
    if (!m2_ulp_f(log1pf(-0.5f), -0x1.62e4300000000p-1f, 2)) return 10;
    if (!(fabs(log1pf(1e-6f) - 1e-6f) <= 0x1.19799812dea11p-40)) return 11;
    if (!isinf(logf(0.0f)) || !signbit(logf(0.0f))) return 12;
    if (!isinf(log2f(0.0f)) || !signbit(log2f(0.0f))) return 13;
    if (!isinf(log10f(0.0f)) || !signbit(log10f(0.0f))) return 14;
    if (!isinf(log1pf(-1.0f)) || !signbit(log1pf(-1.0f))) return 15;
    if (!isnan(logf(-1.0f))) return 16;
    if (!isnan(log1pf(-2.0f))) return 17;
    if (!isnan(logf(NAN))) return 18;
    if (!isinf(logf(INFINITY)) || signbit(logf(INFINITY))) return 19;
    return 0;
}
