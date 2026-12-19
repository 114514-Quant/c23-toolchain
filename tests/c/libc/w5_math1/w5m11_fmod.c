/* ORACLE: glibc 2.34 (fmod, C23 7.12.10.1) */
// FEATURES: libc.math.fmod libc.math.fmodf libc.math.fmodl libc.math.isnan
#include <math.h>
// EXIT: 0
int main(void) {
    if (fmod(6.5, 2.0) != 0.5) return 1;
    if (fmod(-6.5, 2.0) != -0.5) return 2;
    if (fmod(6.5, -2.0) != 0.5) return 3;
    if (fmod(-6.5, -2.0) != -0.5) return 4;
    if (fmod(5.0, 2.5) != 0.0) return 5;
    if (signbit(fmod(-0.0, 1.0)) == 0) return 6;
    if (fmod(0.0, 1.0) != 0.0) return 7;
    /* sign of result follows x */
    if (fmod(-7.5, 2.0) != -1.5) return 8;
    if (fmod(7.5, -2.0) != 1.5) return 9;
    /* x finite, y infinite: result is x */
    if (fmod(3.0, (double)INFINITY) != 3.0) return 10;
    if (fmod(-3.0, (double)INFINITY) != -3.0) return 11;
    /* NaN cases */
    if (!isnan(fmod(1.0, 0.0))) return 12;
    if (!isnan(fmod((double)INFINITY, 1.0))) return 13;
    if (!isnan(fmod((double)NAN, 1.0))) return 14;
    if (!isnan(fmod(1.0, (double)NAN))) return 15;
    if (fmodf(6.5f, 2.0f) != 0.5f) return 16;
    if (fmodl(6.5L, 2.0L) != 0.5L) return 17;
    return 0;
}
