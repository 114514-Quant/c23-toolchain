// FEATURES: libc.math.atan libc.math.atan2
// C23 7.12.4.3 atan / 7.12.4.4 atan2
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    /* atan */
    if (!w5_eq_d(atan(0.0), 0.0)) return 1;
    if (!w5_eq_d(atan(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(atan(1.0), 0x1.921fb54442d18p-1, 1)) return 3;   /* pi/4 */
    if (!w5_ulp_d(atan(0.5), 0x1.dac670561bb4fp-2, 1)) return 4;
    if (!w5_ulp_d(atan(2.0), 0x1.1b6e192ebbe44p+0, 1)) return 5;
    if (!w5_ulp_d(atan(-1.0), -0x1.921fb54442d18p-1, 1)) return 6;
    /* atan(inf) = pi/2 */
    if (!w5_ulp_d(atan(INFINITY), 0x1.921fb54442d18p+0, 1)) return 7;
    if (!w5_ulp_d(atan(-INFINITY), -0x1.921fb54442d18p+0, 1)) return 8;
    if (!isnan(atan(NAN))) return 9;
    /* atan2 */
    if (!w5_eq_d(atan2(0.0, 1.0), 0.0)) return 10;
    if (!w5_eq_d(atan2(-0.0, 1.0), -0.0)) return 11;
    if (!w5_ulp_d(atan2(1.0, 1.0), 0x1.921fb54442d18p-1, 1)) return 12;
    if (!w5_ulp_d(atan2(1.0, -1.0), 0x1.2d97c7f3321d2p+1, 1)) return 13;
    if (!w5_ulp_d(atan2(-1.0, -1.0), -0x1.2d97c7f3321d2p+1, 1)) return 14;
    if (!w5_ulp_d(atan2(0.0, -1.0), 0x1.921fb54442d18p+1, 1)) return 15;
    if (!w5_ulp_d(atan2(-0.0, -1.0), -0x1.921fb54442d18p+1, 1)) return 16;
    if (!w5_ulp_d(atan2(1.0, 0.0), 0x1.921fb54442d18p+0, 1)) return 17;
    if (!w5_ulp_d(atan2(1.0, INFINITY), 0.0, 0)) return 18;
    if (!w5_ulp_d(atan2(INFINITY, INFINITY), 0x1.921fb54442d18p-1, 2)) return 19;
    if (!isnan(atan2(NAN, 1.0))) return 20;
    if (!isnan(atan2(1.0, NAN))) return 21;
    return 0;
}
