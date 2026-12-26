// FEATURES: libc.math.atan
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(atan(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(atan(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(atan(1.0), 0x1.921fb54442d18p-1, 2)) return 3;
    if (!m2_ulp_d(atan(-1.0), -0x1.921fb54442d18p-1, 2)) return 4;
    if (!m2_ulp_d(atan(0.5), 0x1.dac670561bb4fp-2, 2)) return 5;
    if (!m2_ulp_d(atan(2.0), 0x1.1b6e192ebbe44p+0, 2)) return 6;
    if (!m2_ulp_d(atan(10.0), 0x1.789bd2c160054p+0, 2)) return 7;
    if (!m2_ulp_d(atan(1e10), 0x1.921fb543d4de0p+0, 2)) return 8;
    if (!m2_ulp_d(atan(INFINITY), 0x1.921fb54442d18p+0, 2)) return 9;
    if (!m2_ulp_d(atan(-INFINITY), -0x1.921fb54442d18p+0, 2)) return 10;
    if (!isnan(atan(NAN))) return 11;
    return 0;
}
