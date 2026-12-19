// FEATURES: libc.math.atan2
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(atan2(0.0, 1.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(atan2(-0.0, 1.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(atan2(1.0, 1.0), 0x1.921fb54442d18p-1, 2)) return 3;
    if (!m2_ulp_d(atan2(1.0, 0.0), 0x1.921fb54442d18p+0, 2)) return 4;
    if (!m2_ulp_d(atan2(0.0, -1.0), 0x1.921fb54442d18p+1, 2)) return 5;
    if (!m2_ulp_d(atan2(-0.0, -1.0), -0x1.921fb54442d18p+1, 2)) return 6;
    if (!m2_ulp_d(atan2(-1.0, -1.0), -0x1.2d97c7f3321d2p+1, 2)) return 7;
    if (!m2_ulp_d(atan2(1.0, -1.0), 0x1.2d97c7f3321d2p+1, 2)) return 8;
    if (!m2_ulp_d(atan2(3.0, 4.0), 0x1.4978fa3269ee1p-1, 2)) return 9;
    if (!m2_ulp_d(atan2(1e-300, 1.0), 0x1.56e1fc2f8f359p-997, 2)) return 10;
    if (!m2_ulp_d(atan2(1.0, INFINITY), 0x0.0p+0, 2)) return 11;
    if (!m2_ulp_d(atan2(1.0, -INFINITY), 0x1.921fb54442d18p+1, 2)) return 12;
    if (!m2_ulp_d(atan2(INFINITY, 1.0), 0x1.921fb54442d18p+0, 2)) return 13;
    if (!m2_ulp_d(atan2(INFINITY, INFINITY), 0x1.921fb54442d18p-1, 2)) return 14;
    if (!m2_ulp_d(atan2(INFINITY, -INFINITY), 0x1.2d97c7f3321d2p+1, 2)) return 15;
    if (!isnan(atan2(NAN, 1.0))) return 16;
    if (!isnan(atan2(1.0, NAN))) return 17;
    return 0;
}
