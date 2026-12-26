/* ORACLE: glibc 2.34 tgmath value checks */
// FEATURES: libc.tgmath.sin libc.tgmath.cos libc.tgmath.tan libc.tgmath.asin libc.tgmath.acos libc.tgmath.atan libc.tgmath.sinh libc.tgmath.cosh libc.tgmath.tanh libc.tgmath.exp2 libc.tgmath.expm1 libc.tgmath.log10 libc.tgmath.log1p libc.tgmath.log2 libc.tgmath.cbrt
#include <tgmath.h>
#define M_PI 3.14159265358979323846
// EXIT: 0
static int exp2f_check(void);
int main(void) {
    /* trig values */
    if (sin(0.0) != 0.0) return 1;
    if (cos(0.0) != 1.0) return 2;
    if (tan(0.0) != 0.0) return 3;
    if (asin(0.0) != 0.0) return 4;
    if (acos(1.0) != 0.0) return 5;
    if (atan(0.0) != 0.0) return 6;
    /* hyperbolic values */
    if (sinh(0.0) != 0.0) return 7;
    if (cosh(0.0) != 1.0) return 8;
    if (tanh(0.0) != 0.0) return 9;
    /* exp/log family */
    if (exp2(10.0) != 1024.0) return 10;
    if (expm1(0.0) != 0.0) return 11;
    if (log10(100.0) != 2.0) return 12;
    if (log1p(0.0) != 0.0) return 13;
    if (log2(8.0) != 3.0) return 14;
    if (cbrt(8.0) != 2.0) return 15;
    /* float dispatch gives float-exact results */
    {
        float x = 0.0f;
        if (sin(x) != 0.0f) return 16;
        if (cos(x) != 1.0f) return 17;
        if (exp2f_check()) return 18;
    }
    return 0;
}
static int exp2f_check(void) {
    float f = 4.0f;
    return exp2(f) != 16.0f;
}
