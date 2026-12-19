// FEATURES: libc.math.exp2m1 libc.math.exp10m1
// C23 7.12.6.6 exp2m1 / 7.12.6.7 exp10m1 (new in C23; glibc 2.39 lacks them)
// EXIT: 0
// ORACLE: none
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(exp2m1(0.0), 0.0)) return 1;
    if (!w5_eq_d(exp2m1(-0.0), -0.0)) return 2;
    if (!w5_eq_d(exp2m1(1.0), 1.0)) return 3;
    if (!w5_eq_d(exp2m1(2.0), 3.0)) return 4;
    if (!w5_eq_d(exp2m1(3.0), 7.0)) return 5;
    if (!w5_ulp_d(exp2m1(0.5), 0x1.a827999fcef34p-2, 2)) return 6;
    if (!w5_ulp_d(exp2m1(-1.0), -0.5, 1)) return 7;
    if (!w5_ulp_d(exp2m1(-2.0), -0.75, 1)) return 8;
    if (!w5_ulp_d(exp2m1(10.0), 1023.0, 1)) return 9;
    if (!w5_ulp_d(exp2m1(1e-9), 0x1.7d0fcb14d128bp-31, 4)) return 10;
    if (!w5_eq_d(exp2m1(INFINITY), INFINITY)) return 11;
    if (!w5_eq_d(exp2m1(-INFINITY), -1.0)) return 12;
    if (!isnan(exp2m1(NAN))) return 13;

    if (!w5_eq_d(exp10m1(0.0), 0.0)) return 14;
    if (!w5_eq_d(exp10m1(-0.0), -0.0)) return 15;
    if (!w5_eq_d(exp10m1(1.0), 9.0)) return 16;
    if (!w5_eq_d(exp10m1(2.0), 99.0)) return 17;
    if (!w5_ulp_d(exp10m1(-1.0), -0.9, 1)) return 18;
    if (!w5_ulp_d(exp10m1(-2.0), -0.99, 1)) return 19;
    if (!w5_ulp_d(exp10m1(0.5), 0x1.14c583ada5b53p+1, 2)) return 20;
    if (!w5_ulp_d(exp10m1(-0.5), -0x1.5e1764edbdb78p-1, 2)) return 21;
    if (!w5_eq_d(exp10m1(INFINITY), INFINITY)) return 22;
    if (!w5_eq_d(exp10m1(-INFINITY), -1.0)) return 23;
    if (!isnan(exp10m1(NAN))) return 24;
    return 0;
}
