// FEATURES: libc.math.fmax libc.math.fmaxf libc.math.fmaxl libc.math.fmin libc.math.fminf libc.math.fminl
#include <math.h>
// EXIT: 0
int main(void) {
    if (fmax(2.0, 3.0) != 3.0) return 1;
    if (fmax(-2.0, -3.0) != -2.0) return 2;
    if (fmax(2.0, -2.0) != 2.0) return 3;
    if (fmaxf(1.5f, 1.5f) != 1.5f) return 4;
    if (fmaxl(0.5L, -0.5L) != 0.5L) return 5;
    /* NaN handling: return the non-NaN operand */
    if (fmax(1.0, NAN) != 1.0) return 6;
    if (fmax(NAN, 1.0) != 1.0) return 7;
    if (fmaxf(2.0f, NAN) != 2.0f) return 8;
    if (fmaxl(NAN, 3.0L) != 3.0L) return 9;
    if (fmin(2.0, 3.0) != 2.0) return 10;
    if (fmin(-2.0, -3.0) != -3.0) return 11;
    if (fminf(1.5f, 1.5f) != 1.5f) return 12;
    if (fminl(0.5L, -0.5L) != -0.5L) return 13;
    if (fmin(1.0, NAN) != 1.0) return 14;
    if (fmin(NAN, 1.0) != 1.0) return 15;
    if (fminf(2.0f, NAN) != 2.0f) return 16;
    if (fminl(NAN, 3.0L) != 3.0L) return 17;
    /* fmax(+0,-0) may return either; both compare equal - just check value */
    if (!(fmax(0.0, -0.0) == 0.0)) return 18;
    if (!(fmin(0.0, -0.0) == 0.0)) return 19;
    return 0;
}
