/* ilogb.c — C23 ilogb/llogb (7.12.6.5) and logb (7.12.6.7). */
#include <limits.h>
#include <math.h>
#include <fenv.h>
#include "fpbits.h"
#include "fenv_internal.h"

int ilogb(double x)
{
    union c23_f64bits b;
    unsigned long long u, m;
    int E, k;
    b.f = x;
    u = b.u & 0x7FFFFFFFFFFFFFFFull;
    E = C23_DBL_EXP(u);
    if (E == 0x7FF)
        return C23_DBL_MANT(u) ? FP_ILOGBNAN : INT_MAX;
    if (u == 0)
        return FP_ILOGB0;
    if (E == 0) {
        m = C23_DBL_MANT(u);
        for (k = 0; (m & (1ULL << 52)) == 0; k++)
            m <<= 1;
        return -1022 - k;
    }
    return E - 1023;
}

long llogb(double x)
{
    return (long)ilogb(x);
}

int ilogbf(float x)
{
    union c23_f32bits b;
    unsigned int u, m;
    int E, k;
    b.f = x;
    u = b.u & 0x7FFFFFFFu;
    E = C23_FLT_EXP(u);
    if (E == 0xFF)
        return C23_FLT_MANT(u) ? FP_ILOGBNAN : INT_MAX;
    if (u == 0)
        return FP_ILOGB0;
    if (E == 0) {
        k = 0;
        m = C23_FLT_MANT(u);
        for (; (m & (1u << 23)) == 0; k++)
            m <<= 1;
        return -126 - k;
    }
    return E - 127;
}

long llogbf(float x)
{
    return (long)ilogbf(x);
}

int ilogbl(long double x)
{
    union c23_f80bits b;
    unsigned short se;
    unsigned long long m;
    int k;
    b.f = x;
    se = b.w[4];
    m = (unsigned long long)b.w[0]
      | ((unsigned long long)b.w[1] << 16)
      | ((unsigned long long)b.w[2] << 32)
      | ((unsigned long long)b.w[3] << 48);
    if (C23_F80_EXP(se) == 0x7FFF)
        return (m & 0x7FFFFFFFFFFFFFFFull) ? FP_ILOGBNAN : INT_MAX;
    if (m == 0)
        return FP_ILOGB0;
    if (C23_F80_EXP(se) == 0) {
        for (k = 0; (m & (1ULL << 63)) == 0; k++)
            m <<= 1;
        return -16382 - k;
    }
    return C23_F80_EXP(se) - 16383;
}

long llogbl(long double x)
{
    return (long)ilogbl(x);
}

double logb(double x)
{
    if (x != x)
        return x;
    if (x == 0.0) {
        __c23_fenv_raise(FE_DIVBYZERO);
        return -__builtin_huge_val();
    }
    if (x == __builtin_huge_val() || x == -__builtin_huge_val())
        return __builtin_huge_val();
    return (double)ilogb(x);
}

float logbf(float x)
{
    if (x != x)
        return x;
    if (x == 0.0f) {
        __c23_fenv_raise(FE_DIVBYZERO);
        return -__builtin_huge_valf();
    }
    if (x == __builtin_huge_valf() || x == -__builtin_huge_valf())
        return __builtin_huge_valf();
    return (float)ilogbf(x);
}

long double logbl(long double x)
{
    if (x != x)
        return x;
    if (x == 0.0L) {
        __c23_fenv_raise(FE_DIVBYZERO);
        return -__builtin_huge_vall();
    }
    if (x == __builtin_huge_vall() || x == -__builtin_huge_vall())
        return __builtin_huge_vall();
    return (long double)ilogbl(x);
}
