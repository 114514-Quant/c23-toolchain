// FEATURES: libc.math.rootn
// C23 7.12.7.6 rootn: x^(1/q) with integer q (new in C23; glibc 2.39 lacks it)
// ORACLE: none
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    /* odd q: negative x is valid */
    if (!w5_eq_d(rootn(8.0, 3), 2.0)) return 1;
    if (!w5_eq_d(rootn(27.0, 3), 3.0)) return 2;
    if (!w5_eq_d(rootn(-8.0, 3), -2.0)) return 3;
    if (!w5_eq_d(rootn(-32.0, 5), -2.0)) return 4;
    if (!w5_eq_d(rootn(-1.0, 3), -1.0)) return 5;
    /* even q */
    if (!w5_eq_d(rootn(16.0, 4), 2.0)) return 6;
    if (!w5_eq_d(rootn(1024.0, 10), 2.0)) return 7;
    if (!isnan(rootn(-16.0, 4))) return 8;      /* negative x, even q: NaN */
    if (!isnan(rootn(-1.0, 2))) return 9;
    /* q = 0 is a domain error */
    if (!isnan(rootn(2.0, 0))) return 10;
    /* zeros keep their sign for odd q */
    if (!w5_eq_d(rootn(0.0, 3), 0.0)) return 11;
    if (!w5_eq_d(rootn(-0.0, 3), -0.0)) return 12;
    if (!w5_eq_d(rootn(-0.0, 4), 0.0)) return 13;
    /* poles: 0^(-1/q) */
    errno = 0;
    if (!w5_eq_d(rootn(0.0, -3), INFINITY)) return 14;
    if (!w5_errno_is(ERANGE)) return 15;
    errno = 0;
    if (!w5_eq_d(rootn(-0.0, -3), -INFINITY)) return 16;
    if (!w5_eq_d(rootn(0.0, -2), INFINITY)) return 17;
    /* reciprocal roots */
    if (!w5_ulp_d(rootn(2.0, -2), 0.7071067811865476, 2)) return 18;
    if (!w5_ulp_d(rootn(100.0, -1), 0.01, 1)) return 19;
    return 0;
}
