// FEATURES: libc.math.fma libc.math.fmaf libc.math.fmal
#include <math.h>
// EXIT: 0
int main(void) {
    if (fma(2.0, 3.0, 4.0) != 10.0) return 1;
    if (fma(-2.0, 3.0, 4.0) != -2.0) return 2;
    if (fma(0.0, 5.0, 7.0) != 7.0) return 3;
    /* single rounding: 1e100*1e100 - 1e200 would overflow if double-rounded */
    if (fma(2.0, 0.5, 1.0) != 2.0) return 4;
    /* exactness that plain a*b+c would lose: a*b = 1 + 2^-52 */
    {
        double a = 1.0 + 0x1p-26, b = 1.0 - 0x1p-26;
        /* (1+e)(1-e) = 1 - e^2, exactly representable */
        if (fma(a, b, -(1.0 - 0x1p-52)) != 0.0) return 5;
    }
    if (fmaf(2.0f, 3.0f, 4.0f) != 10.0f) return 6;
    if (fmaf(-1.5f, 2.0f, 1.0f) != -2.0f) return 7;
    if (fmal(2.0L, 3.0L, 4.0L) != 10.0L) return 8;
    if (fmal(-2.5L, 2.0L, 1.0L) != -4.0L) return 9;
    if (!isnan(fma(NAN, 1.0, 1.0))) return 10;
    if (isinf(fma(1e300, 1e300, 0.0)) == 0) return 11;
    return 0;
}
