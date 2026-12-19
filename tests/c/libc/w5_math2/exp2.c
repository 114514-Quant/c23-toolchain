// FEATURES: libc.math.exp2 libc.math.exp10
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(exp2(0.0), 1.0)) return 1;
    if (!w5_eq_d(exp2(2.0), 4.0)) return 2;
    if (!w5_eq_d(exp2(-1.0), 0.5)) return 3;
    if (!w5_eq_d(exp2(10.0), 1024.0)) return 4;
    if (!w5_ulp_d(exp2(0.5), 0x1.6a09e667f3bcdp+0, 1)) return 5;
    if (!w5_ulp_d(exp2(-1.5), 0x1.6a09e667f3bcdp-2, 1)) return 6;
    if (!w5_ulp_d(exp2(10.5), 0x1.6a09e667f3bcdp+10, 1)) return 7;
    if (!w5_eq_d(exp2(1024.0), INFINITY)) return 8;
    if (!w5_eq_d(exp2(-1075.0), 0.0)) return 9;
    if (!w5_eq_d(exp2(-INFINITY), 0.0)) return 10;
    if (!w5_eq_d(exp2(INFINITY), INFINITY)) return 11;
    if (!isnan(exp2(NAN))) return 12;

    if (!w5_eq_d(exp10(0.0), 1.0)) return 13;
    if (!w5_eq_d(exp10(1.0), 10.0)) return 14;
    if (!w5_eq_d(exp10(2.0), 100.0)) return 15;
    if (!w5_eq_d(exp10(3.0), 1000.0)) return 16;
    if (!w5_ulp_d(exp10(0.5), 0x1.94c583ada5b53p+1, 1)) return 17;
    if (!w5_ulp_d(exp10(-0.5), 0x1.43d136248490fp-2, 2)) return 18;
    if (!w5_ulp_d(exp10(1.5), 0x1.f9f6e4990f227p+4, 1)) return 19;
    if (!w5_ulp_d(exp10(-2.5), 0x1.9e7c6e43390b7p-9, 2)) return 20;
    if (!w5_eq_d(exp10(309.0), INFINITY)) return 21;
    if (!w5_eq_d(exp10(-INFINITY), 0.0)) return 22;
    if (!w5_eq_d(exp10(INFINITY), INFINITY)) return 23;
    if (!isnan(exp10(NAN))) return 24;
    return 0;
}
