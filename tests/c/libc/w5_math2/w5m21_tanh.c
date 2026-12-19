// FEATURES: libc.math.tanh
// C23 7.12.6.3 tanh
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_d(tanh(0.5), 0x1.d9353d7568af3p-2, 1)) return 1;
    if (!w5_ulp_d(tanh(1.0), 0x1.85efab514f394p-1, 1)) return 2;
    if (!w5_ulp_d(tanh(-0.5), -0x1.d9353d7568af3p-2, 1)) return 3;
    if (!w5_eq_d(tanh(0.0), 0.0)) return 4;
    if (!w5_eq_d(tanh(-0.0), -0.0)) return 5;
    /* |tanh| < 1, saturates to +-1 */
    if (!(fabs(tanh(0.5)) < 1.0)) return 6;
    if (!w5_ulp_d(tanh(100.0), 1.0, 1)) return 7;
    if (!w5_ulp_d(tanh(-100.0), -1.0, 1)) return 8;
    /* tanh is odd */
    if (!w5_ulp_d(tanh(-0.5) + tanh(0.5), 0.0, 0)) return 9;
    /* inf */
    if (!w5_ulp_d(tanh(INFINITY), 1.0, 0)) return 10;
    if (!w5_ulp_d(tanh(-INFINITY), -1.0, 0)) return 11;
    return 0;
}
