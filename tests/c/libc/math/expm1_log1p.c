// FEATURES: libc.math.expm1 libc.math.expm1f libc.math.expm1l libc.math.log1p libc.math.log1pf libc.math.log1pl
#include <math.h>
// EXIT: 0
int main(void) {
    if (expm1(0.0) != 0.0) return 1;
    /* accurate near zero: expm1(tiny) ~ tiny, not 0 */
    if (expm1(1e-30) != 1e-30) return 2;
    if (expm1(1.0) - (exp(1.0) - 1.0) > 1e-15) return 3;
    if (expm1f(0.5f) - (expf(0.5f) - 1.0f) > 1e-6f) return 4;
    if (expm1l(0.0L) != 0.0L) return 5;
    if (log1p(0.0) != 0.0) return 6;
    /* accurate near zero */
    if (log1p(1e-30) != 1e-30) return 7;
    if (log1p(exp(1.0) - 1.0) - 1.0 > 1e-15) return 8;
    if (log1pf(1.0f) - (float)log(2.0) > 1e-6f) return 9;
    if (log1pl(0.0L) != 0.0L) return 10;
    /* domain */
    if (!isnan(log1p(-2.0))) return 11;
    if (log1p(-1.0) != -INFINITY) return 12;
    return 0;
}
