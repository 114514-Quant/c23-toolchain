// FEATURES: libc.math.erff
// FEATURES: libc.math.erfcf
// FEATURES: libc.math.tgammaf
// FEATURES: libc.math.lgammaf
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_f(erff(0.0f), 0x0.0p+0f)) return 1;
    if (!m2_eq_f(erfcf(0.0f), 0x1.0000000000000p+0f)) return 2;
    if (!m2_eq_f(tgammaf(1.0f), 0x1.0000000000000p+0f)) return 3;
    if (!m2_ulp_f(tgammaf(3.0f), 0x1.0000020000000p+1f, 2)) return 4;
    if (!m2_eq_f(lgammaf(1.0f), 0x0.0p+0f)) return 5;
    if (!m2_eq_f(erff(INFINITY), 0x1.0000000000000p+0f)) return 6;
    if (!m2_eq_f(erfcf(INFINITY), 0x0.0p+0f)) return 7;
    if (!m2_ulp_f(erff(0.5f), 0x1.0a7ef60000000p-1f, 2)) return 8;
    if (!m2_ulp_f(erff(1.0f), 0x1.af767a0000000p-1f, 2)) return 9;
    if (!m2_ulp_f(erfcf(0.5f), 0x1.eb02140000000p-2f, 2)) return 10;
    if (!m2_ulp_f(erfcf(2.0f), 0x1.328f5e0000000p-8f, 2)) return 11;
    if (!m2_ulp_f(tgammaf(0.5f), 0x1.c5bf880000000p+0f, 2)) return 12;
    if (!m2_ulp_f(tgammaf(-0.5f), -0x1.c5bf8c0000000p+1f, 2)) return 13;
    if (!m2_ulp_f(tgammaf(2.5f), 0x1.544faa0000000p+0f, 2)) return 14;
    if (!m2_ulp_f(lgammaf(0.5f), 0x1.250d040000000p-1f, 2)) return 15;
    if (!m2_ulp_f(lgammaf(3.0f), 0x1.62e4300000000p-1f, 2)) return 16;
    if (!isinf(tgammaf(0.0f)) || signbit(tgammaf(0.0f))) return 17;
    if (!isinf(lgammaf(0.0f)) || signbit(lgammaf(0.0f))) return 18;
    if (!isnan(tgammaf(-1.0f))) return 19;
    if (!isnan(tgammaf(NAN))) return 20;
    if (!isnan(erff(NAN))) return 21;
    return 0;
}
