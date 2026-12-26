// FEATURES: libc.math.hypot
// C23 7.12.7.3 hypot
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_d(hypot(3.0, 4.0), 5.0, 1)) return 1;
    if (!w5_ulp_d(hypot(5.0, 12.0), 13.0, 1)) return 2;
    if (!w5_ulp_d(hypot(1.0, 1.0), 0x1.6a09e667f3bcdp+0, 1)) return 3;
    if (!w5_ulp_d(hypot(5.0, 7.0), 0x1.13463fa37014ep+3, 2)) return 4;
    /* degenerate cases */
    if (hypot(0.0, 0.0) != 0.0) return 5;
    if (!w5_ulp_d(hypot(3.0, 0.0), 3.0, 0)) return 6;
    if (!w5_ulp_d(hypot(0.0, -4.0), 4.0, 0)) return 7;
    /* hypot is symmetric and even */
    if (!w5_ulp_d(hypot(3.0, 4.0), hypot(4.0, 3.0), 0)) return 8;
    if (!w5_ulp_d(hypot(-3.0, 4.0), 5.0, 1)) return 9;
    /* no spurious overflow: hypot(3e153, 4e153) ~ 5e153 */
    if (!w5_ulp_d(hypot(3e153, 4e153), 5e153, 8)) return 10;
    /* inf handling: hypot(inf, x) = inf even with NaN */
    if (!(isinf(hypot(INFINITY, 1.0)))) return 11;
    if (!(isinf(hypot(1.0, INFINITY)))) return 12;
    if (!isnan(hypot(NAN, 1.0))) return 13;
    return 0;
}
