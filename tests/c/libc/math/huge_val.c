/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.HUGE_VAL libc.math.HUGE_VALF libc.math.HUGE_VALL libc.math.INFINITY libc.math.NAN libc.math.isinf libc.math.isnan
#include <math.h>
// EXIT: 0
int main(void) {
    /* HUGE_VAL* are +inf */
    if (!isinf(HUGE_VAL)) return 1;
    if (HUGE_VAL < 0.0) return 2;
    if (!isinf(HUGE_VALF)) return 3;
    if (!isinf(HUGE_VALL)) return 4;

    /* INFINITY is +inf */
    if (!isinf(INFINITY)) return 5;
    if (INFINITY != HUGE_VAL) return 6;

    /* NAN is a quiet NaN */
    if (!isnan(NAN)) return 7;
    if (NAN == NAN) return 8;
    if (issignaling(NAN)) return 9;

    /* arithmetic on infinities */
    if (isinf(-INFINITY) == 0) return 10;
    if (INFINITY + 1.0 != INFINITY) return 11;
    if (INFINITY * 2.0 != INFINITY) return 12;
    if (!isnan(INFINITY - INFINITY)) return 13;
    if (!isnan(INFINITY * 0.0)) return 14;
    if (1.0 / INFINITY != 0.0) return 15;
    return 0;
}
