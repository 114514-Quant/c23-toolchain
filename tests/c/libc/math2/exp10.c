// FEATURES: libc.math.exp10
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(exp10(0.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(exp10(-0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(exp10(1.0), 0x1.4000000000000p+3)) return 3;
    if (!m2_eq_d(exp10(2.0), 0x1.9000000000000p+6)) return 4;
    if (!m2_ulp_d(exp10(3.0), 0x1.f400000000001p+9, 2)) return 5;
    if (!m2_ulp_d(exp10(-1.0), 0x1.9999999999999p-4, 2)) return 6;
    if (!m2_ulp_d(exp10(0.5), 0x1.94c583ada5b53p+1, 2)) return 7;
    if (!m2_ulp_d(exp10(-0.5), 0x1.43d136248490fp-2, 2)) return 8;
    if (!m2_ulp_d(exp10(1.5), 0x1.f9f6e4990f226p+4, 2)) return 9;
    if (!m2_ulp_d(exp10(10.0), 0x1.2a05f20000000p+33, 2)) return 10;
    if (!m2_ulp_d(exp10(-10.0), 0x1.b7cdfd9d7bdbap-34, 2)) return 11;
    if (!isinf(exp10(INFINITY)) || signbit(exp10(INFINITY))) return 12;
    if (!isinf(exp10(310.0)) || signbit(exp10(310.0))) return 13;
    if (!m2_eq_d(exp10(-INFINITY), 0x0.0p+0)) return 14;
    if (!isnan(exp10(NAN))) return 15;
    return 0;
}
