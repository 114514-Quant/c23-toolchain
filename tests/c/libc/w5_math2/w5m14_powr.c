// FEATURES: libc.math.powr
// C23 7.12.7.5 powr: x^y for x > 0 (new in C23; glibc 2.39 lacks it)
// ORACLE: none
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(powr(2.0, 10.0), 1024.0)) return 1;
    if (!w5_eq_d(powr(4.0, 0.5), 2.0)) return 2;
    if (!w5_eq_d(powr(10.0, 2.0), 100.0)) return 3;
    if (!w5_ulp_d(powr(8.0, 1.0 / 3.0), 2.0, 2)) return 4;
    if (!w5_eq_d(powr(0.5, -1.0), 2.0)) return 5;
    if (!w5_eq_d(powr(2.0, -1.0), 0.5)) return 6;
    if (!w5_eq_d(powr(1.0, 12345.0), 1.0)) return 7;
    if (!w5_eq_d(powr(7.0, 1.0), 7.0)) return 8;
    if (!w5_eq_d(powr(2.0, 0.0), 1.0)) return 9;
    if (!w5_ulp_d(powr(2.0, 0.5), 0x1.6a09e667f3bcdp+0, 1)) return 10;
    if (!w5_ulp_d(powr(10.0, 0.5), 0x1.94c583ada5b53p+1, 1)) return 11;
    /* domain: x < 0 is invalid (unlike pow) */
    errno = 0;
    if (!isnan(powr(-2.0, 0.5))) return 12;
    if (!w5_errno_is(EDOM)) return 13;
    /* x = 0: +0 for y > 0, pole for y < 0, invalid for y = 0 */
    if (!w5_eq_d(powr(0.0, 2.0), 0.0)) return 14;
    if (!w5_eq_d(powr(0.0, 0.5), 0.0)) return 15;
    errno = 0;
    if (!w5_eq_d(powr(0.0, -2.0), INFINITY)) return 16;
    if (!w5_errno_is(ERANGE)) return 17;
    errno = 0;
    if (!isnan(powr(0.0, 0.0))) return 18;
    if (!w5_errno_is(EDOM)) return 19;
    /* infinities */
    if (!w5_eq_d(powr(INFINITY, 2.0), INFINITY)) return 20;
    if (!w5_eq_d(powr(2.0, INFINITY), INFINITY)) return 21;
    if (!w5_eq_d(powr(2.0, -INFINITY), 0.0)) return 22;
    if (!w5_eq_d(powr(0.5, INFINITY), 0.0)) return 23;
    return 0;
}
