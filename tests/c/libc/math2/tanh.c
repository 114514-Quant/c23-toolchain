// FEATURES: libc.math.tanh
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(tanh(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(tanh(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(tanh(1.0), 0x1.85efab514f394p-1, 2)) return 3;
    if (!m2_ulp_d(tanh(-1.0), -0x1.85efab514f394p-1, 2)) return 4;
    if (!m2_ulp_d(tanh(0.5), 0x1.d9353d7568af3p-2, 2)) return 5;
    if (!m2_ulp_d(tanh(2.0), 0x1.ed9505e1bc3d4p-1, 2)) return 6;
    if (!m2_ulp_d(tanh(10.0), 0x1.ffffffdc96f35p-1, 2)) return 7;
    if (!m2_eq_d(tanh(INFINITY), 0x1.0000000000000p+0)) return 8;
    if (!m2_eq_d(tanh(-INFINITY), -0x1.0000000000000p+0)) return 9;
    if (!isnan(tanh(NAN))) return 10;
    return 0;
}
