// FEATURES: libc.math.exp
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(exp(0.0), 1.0)) return 1;
    if (!w5_eq_d(exp(-0.0), 1.0)) return 2;
    if (!w5_ulp_d(exp(1.0), 0x1.5bf0a8b145769p+1, 1)) return 3;
    if (!w5_ulp_d(exp(-1.0), 0x1.78b56362cef38p-2, 1)) return 4;
    if (!w5_ulp_d(exp(0.5), 0x1.a61298e1e069cp+0, 1)) return 5;
    if (!w5_ulp_d(exp(2.0), 0x1.d8e64b8d4ddaep+2, 1)) return 6;
    if (!w5_ulp_d(exp(709.0), 0x1.d422d2be5dc9bp+1022, 2)) return 7;
    if (!w5_ulp_d(exp(-700.0), 0x1.14f2b0fb9307fp-1010, 2)) return 8;
    if (!w5_eq_d(exp(INFINITY), INFINITY)) return 9;
    if (!w5_eq_d(exp(-INFINITY), 0.0)) return 10;
    if (!isnan(exp(NAN))) return 11;
    if (!isnan(exp(0.0 * INFINITY))) return 12;
    return 0;
}
