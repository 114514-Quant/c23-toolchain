/* ORACLE: glibc 2.34 tgmath type-generic dispatch */
// FEATURES: libc.tgmath.sin libc.tgmath.exp libc.tgmath.log libc.tgmath.fabs libc.tgmath.sqrt libc.tgmath.pow libc.tgmath.fma libc.tgmath.atan2 libc.tgmath.hypot libc.tgmath.ldexp libc.tgmath.frexp libc.tgmath.fmod libc.tgmath.copysign libc.tgmath.cbrt libc.tgmath.fmax libc.tgmath.fmin libc.tgmath.ceil libc.tgmath.floor libc.tgmath.round libc.tgmath.trunc
#include <tgmath.h>
// EXIT: 0
int main(void) {
    /* float argument -> float result */
    {
        float x = 2.0f;
        if (sqrt(x) != 1.41421356237309504880168872420969808f) return 1;
        if (sizeof(sqrt(x)) != sizeof(float)) return 2;
        if (fabs(x) != 2.0f) return 3;
        if (sizeof(fabs(x)) != sizeof(float)) return 4;
    }
    /* double argument -> double result */
    {
        double x = 2.0;
        if (sqrt(x) != 1.41421356237309504880168872420969808) return 5;
        if (sizeof(sqrt(x)) != sizeof(double)) return 6;
    }
    /* long double argument -> long double result */
    {
        long double x = 4.0L;
        if (sqrt(x) != 2.0L) return 7;
        if (sizeof(sqrt(x)) != sizeof(long double)) return 8;
    }
    /* integer argument promotes to double */
    {
        int i = 4;
        if (sqrt(i) != 2.0) return 9;
        if (sizeof(sqrt(i)) != sizeof(double)) return 10;
    }
    /* two-argument dispatch */
    {
        float a = 3.0f, b = 4.0f;
        if (hypot(a, b) != 5.0f) return 11;
        if (sizeof(hypot(a, b)) != sizeof(float)) return 12;
        double c = 3.0, d = 4.0;
        if (hypot(c, d) != 5.0) return 13;
        if (pow(2.0, 10.0) != 1024.0) return 14;
        if (atan2(1.0, 1.0) != 0.785398163397448309615660845819875721) return 15;
    }
    /* three-argument fma dispatch */
    {
        float a = 2.0f, b = 3.0f, c = 4.0f;
        if (fma(a, b, c) != 10.0f) return 16;
        if (sizeof(fma(a, b, c)) != sizeof(float)) return 17;
        if (fma(2.0, 3.0, 4.0) != 10.0) return 18;
        if (fma(2.0L, 3.0L, 4.0L) != 10.0L) return 19;
    }
    /* exp/log round-trip */
    if (log(exp(1.0)) != 1.0) return 20;
    if (exp(log(2.0)) != 2.0) return 21;
    return 0;
}
