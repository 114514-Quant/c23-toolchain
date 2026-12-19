// FEATURES: libc.math.sinf
// FEATURES: libc.math.cosf
// FEATURES: libc.math.tanf
// FEATURES: libc.math.asinf
// FEATURES: libc.math.acosf
// FEATURES: libc.math.atanf
// FEATURES: libc.math.atan2f
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_f(sinf(0.0f), 0x0.0p+0f)) return 1;
    if (!m2_eq_f(cosf(0.0f), 0x1.0000000000000p+0f)) return 2;
    if (!m2_eq_f(tanf(0.0f), 0x0.0p+0f)) return 3;
    if (!m2_eq_f(asinf(0.0f), 0x0.0p+0f)) return 4;
    if (!m2_eq_f(atanf(0.0f), 0x0.0p+0f)) return 5;
    if (!m2_ulp_f(sinf(1.0f), 0x1.aed5480000000p-1f, 2)) return 6;
    if (!m2_ulp_f(sinf(0.5f), 0x1.eaee880000000p-2f, 2)) return 7;
    if (!m2_ulp_f(sinf(10.0f), -0x1.1689f00000000p-1f, 2)) return 8;
    if (!m2_ulp_f(cosf(1.0f), 0x1.14a2800000000p-1f, 2)) return 9;
    if (!m2_ulp_f(cosf(0.5f), 0x1.c152800000000p-1f, 2)) return 10;
    if (!m2_ulp_f(cosf(100.0f), 0x1.b981dc0000000p-1f, 2)) return 11;
    if (!m2_ulp_f(tanf(1.0f), 0x1.8eb2460000000p+0f, 2)) return 12;
    if (!m2_ulp_f(asinf(0.5f), 0x1.0c15240000000p-1f, 2)) return 13;
    if (!m2_ulp_f(asinf(1.0f), 0x1.921fb60000000p+0f, 2)) return 14;
    if (!m2_ulp_f(acosf(0.5f), 0x1.0c15240000000p+0f, 2)) return 15;
    if (!m2_ulp_f(acosf(1.0f), 0x0.0p+0f, 2)) return 16;
    if (!m2_ulp_f(atanf(1.0f), 0x1.921fb60000000p-1f, 2)) return 17;
    if (!m2_ulp_f(atanf(INFINITY), 0x1.921fb60000000p+0f, 2)) return 18;
    if (!m2_ulp_f(atan2f(1.0f, 1.0f), 0x1.921fb60000000p-1f, 2)) return 19;
    if (!m2_ulp_f(atan2f(1.0f, 0.0f), 0x1.921fb60000000p+0f, 2)) return 20;
    if (!isnan(sinf(INFINITY))) return 21;
    if (!isnan(cosf(INFINITY))) return 22;
    if (!isnan(tanf(INFINITY))) return 23;
    if (!isnan(asinf(1.5f))) return 24;
    if (!isnan(acosf(1.5f))) return 25;
    if (!isnan(atan2f(NAN, 1.0f))) return 26;
    return 0;
}
