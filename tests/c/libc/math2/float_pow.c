// FEATURES: libc.math.powf
// FEATURES: libc.math.cbrtf
// FEATURES: libc.math.hypotf
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_f(powf(2.0f, 10.0f), 0x1.0000000000000p+10f)) return 1;
    if (!m2_eq_f(powf(2.0f, 0.0f), 0x1.0000000000000p+0f)) return 2;
    if (!m2_eq_f(powf(0.0f, 0.0f), 0x1.0000000000000p+0f)) return 3;
    if (!m2_eq_f(cbrtf(8.0f), 0x1.0000000000000p+1f)) return 4;
    if (!m2_eq_f(cbrtf(-8.0f), -0x1.0000000000000p+1f)) return 5;
    if (!m2_eq_f(hypotf(3.0f, 4.0f), 0x1.4000000000000p+2f)) return 6;
    if (!m2_ulp_f(powf(2.0f, 0.5f), 0x1.6a09e60000000p+0f, 2)) return 7;
    if (!m2_ulp_f(powf(10.0f, 0.5f), 0x1.94c5840000000p+1f, 2)) return 8;
    if (!m2_ulp_f(cbrtf(2.0f), 0x1.428a300000000p+0f, 2)) return 9;
    if (!m2_ulp_f(cbrtf(10.0f), 0x1.13c4840000000p+1f, 2)) return 10;
    if (!m2_ulp_f(hypotf(1.0f, 1.0f), 0x1.6a09e60000000p+0f, 2)) return 11;
    if (!m2_ulp_f(hypotf(1e30f, 1e30f), 0x1.1d99200000000p+100f, 2)) return 12;
    if (!isinf(powf(2.0f, INFINITY)) || signbit(powf(2.0f, INFINITY))) return 13;
    if (!isinf(powf(0.0f, -1.0f)) || signbit(powf(0.0f, -1.0f))) return 14;
    if (!isinf(cbrtf(INFINITY)) || signbit(cbrtf(INFINITY))) return 15;
    if (!isinf(hypotf(INFINITY, 1.0f)) || signbit(hypotf(INFINITY, 1.0f))) return 16;
    if (!m2_eq_f(powf(0.5f, INFINITY), 0x0.0p+0f)) return 17;
    if (!isnan(powf(-2.0f, 0.5f))) return 18;
    if (!isnan(cbrtf(NAN))) return 19;
    if (!isnan(hypotf(NAN, 1.0f))) return 20;
    return 0;
}
