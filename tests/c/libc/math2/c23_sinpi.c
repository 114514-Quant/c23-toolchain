// FEATURES: libc.math.sinpi
// FEATURES: libc.math.cospi
// FEATURES: libc.math.tanpi
// FEATURES: libc.math.sinpif
// FEATURES: libc.math.cospif
// FEATURES: libc.math.tanpif
// EXIT: 0
// ORACLE: none
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(sinpi(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(sinpi(-0.0), -0x0.0p+0)) return 2;
    if (!m2_eq_d(sinpi(0.5), 0x1.0000000000000p+0)) return 3;
    if (!m2_eq_d(sinpi(-0.5), -0x1.0000000000000p+0)) return 4;
    if (!((sinpi(1.0)) == 0.0)) return 5;
    if (!((sinpi(2.0)) == 0.0)) return 6;
    if (!m2_eq_d(cospi(0.0), 0x1.0000000000000p+0)) return 7;
    if (!m2_eq_d(cospi(-0.0), 0x1.0000000000000p+0)) return 8;
    if (!m2_eq_d(cospi(1.0), -0x1.0000000000000p+0)) return 9;
    if (!m2_eq_d(cospi(2.0), 0x1.0000000000000p+0)) return 10;
    if (!((cospi(0.5)) == 0.0)) return 11;
    if (!((cospi(-0.5)) == 0.0)) return 12;
    if (!m2_eq_d(tanpi(0.0), 0x0.0p+0)) return 13;
    if (!m2_eq_d(tanpi(-0.0), -0x0.0p+0)) return 14;
    if (!m2_eq_d(tanpi(0.25), 0x1.0000000000000p+0)) return 15;
    if (!m2_eq_d(tanpi(-0.25), -0x1.0000000000000p+0)) return 16;
    if (!m2_eq_d(tanpi(0.75), -0x1.0000000000000p+0)) return 17;
    if (!((tanpi(1.0)) == 0.0)) return 18;
    if (!m2_ulp_d(sinpi(0.25), 0x1.6a09e667f3bcdp-1, 2)) return 19;
    if (!m2_ulp_d(sinpi(0.75), 0x1.6a09e667f3bcdp-1, 2)) return 20;
    if (!m2_ulp_d(sinpi(-0.25), -0x1.6a09e667f3bcdp-1, 2)) return 21;
    if (!m2_ulp_d(sinpi(0.1), 0x1.3c6ef372fe950p-2, 2)) return 22;
    if (!m2_ulp_d(sinpi(3.25), -0x1.6a09e667f3bcdp-1, 2)) return 23;
    if (!m2_ulp_d(sinpi(10.2), 0x1.2cf2304755a4ep-1, 2)) return 24;
    if (!m2_ulp_d(cospi(0.25), 0x1.6a09e667f3bcdp-1, 2)) return 25;
    if (!m2_ulp_d(cospi(0.75), -0x1.6a09e667f3bcdp-1, 2)) return 26;
    if (!m2_ulp_d(cospi(0.1), 0x1.e6f0e134454ffp-1, 2)) return 27;
    if (!m2_ulp_d(tanpi(0.1), 0x1.4cb7bfb4961afp-2, 2)) return 28;
    if (!m2_ulp_d(tanpi(0.2), 0x1.73fd61d9df543p-1, 2)) return 29;
    if (!m2_eq_f(sinpif(0.0f), 0x0.0p+0f)) return 30;
    if (!m2_eq_f(sinpif(0.5f), 0x1.0000000000000p+0f)) return 31;
    if (!((cospif(0.5f)) == 0.0)) return 32;
    if (!m2_eq_f(tanpif(0.25f), 0x1.0000000000000p+0f)) return 33;
    if (!m2_ulp_f(sinpif(0.25f), 0x1.6a09e60000000p-1f, 2)) return 34;
    if (!m2_ulp_f(cospif(0.25f), 0x1.6a09e60000000p-1f, 2)) return 35;
    if (!m2_ulp_f(tanpif(0.75f), -0x1.0000000000000p+0f, 2)) return 36;
    if (!isnan(sinpi(NAN))) return 37;
    if (!isnan(cospi(NAN))) return 38;
    if (!isnan(tanpi(NAN))) return 39;
    return 0;
}
