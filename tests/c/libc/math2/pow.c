// FEATURES: libc.math.pow
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(pow(2.0, 10.0), 0x1.0000000000000p+10)) return 1;
    if (!m2_eq_d(pow(2.0, 0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_eq_d(pow(-2.0, 0.0), 0x1.0000000000000p+0)) return 3;
    if (!m2_eq_d(pow(0.0, 0.0), 0x1.0000000000000p+0)) return 4;
    if (!m2_eq_d(pow(INFINITY, 0.0), 0x1.0000000000000p+0)) return 5;
    if (!m2_eq_d(pow(NAN, 0.0), 0x1.0000000000000p+0)) return 6;
    if (!m2_eq_d(pow(1.0, 10.0), 0x1.0000000000000p+0)) return 7;
    if (!m2_eq_d(pow(-2.0, 2.0), 0x1.0000000000000p+2)) return 8;
    if (!m2_eq_d(pow(-2.0, 3.0), -0x1.0000000000000p+3)) return 9;
    if (!m2_eq_d(pow(2.0, -1.0), 0x1.0000000000000p-1)) return 10;
    if (!m2_eq_d(pow(0.5, -2.0), 0x1.0000000000000p+2)) return 11;
    if (!m2_eq_d(pow(-1.0, 4.0), 0x1.0000000000000p+0)) return 12;
    if (!m2_eq_d(pow(-1.0, 3.0), -0x1.0000000000000p+0)) return 13;
    if (!m2_eq_d(pow(-1.0, INFINITY), 0x1.0000000000000p+0)) return 14;
    if (!m2_ulp_d(pow(2.0, 0.5), 0x1.6a09e667f3bcdp+0, 2)) return 15;
    if (!m2_ulp_d(pow(10.0, 0.5), 0x1.94c583ada5b53p+1, 2)) return 16;
    if (!m2_ulp_d(pow(2.0, -0.5), 0x1.6a09e667f3bcdp-1, 2)) return 17;
    if (!m2_ulp_d(pow(0.5, 10.0), 0x1.0000000000000p-10, 2)) return 18;
    if (!m2_ulp_d(pow(7.5, 1.5), 0x1.48a22f5133b36p+4, 2)) return 19;
    if (!m2_ulp_d(pow(1.1, 100.0), 0x1.aea4e6126bb95p+13, 2)) return 20;
    if (!isinf(pow(2.0, INFINITY)) || signbit(pow(2.0, INFINITY))) return 21;
    if (!isinf(pow(0.5, -INFINITY)) || signbit(pow(0.5, -INFINITY))) return 22;
    if (!isinf(pow(INFINITY, 2.0)) || signbit(pow(INFINITY, 2.0))) return 23;
    if (!isinf(pow(-INFINITY, 2.0)) || signbit(pow(-INFINITY, 2.0))) return 24;
    if (!isinf(pow(0.0, -1.0)) || signbit(pow(0.0, -1.0))) return 25;
    if (!isinf(pow(-INFINITY, 3.0)) || !signbit(pow(-INFINITY, 3.0))) return 26;
    if (!isinf(pow(-0.0, -1.0)) || !signbit(pow(-0.0, -1.0))) return 27;
    if (!m2_eq_d(pow(0.5, INFINITY), 0x0.0p+0)) return 28;
    if (!m2_eq_d(pow(2.0, -INFINITY), 0x0.0p+0)) return 29;
    if (!m2_eq_d(pow(INFINITY, -1.0), 0x0.0p+0)) return 30;
    if (!isnan(pow(-2.0, 0.5))) return 31;
    if (!isnan(pow(NAN, 1.0))) return 32;
    return 0;
}
