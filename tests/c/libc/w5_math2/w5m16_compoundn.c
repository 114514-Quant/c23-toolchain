// FEATURES: libc.math.compoundn
// C23 7.12.7.16 compoundn: (1+x)^n (new in C23; glibc 2.39 lacks it)
// ORACLE: none
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(compoundn(0.0, 5), 1.0)) return 1;
    if (!w5_eq_d(compoundn(1.0, 10), 1024.0)) return 2;
    if (!w5_eq_d(compoundn(0.5, 2), 2.25)) return 3;
    if (!w5_eq_d(compoundn(-0.5, 2), 0.25)) return 4;
    if (!w5_eq_d(compoundn(-1.0, 3), 0.0)) return 5;
    if (!w5_eq_d(compoundn(-1.0, 2), 0.0)) return 6;
    if (!w5_eq_d(compoundn(-2.0, 3), -1.0)) return 7;
    if (!w5_eq_d(compoundn(-3.0, 2), 4.0)) return 8;
    if (!w5_eq_d(compoundn(1.0, 62), 0x1p62)) return 9;
    if (!w5_eq_d(compoundn(0.0, 0), 1.0)) return 10;
    if (!w5_ulp_d(compoundn(0.1, 3), 1.331, 2)) return 11;
    if (!w5_ulp_d(compoundn(1.0, 1000), 0x1p1000, 1)) return 12;
    /* NaN with n = 0 is 1; NaN otherwise */
    if (!w5_eq_d(compoundn(NAN, 0), 1.0)) return 13;
    if (!isnan(compoundn(NAN, 5))) return 14;
    if (!w5_eq_d(compoundn(INFINITY, 2), INFINITY)) return 15;
    /* overflow is a range error */
    errno = 0;
    if (!w5_eq_d(compoundn(1.0, 1024), INFINITY)) return 16;
    if (!w5_errno_is(ERANGE)) return 17;
    /* underflow to zero */
    errno = 0;
    if (!w5_eq_d(compoundn(-0.9999999, 100000), 0.0)) return 18;
    return 0;
}
