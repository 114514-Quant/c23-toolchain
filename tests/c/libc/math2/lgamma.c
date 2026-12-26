// FEATURES: libc.math.lgamma
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(lgamma(1.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(lgamma(2.0), 0x0.0p+0)) return 2;
    if (!m2_ulp_d(lgamma(0.5), 0x1.250d048e7a1bdp-1, 2)) return 3;
    if (!m2_ulp_d(lgamma(1.5), -0x1.eeb95b094c191p-4, 2)) return 4;
    if (!m2_ulp_d(lgamma(3.0), 0x1.62e42fefa39efp-1, 2)) return 5;
    if (!m2_ulp_d(lgamma(5.0), 0x1.96ca77c922cf9p+1, 2)) return 6;
    if (!m2_ulp_d(lgamma(-0.5), 0x1.43f89a3f0edd6p+0, 2)) return 7;
    if (!m2_ulp_d(lgamma(-1.5), 0x1.b858151820f85p-1, 2)) return 8;
    if (!m2_ulp_d(lgamma(0.1), 0x1.2058e35f3deedp+1, 2)) return 9;
    if (!isinf(lgamma(0.0)) || signbit(lgamma(0.0))) return 10;
    if (!isinf(lgamma(-0.0)) || signbit(lgamma(-0.0))) return 11;
    if (!isinf(lgamma(-1.0)) || signbit(lgamma(-1.0))) return 12;
    if (!isinf(lgamma(-2.0)) || signbit(lgamma(-2.0))) return 13;
    if (!isinf(lgamma(INFINITY)) || signbit(lgamma(INFINITY))) return 14;
    if (!isnan(lgamma(NAN))) return 15;
    return 0;
}
