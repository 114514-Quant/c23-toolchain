// FEATURES: libc.math.log2
// C23 7.12.6.10 log2
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(log2(1.0), 0.0)) return 1;
    if (!w5_eq_d(log2(4.0), 2.0)) return 2;
    if (!w5_eq_d(log2(0.25), -2.0)) return 3;
    if (!w5_eq_d(log2(1024.0), 10.0)) return 4;
    if (!w5_ulp_d(log2(7.0), 0x1.675767f54042dp+1, 1)) return 5;
    if (!w5_ulp_d(log2(1e100), 0x1.4c315bf6707b1p+8, 2)) return 6;
    if (!w5_ulp_d(log2(1e-100), -0x1.4c315bf6707b1p+8, 2)) return 7;
    if (!w5_ulp_d(log2(1e300), 0x1.f24a09f1a8b89p+9, 2)) return 8;
    if (!w5_eq_d(log2(INFINITY), INFINITY)) return 9;
    if (!isnan(log2(-1.0))) return 10;
    if (!isnan(log2(NAN))) return 11;
    if (!w5_eq_d(log2(0.0), -INFINITY)) return 12;
    if (!w5_eq_d(log2(-0.0), -INFINITY)) return 13;
    return 0;
}
