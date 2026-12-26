// FEATURES: libc.math.asinh
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(asinh(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(asinh(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(asinh(1.0), 0x1.c34366179d427p-1, 2)) return 3;
    if (!m2_ulp_d(asinh(-1.0), -0x1.c34366179d427p-1, 2)) return 4;
    if (!m2_ulp_d(asinh(0.5), 0x1.ecc2caec5160ap-2, 2)) return 5;
    if (!m2_ulp_d(asinh(10.0), 0x1.7fc5c506d2bdbp+1, 2)) return 6;
    if (!isinf(asinh(INFINITY)) || signbit(asinh(INFINITY))) return 7;
    if (!isinf(asinh(-INFINITY)) || !signbit(asinh(-INFINITY))) return 8;
    if (!isnan(asinh(NAN))) return 9;
    return 0;
}
