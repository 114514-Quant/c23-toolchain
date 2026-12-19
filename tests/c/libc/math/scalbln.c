/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.scalbln libc.math.scalblnf libc.math.scalblnl libc.math.scalbn libc.math.scalbnf libc.math.scalbnl
#include <math.h>
// EXIT: 0
int main(void) {
    /* scalbn: x * 2^n computed efficiently */
    if (scalbn(3.0, 4) != 48.0) return 1;
    if (scalbn(3.0, -2) != 0.75) return 2;
    if (scalbn(0.5, 1) != 1.0) return 3;
    if (scalbn(-2.0, 3) != -16.0) return 4;
    if (scalbnf(1.5f, 3) != 12.0f) return 5;
    if (scalbnf(2.0f, -1) != 1.0f) return 6;
    if (scalbnl(1.5L, 4) != 24.0L) return 7;
    if (scalbnl(0.25L, 2) != 1.0L) return 8;
    /* scalbln: long exponent */
    if (scalbln(1.5, 10L) != 1536.0) return 9;
    if (scalbln(2.0, -3L) != 0.25) return 10;
    if (scalblnf(1.5f, 4L) != 24.0f) return 11;
    if (scalblnl(1.5L, 3L) != 12.0L) return 12;
    /* large n: overflow to inf, underflow to 0 */
    if (scalbn(1.0, 10000) != INFINITY) return 13;
    if (scalbn(1.0, -10000) != 0.0) return 14;
    /* special values */
    if (scalbn(0.0, 100) != 0.0) return 15;
    if (!isinf(scalbn(INFINITY, 5))) return 16;
    if (!isnan(scalbn(NAN, 5))) return 17;
    return 0;
}
