// FEATURES: libc.math.tan
// C23 7.12.4.9 tan
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(tan(0.0), 0.0)) return 1;
    if (!w5_eq_d(tan(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(tan(0.5), 0x1.17b4f5bf3474ap-1, 2)) return 10;
    if (!w5_ulp_d(tan(1.0), 0x1.8eb245cbee3a6p+0, 1)) return 11;
    if (!w5_ulp_d(tan(2.0), -0x1.17af62e0950f8p+1, 2)) return 12;
    if (!w5_ulp_d(tan(10.0), 0x1.4bf5f34be3782p-1, 2)) return 13;
    if (!w5_ulp_d(tan(1e6), -0x1.7e9768ab734c0p-2, 2)) return 14;
    /* tan is odd */
    if (!w5_ulp_d(tan(-0.7), -tan(0.7), 1)) return 15;
    if (!isnan(tan(NAN))) return 16;
    if (!isnan(tan(INFINITY))) return 17;
    return 0;
}
