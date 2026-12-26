// FEATURES: libc.math.pow
// C23 7.12.7.4 pow: special values (F.9.4.4) and basic values
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    /* identity cases */
    if (!w5_eq_d(pow(1.0, 3.0), 1.0)) return 1;
    if (!w5_eq_d(pow(2.5, 0.0), 1.0)) return 2;
    if (!w5_eq_d(pow(2.5, -0.0), 1.0)) return 3;
    if (!w5_eq_d(pow(-1.0, 0.0), 1.0)) return 4;
    if (!w5_eq_d(pow(NAN, 0.0), 1.0)) return 5;      /* pow(nan, 0) = 1 */
    /* integer exponents */
    if (!w5_eq_d(pow(2.0, 10.0), 1024.0)) return 6;
    if (!w5_eq_d(pow(2.0, -10.0), 0x1p-10)) return 7;
    if (!w5_eq_d(pow(3.0, 4.0), 81.0)) return 8;
    if (!w5_eq_d(pow(-2.0, 3.0), -8.0)) return 9;
    if (!w5_eq_d(pow(-2.0, 2.0), 4.0)) return 10;
    if (!w5_eq_d(pow(-1.0, 3.0), -1.0)) return 11;
    /* non-integer values */
    if (!w5_ulp_d(pow(2.0, 0.5), 0x1.6a09e667f3bcdp+0, 1)) return 12;
    if (!w5_ulp_d(pow(10.0, 0.5), 0x1.94c583ada5b53p+1, 1)) return 13;
    if (!w5_ulp_d(pow(1.001, 1000.0), 0x1.5bc429d555f6dp+1, 2)) return 14;
    if (!w5_ulp_d(pow(0.5, -1.0), 2.0, 0)) return 15;
    /* domain: negative base, non-integer exponent -> NaN + invalid */
    errno = 0;
    if (!isnan(pow(-2.0, 0.5))) return 16;
    if (!w5_errno_is(EDOM)) return 17;
    if (!w5_raised(FE_INVALID)) return 18;
    /* pole: 0^-1 = +-inf + divide-by-zero */
    errno = 0;
    if (!w5_eq_d(pow(0.0, -1.0), INFINITY)) return 19;
    if (!w5_errno_is(ERANGE)) return 20;
    if (!w5_eq_d(pow(-0.0, -1.0), -INFINITY)) return 21;
    if (!w5_eq_d(pow(0.0, -3.0), INFINITY)) return 22;
    if (!w5_eq_d(pow(-0.0, -3.0), -INFINITY)) return 23;
    /* overflow / underflow */
    errno = 0;
    if (!w5_eq_d(pow(10.0, 400.0), INFINITY)) return 24;
    if (!w5_eq_d(pow(10.0, -400.0), 0.0)) return 25;
    /* infinities */
    if (!w5_eq_d(pow(INFINITY, 2.0), INFINITY)) return 26;
    if (!w5_eq_d(pow(INFINITY, -2.0), 0.0)) return 27;
    if (!w5_eq_d(pow(-INFINITY, 3.0), -INFINITY)) return 28;
    if (!w5_eq_d(pow(0.5, INFINITY), 0.0)) return 29;
    if (!w5_eq_d(pow(2.0, INFINITY), INFINITY)) return 30;
    if (!w5_eq_d(pow(2.0, -INFINITY), 0.0)) return 31;
    if (!w5_eq_d(pow(1.0, INFINITY), 1.0)) return 32;   /* F.9.4.4: pow(1, y) = 1 */
    if (!isnan(pow(NAN, 2.0))) return 33;
    if (!w5_eq_d(pow(-1.0, INFINITY), 1.0)) return 34;
    if (!w5_eq_d(pow(-1.0, -INFINITY), 1.0)) return 35;
    return 0;
}
