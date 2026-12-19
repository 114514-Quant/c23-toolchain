// FEATURES: libc.math.sinhf
// FEATURES: libc.math.coshf
// FEATURES: libc.math.tanhf
// FEATURES: libc.math.asinhf
// FEATURES: libc.math.acoshf
// FEATURES: libc.math.atanhf
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_f(sinhf(0.0f), 0x0.0p+0f)) return 1;
    if (!m2_eq_f(coshf(0.0f), 0x1.0000000000000p+0f)) return 2;
    if (!m2_eq_f(tanhf(0.0f), 0x0.0p+0f)) return 3;
    if (!m2_eq_f(acoshf(1.0f), 0x0.0p+0f)) return 4;
    if (!m2_eq_f(atanhf(0.0f), 0x0.0p+0f)) return 5;
    if (!m2_ulp_f(sinhf(1.0f), 0x1.2cd9fc0000000p+0f, 2)) return 6;
    if (!m2_ulp_f(coshf(1.0f), 0x1.8b07540000000p+0f, 2)) return 7;
    if (!m2_ulp_f(tanhf(1.0f), 0x1.85efac0000000p-1f, 2)) return 8;
    if (!m2_ulp_f(tanhf(10.0f), 0x1.0000000000000p+0f, 2)) return 9;
    if (!m2_ulp_f(asinhf(1.0f), 0x1.c343660000000p-1f, 2)) return 10;
    if (!m2_ulp_f(acoshf(2.0f), 0x1.5124280000000p+0f, 2)) return 11;
    if (!m2_ulp_f(atanhf(0.5f), 0x1.193ea80000000p-1f, 2)) return 12;
    if (!m2_eq_f(tanhf(INFINITY), 0x1.0000000000000p+0f)) return 13;
    if (!m2_eq_f(tanhf(-INFINITY), -0x1.0000000000000p+0f)) return 14;
    if (!isinf(sinhf(INFINITY)) || signbit(sinhf(INFINITY))) return 15;
    if (!isinf(coshf(INFINITY)) || signbit(coshf(INFINITY))) return 16;
    if (!isinf(asinhf(INFINITY)) || signbit(asinhf(INFINITY))) return 17;
    if (!isinf(acoshf(INFINITY)) || signbit(acoshf(INFINITY))) return 18;
    if (!isinf(atanhf(1.0f)) || signbit(atanhf(1.0f))) return 19;
    if (!isinf(atanhf(-1.0f)) || !signbit(atanhf(-1.0f))) return 20;
    if (!isnan(acoshf(0.5f))) return 21;
    if (!isnan(atanhf(2.0f))) return 22;
    if (!isnan(sinhf(NAN))) return 23;
    return 0;
}
