// FEATURES: libc.math.atanh
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(atanh(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(atanh(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(atanh(0.5), 0x1.193ea7aad030ap-1, 2)) return 3;
    if (!m2_ulp_d(atanh(-0.5), -0x1.193ea7aad030ap-1, 2)) return 4;
    if (!m2_ulp_d(atanh(0.9), 0x1.78e360604b32dp+0, 2)) return 5;
    if (!m2_ulp_d(atanh(0.1), 0x1.9af93cd234412p-4, 2)) return 6;
    if (!isinf(atanh(1.0)) || signbit(atanh(1.0))) return 7;
    if (!isinf(atanh(-1.0)) || !signbit(atanh(-1.0))) return 8;
    if (!isnan(atanh(1.5))) return 9;
    if (!isnan(atanh(-2.0))) return 10;
    if (!isnan(atanh(INFINITY))) return 11;
    if (!isnan(atanh(NAN))) return 12;
    return 0;
}
