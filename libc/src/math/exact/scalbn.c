/* scalbn.c — C23 scalbn/scalbln (7.12.6.3? no: 7.12.10.2-3) and ldexp (7.12.10.4).
 *
 * Strategy: frexp() splits x into m * 2^ex with m in [0.5,1) exactly; the
 * integer exponent is adjusted by n and the value recomposed with at most one
 * rounding (the final multiply), so no double-rounding occurs even when the
 * result is subnormal.
 */
#include <fenv.h>
#include <math.h>
#include "fpbits.h"
#include "fenv_internal.h"

/* 2^e exactly, for -1074 <= e <= 1023 (binary64). */
static double p2d(int e)
{
    union c23_f64bits b;
    if (e >= -1022)
        b.u = (unsigned long long)(e + 1023) << 52;
    else
        b.u = 1ULL << (e + 1074);       /* subnormal powers of two */
    return b.f;
}

static double scalbn_d(double x, long n)
{
    union c23_f64bits b;
    unsigned long long sign;
    double m;
    int ex;
    long e;

    b.f = x;
    sign = b.u & 0x8000000000000000ULL;
    if ((b.u & 0x7FF0000000000000ULL) == 0x7FF0000000000000ULL || b.u == sign)
        return x;                       /* inf, NaN or zero */
    if (n > 100000)
        n = 100000;                     /* |ex| < 1100, so clamping is safe */
    if (n < -100000)
        n = -100000;
    m = frexp(x, &ex);
    e = ex + n;
    if (e > 1024) {
        b.u = sign | 0x7FF0000000000000ULL;
        __c23_fenv_raise(FE_OVERFLOW | FE_INEXACT);
        return b.f;
    }
    if (e == 1024)                      /* m * 2^1024, one rounding */
        return m * p2d(1023) * 2.0;
    if (e >= -1022)
        return m * p2d((int)e);
    if (e <= -1075) {
        b.u = sign;
        __c23_fenv_raise(FE_UNDERFLOW | FE_INEXACT);
        return b.f;
    }
    /* -1074 <= e <= -1023: subnormal result, single rounding */
    return m * p2d((int)e + 1074) * p2d(-1074);
}

/* 2^e exactly, for -149 <= e <= 127 (binary32). */
static float p2f(int e)
{
    union c23_f32bits b;
    if (e >= -126)
        b.u = (unsigned int)(e + 127) << 23;
    else
        b.u = 1u << (e + 149);
    return b.f;
}

static float scalbn_f(float x, long n)
{
    union { float f; unsigned int u; } b;
    unsigned int sign;
    float m;
    int ex;
    long e;

    b.f = x;
    sign = b.u & 0x80000000u;
    if ((b.u & 0x7F800000u) == 0x7F800000u || b.u == sign)
        return x;
    if (n > 100000)
        n = 100000;
    if (n < -100000)
        n = -100000;
    m = frexpf(x, &ex);
    e = ex + n;
    if (e > 128) {
        b.u = sign | 0x7F800000u;
        __c23_fenv_raise(FE_OVERFLOW | FE_INEXACT);
        return b.f;
    }
    if (e == 128)
        return m * p2f(127) * 2.0f;
    if (e >= -126)
        return m * p2f((int)e);
    if (e <= -150) {
        b.u = sign;
        __c23_fenv_raise(FE_UNDERFLOW | FE_INEXACT);
        return b.f;
    }
    return m * p2f((int)e + 149) * p2f(-149);
}

/* 2^e exactly, for -16445 <= e <= 16383 (x87 80-bit). */
static long double p2l(int e)
{
    union c23_f80bits b;
    int i;
    for (i = 0; i < 8; i++)
        b.w[i] = 0;
    if (e >= -16382) {
        b.w[0] = 0x0000;
        b.w[1] = 0x0000;
        b.w[2] = 0x0000;
        b.w[3] = 0x8000;                /* explicit integer bit */
        b.w[4] = (unsigned short)(e + 16383);
    } else {
        unsigned long long m = 1ULL << (e + 16445);
        b.w[0] = (unsigned short)m;
        b.w[1] = (unsigned short)(m >> 16);
        b.w[2] = (unsigned short)(m >> 32);
        b.w[3] = (unsigned short)(m >> 48);
        b.w[4] = 0;
    }
    b.w[5] = 0;
    b.w[6] = 0;
    b.w[7] = 0;
    return b.f;
}

static long double scalbn_l(long double x, long n)
{
    union c23_f80bits b;
    unsigned short sign;
    unsigned long long mant;
    long double m;
    int ex;
    long e;

    b.f = x;
    sign = b.w[4] & 0x8000;
    mant = (unsigned long long)b.w[0]
         | ((unsigned long long)b.w[1] << 16)
         | ((unsigned long long)b.w[2] << 32)
         | ((unsigned long long)b.w[3] << 48);
    if ((b.w[4] & 0x7FFF) == 0x7FFF || mant == 0)
        return x;                       /* inf, NaN or zero */
    if (n > 20000)
        n = 20000;
    if (n < -20000)
        n = -20000;
    m = frexpl(x, &ex);
    e = ex + n;
    if (e > 16384) {
        b.w[0] = 0; b.w[1] = 0; b.w[2] = 0; b.w[3] = 0;
        b.w[4] = sign | 0x7FFF;
        __c23_fenv_raise(FE_OVERFLOW | FE_INEXACT);
        return b.f;
    }
    if (e == 16384)
        return m * p2l(16383) * 2.0L;
    if (e >= -16382)
        return m * p2l((int)e);
    return m * p2l((int)e + 16445) * p2l(-16445);
}

double scalbn(double x, int n)   { return scalbn_d(x, n); }
float scalbnf(float x, int n)    { return scalbn_f(x, n); }
long double scalbnl(long double x, int n) { return scalbn_l(x, n); }

double scalbln(double x, long n) { return scalbn_d(x, n); }
float scalblnf(float x, long n)  { return scalbn_f(x, n); }
long double scalblnl(long double x, long n) { return scalbn_l(x, n); }

double ldexp(double x, int n)    { return scalbn_d(x, n); }
float ldexpf(float x, int n)     { return scalbn_f(x, n); }
long double ldexpl(long double x, int n) { return scalbn_l(x, n); }
