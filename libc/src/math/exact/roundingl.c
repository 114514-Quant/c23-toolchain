/* roundingl.c — C23 nearest-integer functions for long double (7.12.9).
 * x87 80-bit format: 64-bit integer mantissa, 15-bit exponent.
 */

#include <limits.h>
#include <math.h>
#include <fenv.h>
#include "fpbits.h"
#include "fenv_internal.h"

long double truncl(long double x)
{
    union { long double f; unsigned short w[8]; } b;
    unsigned long long m;
    int e, shift;
    b.f = x;
    m = (unsigned long long)b.w[0]
      | ((unsigned long long)b.w[1] << 16)
      | ((unsigned long long)b.w[2] << 32)
      | ((unsigned long long)b.w[3] << 48);
    e = C23_F80_EXP(b.w[4]);
    if (e < 0x3FFF)                             /* |x| < 1 */
        return (b.w[4] & 0x8000u) ? -0.0L : 0.0L;
    if (e >= 0x3FFF + 63)                       /* integral, inf or NaN */
        return x;
    shift = 0x3FFF + 63 - e;
    m &= ~(((1ULL) << shift) - 1ULL);
    b.w[0] = (unsigned short)m;
    b.w[1] = (unsigned short)(m >> 16);
    b.w[2] = (unsigned short)(m >> 32);
    b.w[3] = (unsigned short)(m >> 48);
    return b.f;
}

long double floorl(long double x)
{
    long double t = truncl(x);
    if (x < 0.0L && x != t)
        return t - 1.0L;
    return t;
}

long double ceill(long double x)
{
    long double t = truncl(x);
    if (x > 0.0L && x != t)
        return t + 1.0L;
    return t;
}

long double roundl(long double x)
{
    long double t = truncl(x);
    long double frac;
    if (x == t)
        return x;
    frac = (x > 0.0L) ? x - t : t - x;
    if (frac >= 0.5L)
        return (x > 0.0L) ? t + 1.0L : t - 1.0L;
    return t;
}

long double roundevenl(long double x)
{
    long double t = truncl(x);
    long double frac;
    if (x == t)
        return x;
    frac = (x > 0.0L) ? x - t : t - x;
    if (frac > 0.5L)
        return (x > 0.0L) ? t + 1.0L : t - 1.0L;
    if (frac < 0.5L)
        return t;
    if (t / 2.0L == truncl(t / 2.0L))
        return t;
    return (x > 0.0L) ? t + 1.0L : t - 1.0L;
}

/* Round to integer in the current rounding direction, without touching the
 * exception flags (shared by rintl and nearbyintl). */
static long double rintl_core(long double x)
{
    switch (__c23_fenv_getround()) {
    case 1: return floorl(x);
    case 2: return ceill(x);
    case 3: return truncl(x);
    }
    return roundevenl(x);
}

long double rintl(long double x)
{
    long double r = rintl_core(x);
    /* C23 7.12.14.6: rint raises the inexact exception when the result
     * differs from the argument (nearbyint does not). */
    if (r != x && !isnan(x))
        __c23_fenv_raise(FE_INEXACT);
    return r;
}

long double nearbyintl(long double x)
{
    return rintl_core(x);
}

long lrintl(long double x)
{
    return (long)rintl(x);
}

long long llrintl(long double x)
{
    return (long long)rintl(x);
}

long lroundl(long double x)
{
    return (long)roundl(x);
}

long long llroundl(long double x)
{
    return (long long)roundl(x);
}
