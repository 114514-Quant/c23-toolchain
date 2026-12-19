// FEATURES: libc.math.tan
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(tan(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(tan(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(tan(1.0), 0x1.8eb245cbee3a6p+0, 2)) return 3;
    if (!m2_ulp_d(tan(-1.0), -0x1.8eb245cbee3a6p+0, 2)) return 4;
    if (!m2_ulp_d(tan(0.5), 0x1.17b4f5bf3474ap-1, 2)) return 5;
    if (!m2_ulp_d(tan(2.0), -0x1.17af62e0950f8p+1, 2)) return 6;
    if (!m2_ulp_d(tan(3.0), -0x1.23ef71254b86fp-3, 2)) return 7;
    if (!m2_ulp_d(tan(10.0), 0x1.4bf5f34be3782p-1, 2)) return 8;
    if (!isnan(tan(INFINITY))) return 9;
    if (!isnan(tan(NAN))) return 10;
    return 0;
}
