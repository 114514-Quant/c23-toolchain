// FEATURES: libc.math.expf
// FEATURES: libc.math.exp2f
// FEATURES: libc.math.exp10f
// FEATURES: libc.math.expm1f
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_f(expf(0.0f), 0x1.0000000000000p+0f)) return 1;
    if (!m2_eq_f(expf(-0.0f), 0x1.0000000000000p+0f)) return 2;
    if (!m2_ulp_f(expf(1.0f), 0x1.5bf0a80000000p+1f, 2)) return 3;
    if (!m2_ulp_f(expf(-1.0f), 0x1.78b5640000000p-2f, 2)) return 4;
    if (!m2_ulp_f(expf(10.0f), 0x1.5829dc0000000p+14f, 2)) return 5;
    if (!m2_eq_f(exp2f(10.0f), 0x1.0000000000000p+10f)) return 6;
    if (!m2_eq_f(exp2f(-1.0f), 0x1.0000000000000p-1f)) return 7;
    if (!m2_ulp_f(exp2f(0.5f), 0x1.6a09e60000000p+0f, 2)) return 8;
    if (!m2_eq_f(exp10f(2.0f), 0x1.9000000000000p+6f)) return 9;
    if (!m2_ulp_f(exp10f(0.5f), 0x1.94c5840000000p+1f, 2)) return 10;
    if (!m2_eq_f(expm1f(0.0f), 0x0.0p+0f)) return 11;
    if (!m2_eq_f(expm1f(-INFINITY), -0x1.0000000000000p+0f)) return 12;
    if (!m2_ulp_f(expm1f(1.0f), 0x1.b7e1500000000p+0f, 2)) return 13;
    if (!m2_ulp_f(expm1f(-1.0f), -0x1.43a54e0000000p-1f, 2)) return 14;
    if (!(fabs(expm1f(1e-5f) - 1e-5f) <= 0x1.12e0be826d695p-30)) return 15;
    if (!isinf(expf(INFINITY)) || signbit(expf(INFINITY))) return 16;
    if (!isinf(exp2f(INFINITY)) || signbit(exp2f(INFINITY))) return 17;
    if (!m2_eq_f(expf(-INFINITY), 0x0.0p+0f)) return 18;
    if (!isnan(expf(NAN))) return 19;
    return 0;
}
