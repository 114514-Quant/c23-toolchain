// FEATURES: libc.math.sinpi libc.math.cospi libc.math.tanpi
// C23 7.12.4.13-7.12.4.15 sinpi/cospi/tanpi (new in C23; glibc 2.39 lacks them)
// ORACLE: none
#include <math.h>
#include "aux/util.h"

int main(void) {
    /* exact points */
    if (!w5_ulp_d(sinpi(0.0), 0.0, 1)) return 1;
    if (!w5_eq_d(sinpi(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(sinpi(1.0), 0.0, 1)) return 3;
    if (!w5_ulp_d(sinpi(2.0), 0.0, 1)) return 4;
    if (!w5_ulp_d(sinpi(100.0), 0.0, 1)) return 5;
    if (!w5_eq_d(sinpi(0.5), 1.0)) return 6;
    if (!w5_eq_d(sinpi(-0.5), -1.0)) return 7;
    if (!w5_eq_d(sinpi(2.5), 1.0)) return 8;
    if (!w5_eq_d(cospi(0.0), 1.0)) return 9;
    if (!w5_eq_d(cospi(1.0), -1.0)) return 10;
    if (!w5_eq_d(cospi(2.0), 1.0)) return 11;
    if (!w5_eq_d(cospi(0.5), 0.0)) return 12;
    if (!w5_eq_d(cospi(1.5), 0.0)) return 13;
    if (!w5_eq_d(cospi(-0.5), 0.0)) return 14;
    if (!w5_eq_d(tanpi(0.0), 0.0)) return 15;
    if (!w5_eq_d(tanpi(1.0), 0.0)) return 16;
    if (!w5_eq_d(tanpi(0.25), 1.0)) return 17;
    if (!w5_eq_d(tanpi(-0.25), -1.0)) return 18;
    /* symmetry: sinpi is odd, cospi is even */
    if (!w5_eq_d(sinpi(0.25), -sinpi(-0.25))) return 19;
    if (!w5_eq_d(cospi(0.25), cospi(-0.25))) return 20;
    /* values */
    if (!w5_ulp_d(sinpi(0.25), 0x1.6a09e667f3bccp-1, 2)) return 21;
    if (!w5_ulp_d(cospi(0.25), 0x1.6a09e667f3bcdp-1, 1)) return 22;
    if (!w5_ulp_d(sinpi(1.0 / 6.0), 0x1.fffffffffffffp-2, 2)) return 23;
    if (!w5_ulp_d(cospi(1.0 / 3.0), 0.5, 2)) return 24;
    if (!w5_ulp_d(tanpi(0.125), 0.4142135623730951, 2)) return 25;
    /* periodicity: sinpi(x) = sinpi(x - 2) */
    if (!w5_ulp_d(sinpi(7.25), sinpi(1.25), 1)) return 26;
    /* large argument reduction stays exact */
    if (!w5_ulp_d(sinpi(1000000000000.0), 0.0, 1)) return 27;
    if (!w5_eq_d(cospi(1000000000000.0), 1.0)) return 28;
    /* specials */
    if (!isnan(sinpi(NAN))) return 29;
    if (!isnan(cospi(INFINITY))) return 30;
    return 0;
}
