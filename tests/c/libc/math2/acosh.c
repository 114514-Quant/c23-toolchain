// FEATURES: libc.math.acosh
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(acosh(1.0), 0x0.0p+0)) return 1;
    if (!m2_ulp_d(acosh(2.0), 0x1.5124271980434p+0, 2)) return 2;
    if (!m2_ulp_d(acosh(1.5), 0x1.ecc2caec5160ap-1, 2)) return 3;
    if (!m2_ulp_d(acosh(10.0), 0x1.7f21ed1ce05d4p+1, 2)) return 4;
    if (!m2_ulp_d(acosh(1e10), 0x1.7b810429a7c2ap+4, 2)) return 5;
    if (!isinf(acosh(INFINITY)) || signbit(acosh(INFINITY))) return 6;
    if (!isnan(acosh(0.5))) return 7;
    if (!isnan(acosh(0.0))) return 8;
    if (!isnan(acosh(-1.0))) return 9;
    if (!isnan(acosh(NAN))) return 10;
    return 0;
}
