// FEATURES: libc.math.expm1
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(expm1(0.0), 0.0)) return 1;
    if (!w5_eq_d(expm1(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(expm1(1.0), 0x1.b7e151628aed2p+0, 2)) return 3;
    if (!w5_ulp_d(expm1(-1.0), -0x1.43a54e4e98864p-1, 2)) return 4;
    if (!w5_ulp_d(expm1(1e-6), 0x1.0c6f82d72bca9p-20, 2)) return 5;
    if (!w5_ulp_d(expm1(-1e-6), -0x1.0c6f713f92497p-20, 2)) return 6;
    if (!w5_ulp_d(expm1(50.0), 0x1.19103e4080b45p+72, 2)) return 7;
    if (!w5_ulp_d(expm1(-30.0), -0x1.ffffffffffcb5p-1, 2)) return 8;
    if (!w5_eq_d(expm1(-INFINITY), -1.0)) return 9;
    if (!w5_eq_d(expm1(INFINITY), INFINITY)) return 10;
    if (!isnan(expm1(NAN))) return 11;
    return 0;
}
