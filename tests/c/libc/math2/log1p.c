// FEATURES: libc.math.log1p
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(log1p(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(log1p(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(log1p(1.0), 0x1.62e42fefa39efp-1, 2)) return 3;
    if (!m2_ulp_d(log1p(-0.5), -0x1.62e42fefa39efp-1, 2)) return 4;
    if (!m2_ulp_d(log1p(0.1), 0x1.8663f793c46c7p-4, 2)) return 5;
    if (!m2_ulp_d(log1p(10.0), 0x1.32ee3b77f374cp+1, 2)) return 6;
    if (!m2_ulp_d(log1p(1e10), 0x1.7069e2aa3184ep+4, 2)) return 7;
    if (!(fabs(log1p(1e-12) - 1e-12) <= 0x1.357c299a88ea7p-80)) return 8;
    if (!isinf(log1p(-1.0)) || !signbit(log1p(-1.0))) return 9;
    if (!isnan(log1p(-2.0))) return 10;
    if (!isnan(log1p(NAN))) return 11;
    if (!isinf(log1p(INFINITY)) || signbit(log1p(INFINITY))) return 12;
    return 0;
}
