/* manip.c — C23 fabs (7.12.7.2), copysign (7.12.11.1), nan (7.12.11.2)
 * and modf (7.12.6.8).  All bit-level, no floating-point arithmetic. */
#include "fpbits.h"
#include <math.h>

double fabs(double x)
{
    union c23_f64bits b;
    b.f = x;
    b.u &= 0x7FFFFFFFFFFFFFFFull;
    return b.f;
}

float fabsf(float x)
{
    union c23_f32bits b;
    b.f = x;
    b.u &= 0x7FFFFFFFu;
    return b.f;
}

long double fabsl(long double x)
{
    union c23_f80bits b;
    b.f = x;
    b.w[4] &= 0x7FFF;
    return b.f;
}

double copysign(double x, double y)
{
    union c23_f64bits bx, by;
    bx.f = x;
    by.f = y;
    bx.u &= 0x7FFFFFFFFFFFFFFFull;
    bx.u |= by.u & 0x8000000000000000ull;
    return bx.f;
}

float copysignf(float x, float y)
{
    union c23_f32bits bx, by;
    bx.f = x;
    by.f = y;
    bx.u &= 0x7FFFFFFFu;
    bx.u |= by.u & 0x80000000u;
    return bx.f;
}

long double copysignl(long double x, long double y)
{
    union c23_f80bits bx, by;
    bx.f = x;
    by.f = y;
    bx.w[4] &= 0x7FFF;
    bx.w[4] |= by.w[4] & 0x8000;
    return bx.f;
}

double nan(const char *tag)
{
    (void)tag;
    return __builtin_nan("");
}

float nanf(const char *tag)
{
    (void)tag;
    return __builtin_nanf("");
}

long double nanl(const char *tag)
{
    (void)tag;
    return __builtin_nanl("");
}

double modf(double x, double *ip)
{
    double i;
    i = trunc(x);
    *ip = i;
    return (x == i) ? copysign(0.0, x) : x - i;
}

float modff(float x, float *ip)
{
    float i;
    i = truncf(x);
    *ip = i;
    return (x == i) ? copysignf(0.0f, x) : x - i;
}

long double modfl(long double x, long double *ip)
{
    long double i;
    i = truncl(x);
    *ip = i;
    return (x == i) ? copysignl(0.0L, x) : x - i;
}
