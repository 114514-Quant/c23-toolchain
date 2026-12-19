// FEATURES: libc.math.pown
// C23 7.12.7.4 pown: x^n with integer n (new in C23; glibc 2.39 lacks it)
// ORACLE: none
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    if (!w5_eq_d(pown(2.0, 10), 1024.0)) return 1;
    if (!w5_eq_d(pown(2.0, -10), 0x1p-10)) return 2;
    if (!w5_eq_d(pown(-2.0, 3), -8.0)) return 3;
    if (!w5_eq_d(pown(-2.0, 2), 4.0)) return 4;
    if (!w5_eq_d(pown(-2.0, 0), 1.0)) return 5;
    if (!w5_eq_d(pown(0.0, 0), 1.0)) return 6;
    if (!w5_eq_d(pown(0.0, 5), 0.0)) return 7;
    if (!w5_eq_d(pown(0.0, 63), 0.0)) return 8;
    if (!w5_eq_d(pown(1.0, 1000000), 1.0)) return 9;
    if (!w5_eq_d(pown(2.0, 62), 0x1p62)) return 10;
    if (!w5_ulp_d(pown(0.5, 63), 0x1p-63, 0)) return 11;
    if (!w5_eq_d(pown(-1.0, 1000001), -1.0)) return 12;
    /* NaN propagates through nonzero exponents */
    if (!isnan(pown(NAN, 5))) return 13;
    if (!w5_eq_d(pown(NAN, 0), 1.0)) return 14;
    /* infinities */
    if (!w5_eq_d(pown(INFINITY, 2), INFINITY)) return 15;
    if (!w5_eq_d(pown(INFINITY, -2), 0.0)) return 16;
    if (!w5_eq_d(pown(-INFINITY, 3), -INFINITY)) return 17;
    /* pole: 0^-n is a range error */
    errno = 0;
    if (!w5_eq_d(pown(0.0, -5), INFINITY)) return 18;
    if (!w5_errno_is(ERANGE)) return 19;
    errno = 0;
    if (!w5_eq_d(pown(-0.0, -5), -INFINITY)) return 20;
    if (!w5_errno_is(ERANGE)) return 21;
    /* overflow */
    errno = 0;
    if (!w5_eq_d(pown(10.0, 400), INFINITY)) return 22;
    if (!w5_errno_is(ERANGE)) return 23;
    return 0;
}
