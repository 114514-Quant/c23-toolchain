// FEATURES: libc.math.asinpi libc.math.acospi libc.math.atanpi libc.math.atan2pi
// C23 7.12.4.16-7.12.4.19 inverse-pi functions (new in C23; glibc 2.39 lacks them)
// ORACLE: none
#include <math.h>
#include "aux/util.h"

int main(void) {
    /* asinpi: asin(x)/pi, domain [-1, 1] */
    if (!w5_eq_d(asinpi(0.0), 0.0)) return 1;
    if (!w5_eq_d(asinpi(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(asinpi(1.0), 0.5, 1)) return 3;
    if (!w5_ulp_d(asinpi(-1.0), -0.5, 1)) return 4;
    if (!w5_ulp_d(asinpi(0.5), 1.0 / 6.0, 2)) return 5;
    if (!w5_ulp_d(asinpi(0.5) + acospi(0.5), 0.5, 2)) return 6;
    /* acospi: acos(x)/pi */
    if (!w5_eq_d(acospi(1.0), 0.0)) return 7;
    if (!w5_ulp_d(acospi(-1.0), 1.0, 1)) return 8;
    if (!w5_ulp_d(acospi(0.5), 1.0 / 3.0, 2)) return 9;
    if (!w5_ulp_d(acospi(0.0), 0.5, 1)) return 10;
    /* atanpi: atan(x)/pi, odd */
    if (!w5_eq_d(atanpi(0.0), 0.0)) return 11;
    if (!w5_ulp_d(atanpi(1.0), 0.25, 1)) return 12;
    if (!w5_ulp_d(atanpi(-1.0), -0.25, 1)) return 13;
    if (!w5_ulp_d(atanpi(1.0) + atanpi(1.0), 0.5, 1)) return 14;
    /* atan2pi: atan2(y,x)/pi, range [-1, 1] */
    if (!w5_eq_d(atan2pi(0.0, 1.0), 0.0)) return 15;      /* +0 */
    if (!w5_ulp_d(atan2pi(1.0, 1.0), 0.25, 2)) return 16;
    if (!w5_ulp_d(atan2pi(1.0, -1.0), 0.75, 2)) return 17;
    if (!w5_ulp_d(atan2pi(-1.0, -1.0), -0.75, 2)) return 18;
    if (!w5_ulp_d(atan2pi(1.0, 0.0), 0.5, 1)) return 19;
    if (!w5_ulp_d(atan2pi(1.0, INFINITY), 0.0, 1)) return 20;
    /* domain errors */
    if (!isnan(asinpi(1.5))) return 21;
    if (!isnan(acospi(-1.5))) return 22;
    return 0;
}
