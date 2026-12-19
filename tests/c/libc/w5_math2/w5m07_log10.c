// FEATURES: libc.math.log10
// C23 7.12.6.8 log10
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(log10(1.0), 0.0)) return 1;
    if (!w5_eq_d(log10(100.0), 2.0)) return 2;
    if (!w5_eq_d(log10(0.001), -3.0)) return 3;
    if (!w5_ulp_d(log10(3.0), 0x1.e8927964fd5fdp-2, 1)) return 4;
    if (!w5_ulp_d(log10(2.5), 0x1.977d95ec10c02p-2, 1)) return 5;
    if (!w5_ulp_d(log10(0.5), -0x1.34413509f79ffp-2, 1)) return 6;
    if (!w5_ulp_d(log10(1e-300), -0x1.2cp+8, 1)) return 7;
    if (!w5_eq_d(log10(1e300), 300.0)) return 8;
    if (!w5_eq_d(log10(1e-3), -3.0)) return 9;
    if (!w5_eq_d(log10(INFINITY), INFINITY)) return 10;
    if (!w5_eq_d(log10(0.0), -INFINITY)) return 11;
    if (!isnan(log10(-2.0))) return 12;
    if (!isnan(log10(NAN))) return 13;
    return 0;
}
