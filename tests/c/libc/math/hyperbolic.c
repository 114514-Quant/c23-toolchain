// FEATURES: libc.math.sinh libc.math.sinhf libc.math.sinhl libc.math.cosh libc.math.coshf libc.math.coshl libc.math.tanh libc.math.tanhf libc.math.tanhl libc.math.asinh libc.math.acosh libc.math.atanh
#include <math.h>
// EXIT: 0
int main(void) {
    if (sinh(0.0) != 0.0) return 1;
    if (cosh(0.0) != 1.0) return 2;
    if (tanh(0.0) != 0.0) return 3;
    if (sinh(1.0) - (exp(1.0) - exp(-1.0))/2.0 > 1e-15) return 4;
    if (cosh(1.0) - (exp(1.0) + exp(-1.0))/2.0 > 1e-15) return 5;
    if (tanh(1.0) - sinh(1.0)/cosh(1.0) > 1e-15) return 6;
    if (tanh(100.0) != 1.0) return 7;
    if (tanh(-100.0) != -1.0) return 8;
    if (sinhf(0.0f) != 0.0f) return 9;
    if (coshf(0.0f) != 1.0f) return 10;
    if (tanhf(0.0f) != 0.0f) return 11;
    if (sinhl(0.0L) != 0.0L) return 12;
    if (coshl(0.0L) != 1.0L) return 13;
    if (tanhl(0.0L) != 0.0L) return 14;
    /* inverses */
    if (asinh(0.0) != 0.0) return 15;
    if (asinh(sinh(2.0)) - 2.0 > 1e-15) return 16;
    if (acosh(1.0) != 0.0) return 17;
    if (acosh(cosh(2.0)) - 2.0 > 1e-15) return 18;
    if (atanh(0.0) != 0.0) return 19;
    if (atanh(tanh(0.5)) - 0.5 > 1e-15) return 20;
    /* domain */
    if (!isnan(acosh(0.5))) return 21;
    if (!isnan(atanh(2.0))) return 22;
    return 0;
}
