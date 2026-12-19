// FEATURES: libc.math.log
// C23 7.12.7.3 log: special values and basic values
// ORACLE: any
#include <math.h>
#include <float.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    /* special values (F.9.4.1): log(+-0) = -inf + divide-by-zero */
    if (!w5_eq_d(log(1.0), 0.0)) return 1;
    if (!w5_eq_d(log(-0.0), -INFINITY)) return 2;
    errno = 0;
    if (!w5_eq_d(log(0.0), -INFINITY)) return 3;
    if (!w5_errno_is(ERANGE)) return 4;
    if (!w5_raised(FE_DIVBYZERO)) return 5;
    /* domain: log(x < 0) = NaN + invalid */
    errno = 0;
    if (!isnan(log(-1.0))) return 6;
    if (!w5_errno_is(EDOM)) return 7;
    if (!w5_raised(FE_INVALID)) return 8;
    if (!isnan(log(-INFINITY))) return 9;
    if (!isnan(log(NAN))) return 10;
    if (!w5_eq_d(log(INFINITY), INFINITY)) return 11;

    /* basic values */
    if (!w5_ulp_d(log(2.0), 0x1.62e42fefa39efp-1, 1)) return 20;
    if (!w5_ulp_d(log(10.0), 0x1.26bb1bbb55516p+1, 1)) return 21;
    if (!w5_ulp_d(log(0.5), -0x1.62e42fefa39efp-1, 1)) return 22;
    if (!w5_ulp_d(log(1.5), 0x1.9f323ecbf984cp-2, 1)) return 23;
    if (!w5_ulp_d(log(1e10), 0x1.7069e2aa2aa5bp+4, 2)) return 24;
    if (!w5_ulp_d(log(1e-10), -0x1.7069e2aa2aa5bp+4, 2)) return 25;
    if (!w5_ulp_d(log(DBL_MIN), -0x1.6232bdd7abcd2p+9, 2)) return 26;
    if (!w5_ulp_d(log(DBL_MAX), 0x1.62e42fefa39efp+9, 2)) return 27;
    return 0;
}
