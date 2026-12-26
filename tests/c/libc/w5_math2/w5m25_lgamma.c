// FEATURES: libc.math.lgamma
// C23 7.12.8.4 lgamma
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_d(lgamma(0.5), 0x1.250d048e7a1c0p-1, 4)) return 1;
    if (!w5_ulp_d(lgamma(100.0), 0x1.67225b4879462p+8, 4)) return 2;
    if (!w5_ulp_d(lgamma(1.0), 0.0, 0)) return 3;
    if (!w5_ulp_d(lgamma(2.0), 0.0, 0)) return 4;
    if (!w5_ulp_d(lgamma(-0.5), 0x1.43f89a3f0edd4p+0, 4)) return 5;
    /* lgamma(200) = ln(199!) ~ 857.93; lgamma(1e300) is huge but finite */
    if (!(lgamma(200.0) > 857.9 && lgamma(200.0) < 858.0)) return 6;
    if (!(lgamma(1e300) > 1e302 && lgamma(1e300) < 1e303)) return 6;
    /* poles: lgamma(0) -> +inf, ERANGE */
    errno = 0;
    if (!(isinf(lgamma(0.0)) && lgamma(0.0) > 0.0)) return 7;
    if (!w5_errno_is(ERANGE)) return 8;
    /* lgamma(inf) = inf, lgamma(1) = 0 */
    if (!(isinf(lgamma(INFINITY)))) return 9;
    if (!isnan(lgamma(NAN))) return 10;
    /* consistency: lgamma(x) == log(|tgamma(x)|) */
    if (!w5_ulp_d(lgamma(3.5), log(fabs(tgamma(3.5))), 2)) return 11;
    return 0;
}
