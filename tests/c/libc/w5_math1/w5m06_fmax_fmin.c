/* ORACLE: glibc 2.34 (fmax/fmin, C23 7.12.12.2-3) */
// FEATURES: libc.math.fmax libc.math.fmaxf libc.math.fmaxl libc.math.fmin libc.math.fminf libc.math.fminl
#include <math.h>
// EXIT: 0
int main(void) {
    if (fmax(2.0, 3.0) != 3.0) return 1;
    if (fmax(3.0, 2.0) != 3.0) return 2;
    if (fmax(-2.0, -3.0) != -2.0) return 3;
    if (fmax(2.0, -2.0) != 2.0) return 4;
    if (fmin(2.0, 3.0) != 2.0) return 5;
    if (fmin(3.0, 2.0) != 2.0) return 6;
    if (fmin(-2.0, -3.0) != -3.0) return 7;
    if (fmin(2.0, -2.0) != -2.0) return 8;
    /* NaN handling: return the numeric operand */
    if (fmax(1.0, (double)NAN) != 1.0) return 9;
    if (fmax((double)NAN, 1.0) != 1.0) return 10;
    if (fmin(1.0, (double)NAN) != 1.0) return 11;
    if (fmin((double)NAN, 1.0) != 1.0) return 12;
    if (!isnan(fmax((double)NAN, (double)NAN))) return 13;
    if (!isnan(fmin((double)NAN, (double)NAN))) return 14;
    if (fmax((double)INFINITY, 1.0) != (double)INFINITY) return 15;
    if (fmin(-(double)INFINITY, 1.0) != -(double)INFINITY) return 16;
    if (fmin((double)INFINITY, 1.0) != 1.0) return 17;
    if (fmax(-(double)INFINITY, 1.0) != 1.0) return 18;
    /* zeros: value is 0 either way; sign is unspecified, do not test it */
    if (fmax(0.0, -0.0) != 0.0) return 19;
    if (fmin(0.0, -0.0) != 0.0) return 20;
    if (fmaxf(2.0f, 3.0f) != 3.0f) return 21;
    if (fminf(2.0f, 3.0f) != 2.0f) return 22;
    if (fmaxf(1.0f, (float)NAN) != 1.0f) return 23;
    if (fmaxl(2.0L, 3.0L) != 3.0L) return 24;
    if (fminl(2.0L, 3.0L) != 2.0L) return 25;
    if (fmaxl(1.0L, (long double)NAN) != 1.0L) return 26;
    return 0;
}
