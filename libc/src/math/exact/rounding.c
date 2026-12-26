/* rounding.c — C23 nearest-integer functions for double (7.12.9):
 * trunc, floor, ceil, round, roundeven, rint, nearbyint, lrint, llrint,
 * lround, llround.
 */
#include <limits.h>
#include <math.h>
#include <fenv.h>
#include "fpbits.h"
#include "fenv_internal.h"

double trunc(double x)
{
    union { double f; unsigned long long u; } b;
    unsigned long long u;
    int e, shift;
    b.f = x;
    u = b.u;
    e = C23_DBL_EXP(u);
    if (e < 0x3FF)                              /* |x| < 1 (incl. subnormals) */
        return (u >> 63) ? -0.0 : 0.0;
    if (e >= 0x3FF + 52)                        /* integral, inf or NaN */
        return x;
    shift = 0x3FF + 52 - e;
    u &= ~(((1ULL) << shift) - 1ULL);
    b.u = u;
    return b.f;
}

double floor(double x)
{
    double t = trunc(x);
    if (x < 0.0 && x != t)
        return t - 1.0;
    return t;
}

double ceil(double x)
{
    double t = trunc(x);
    if (x > 0.0 && x != t)
        return t + 1.0;
    return t;
}

double round(double x)
{
    double t = trunc(x);
    double frac;
    if (x == t)
        return x;                               /* integral, inf, NaN, +-0 */
    frac = (x > 0.0) ? x - t : t - x;           /* exact */
    if (frac >= 0.5)
        return (x > 0.0) ? t + 1.0 : t - 1.0;
    return t;
}

double roundeven(double x)
{
    double t = trunc(x);
    double frac;
    if (x == t)
        return x;
    frac = (x > 0.0) ? x - t : t - x;
    if (frac > 0.5)
        return (x > 0.0) ? t + 1.0 : t - 1.0;
    if (frac < 0.5)
        return t;
    /* exact half: choose the even neighbour */
    if (t / 2.0 == trunc(t / 2.0))
        return t;                               /* t even */
    return (x > 0.0) ? t + 1.0 : t - 1.0;
}

/* Round to integer in the current rounding direction, without touching the
 * exception flags (shared by rint and nearbyint). */
static double rint_core(double x)
{
    switch (__c23_fenv_getround()) {
    case 1: return floor(x);                    /* FE_DOWNWARD */
    case 2: return ceil(x);                     /* FE_UPWARD */
    case 3: return trunc(x);                    /* FE_TOWARDZERO */
    default: break;
    }
    return roundeven(x);                        /* FE_TONEAREST */
}

double rint(double x)
{
    double r = rint_core(x);
    /* C23 7.12.14.6: rint raises the inexact exception when the result
     * differs from the argument (nearbyint does not). */
    if (r != x && !isnan(x))
        __c23_fenv_raise(FE_INEXACT);
    return r;
}

double nearbyint(double x)
{
    return rint_core(x);
}

long lrint(double x)
{
    return (long)rint(x);
}

long long llrint(double x)
{
    return (long long)rint(x);
}

long lround(double x)
{
    return (long)round(x);
}

long long llround(double x)
{
    return (long long)round(x);
}
