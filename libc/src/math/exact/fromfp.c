/* fromfp.c — C23 fromfp / ufromfp / fromfpx / ufromfpx (7.12.9.8).
 *
 * x is rounded to an integer in the direction given by `round` (one of the
 * FP_INT_* values from <math.h>); the result must be representable in
 * `width` bits (signed: [-2^(w-1), 2^(w-1)-1], unsigned: [0, 2^w-1]) or the
 * functions return zero.  The *fpx variants additionally raise FE_INVALID
 * when the value is not representable and FE_INEXACT when x was not an
 * integer. */
#include "fenv_internal.h"
#include <fenv.h>
#include <math.h>

static long double fromfp_core(long double x, int round, unsigned int width,
                               int uns, int px)
{
    long double t, f, r;
    int neg;

    if (width == 0 || width > 64)
        goto invalid;
    if (x != x)
        goto invalid;                           /* NaN */
    if (round < 0 || round > 4)
        goto invalid;
    neg = (x < 0);
    t = truncl(x);
    f = x - t;                                  /* [-1, 1], same sign as x */
    switch (round) {
    case 0:                                     /* upward */
        r = (f > 0) ? t + 1.0L : t;
        break;
    case 1:                                     /* downward */
        r = (f < 0) ? t - 1.0L : t;
        break;
    case 2:                                     /* toward zero */
        r = t;
        break;
    case 3:                                     /* nearest, ties to even */
        if (fabsl(f) > 0.5L)
            r = neg ? t - 1.0L : t + 1.0L;
        else if (fabsl(f) < 0.5L)
            r = t;
        else
            r = (fmodl(fabsl(t), 2.0L) == 0.0L) ? t
                                                : (neg ? t - 1.0L : t + 1.0L);
        break;
    default:                                    /* 4: nearest from zero */
        if (fabsl(f) >= 0.5L)
            r = neg ? t - 1.0L : t + 1.0L;
        else
            r = t;
        break;
    }
    (void)0;
    if (uns) {
        if (r < 0.0L || r > (width == 64 ? 18446744073709551615.0L
                                         : (ldexpl(1.0L, (int)width) - 1.0L)))
            goto invalid;
    } else {
        long double hi = ldexpl(1.0L, (int)(width - 1));
        if (r < -hi || r > hi - 1.0L)
            goto invalid;
    }
    if (px && f != 0.0L)
        __c23_fenv_raise(FE_INEXACT);
    return uns ? (long double)(unsigned long long)r
               : (long double)(long long)r;
invalid:
    if (px)
        __c23_fenv_raise(FE_INVALID);
    return 0.0L;
}

double fromfp(double x, int round, unsigned int width)
{
    return (double)fromfp_core((long double)x, round, width, 0, 0);
}

double ufromfp(double x, int round, unsigned int width)
{
    return (double)fromfp_core((long double)x, round, width, 1, 0);
}

double fromfpx(double x, int round, unsigned int width)
{
    return (double)fromfp_core((long double)x, round, width, 0, 1);
}

double ufromfpx(double x, int round, unsigned int width)
{
    return (double)fromfp_core((long double)x, round, width, 1, 1);
}

float fromfpf(float x, int round, unsigned int width)
{
    return (float)fromfp_core((long double)x, round, width, 0, 0);
}

float ufromfpf(float x, int round, unsigned int width)
{
    return (float)fromfp_core((long double)x, round, width, 1, 0);
}

float fromfpxf(float x, int round, unsigned int width)
{
    return (float)fromfp_core((long double)x, round, width, 0, 1);
}

float ufromfpxf(float x, int round, unsigned int width)
{
    return (float)fromfp_core((long double)x, round, width, 1, 1);
}

long double fromfpl(long double x, int round, unsigned int width)
{
    return fromfp_core(x, round, width, 0, 0);
}

long double ufromfpl(long double x, int round, unsigned int width)
{
    return fromfp_core(x, round, width, 1, 0);
}

long double fromfpxl(long double x, int round, unsigned int width)
{
    return fromfp_core(x, round, width, 0, 1);
}

long double ufromfpxl(long double x, int round, unsigned int width)
{
    return fromfp_core(x, round, width, 1, 1);
}
