// FEATURES: libc.math.asin
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(asin(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(asin(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(asin(1.0), 0x1.921fb54442d18p+0, 2)) return 3;
    if (!m2_ulp_d(asin(-1.0), -0x1.921fb54442d18p+0, 2)) return 4;
    if (!m2_ulp_d(asin(0.5), 0x1.0c152382d7366p-1, 2)) return 5;
    if (!m2_ulp_d(asin(-0.5), -0x1.0c152382d7366p-1, 2)) return 6;
    if (!m2_ulp_d(asin(0.7071067811865476), 0x1.921fb54442d19p-1, 2)) return 7;
    if (!m2_ulp_d(asin(0.9), 0x1.1ea93705fa172p+0, 2)) return 8;
    if (!isnan(asin(1.5))) return 9;
    if (!isnan(asin(-1.5))) return 10;
    if (!isnan(asin(INFINITY))) return 11;
    if (!isnan(asin(NAN))) return 12;
    return 0;
}
