/* ORACLE: none (C23 7.12.12.4-5 fmaximum/fminimum; NaN-propagating, zero signs specified) */
// FEATURES: libc.math.fmaximum libc.math.fmaximumf libc.math.fmaximuml libc.math.fminimum libc.math.fminimumf libc.math.fminimuml
#include <math.h>
// EXIT: 0
int main(void) {
    if (fmaximum(2.0, 3.0) != 3.0) return 1;
    if (fmaximum(3.0, 2.0) != 3.0) return 2;
    if (fminimum(2.0, 3.0) != 2.0) return 3;
    if (fminimum(3.0, 2.0) != 2.0) return 4;
    /* NaN propagates (unlike fmax) */
    if (!isnan(fmaximum(1.0, (double)NAN))) return 3;
    if (!isnan(fminimum(1.0, (double)NAN))) return 4;
    if (!isnan(fmaximum((double)NAN, 1.0))) return 5;
    if (!isnan(fminimum((double)NAN, 1.0))) return 6;
    /* zero signs are specified */
    if (signbit(fmaximum(0.0, -0.0))) return 7;
    if (signbit(fmaximum(-0.0, 0.0))) return 8;
    if (!signbit(fminimum(0.0, -0.0))) return 9;
    if (!signbit(fminimum(-0.0, 0.0))) return 10;
    if (fmaximumf(2.0f, 3.0f) != 3.0f) return 11;
    if (fminimumf(2.0f, 3.0f) != 2.0f) return 12;
    if (fmaximuml(2.0L, 3.0L) != 3.0L) return 13;
    if (fminimuml(2.0l, 3.0L) != 2.0L) return 14;
    if (!isnan(fmaximumf((float)NAN, 1.0f))) return 15;
    return 0;
}
