// FEATURES: libc.math.acos
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(acos(1.0), 0x0.0p+0)) return 1;
    if (!m2_ulp_d(acos(-1.0), 0x1.921fb54442d18p+1, 2)) return 2;
    if (!m2_ulp_d(acos(0.0), 0x1.921fb54442d18p+0, 2)) return 3;
    if (!m2_ulp_d(acos(0.5), 0x1.0c152382d7366p+0, 2)) return 4;
    if (!m2_ulp_d(acos(-0.5), 0x1.0c152382d7366p+1, 2)) return 5;
    if (!m2_ulp_d(acos(0.9), 0x1.cdd9f8f922e98p-2, 2)) return 6;
    if (!isnan(acos(1.5))) return 7;
    if (!isnan(acos(-2.0))) return 8;
    if (!isnan(acos(NAN))) return 9;
    return 0;
}
