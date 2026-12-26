// FEATURES: libc.math.tgamma
// C23 7.12.8.3 tgamma
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    /* Gamma(n) = (n-1)! for positive integers */
    if (!w5_ulp_d(tgamma(1.0), 1.0, 0)) return 1;
    if (!w5_ulp_d(tgamma(5.0), 24.0, 2)) return 2;
    if (!w5_ulp_d(tgamma(10.0), 362880.0, 4)) return 3;
    /* Gamma(0.5) = sqrt(pi) */
    if (!w5_ulp_d(tgamma(0.5), 0x1.c5bf891b4ef6ap+0, 2)) return 4;
    /* Gamma(-0.5) = -2*sqrt(pi) */
    if (!w5_ulp_d(tgamma(-0.5), -0x1.c5bf891b4ef6bp+1, 2)) return 5;
    /* poles at 0 and negative integers: inf/NaN */
    errno = 0;
    if (!(isinf(tgamma(0.0)) && tgamma(0.0) > 0.0)) return 6;
    if (!w5_errno_is(ERANGE)) return 7;
    if (!isnan(tgamma(-1.0))) return 8;
    if (!isnan(tgamma(-2.0))) return 9;
    /* sign: Gamma > 0 on (0,1) and (1,2) */
    if (!(tgamma(1.5) > 0.0)) return 10;
    /* Gamma(1.5) = 0.5*sqrt(pi) */
    if (!w5_ulp_d(tgamma(1.5), 0x1.c5bf891b4ef6ap-1, 4)) return 11;
    /* inf */
    if (!(isinf(tgamma(INFINITY)) && tgamma(INFINITY) > 0.0)) return 12;
    if (!isnan(tgamma(NAN))) return 13;
    return 0;
}
