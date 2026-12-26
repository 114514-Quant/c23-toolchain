/* roundingf.c — C23 nearest-integer functions for float (7.12.9). */
#include <limits.h>
#include <math.h>
#include <fenv.h>
#include "fpbits.h"
#include "fenv_internal.h"

float truncf(float x)
{
    union { float f; unsigned int u; } b;
    unsigned int u;
    int e, shift;
    b.f = x;
    u = b.u;
    e = C23_FLT_EXP(u);
    if (e < 0x7F)
        return (u >> 31) ? -0.0f : 0.0f;
    if (e >= 0x7F + 23)
        return x;
    shift = 0x7F + 23 - e;
    u &= ~((1u << shift) - 1u);
    b.u = u;
    return b.f;
}

float floorf(float x)
{
    float t = truncf(x);
    if (x < 0.0f && x != t)
        return t - 1.0f;
    return t;
}

float ceilf(float x)
{
    float t = truncf(x);
    if (x > 0.0f && x != t)
        return t + 1.0f;
    return t;
}

float roundf(float x)
{
    float t = truncf(x);
    float frac;
    if (x == t)
        return x;
    frac = (x > 0.0f) ? x - t : t - x;
    if (frac >= 0.5f)
        return (x > 0.0f) ? t + 1.0f : t - 1.0f;
    return t;
}

float roundevenf(float x)
{
    float t = truncf(x);
    float frac;
    if (x == t)
        return x;
    frac = (x > 0.0f) ? x - t : t - x;
    if (frac > 0.5f)
        return (x > 0.0f) ? t + 1.0f : t - 1.0f;
    if (frac < 0.5f)
        return t;
    if (t / 2.0f == truncf(t / 2.0f))
        return t;
    return (x > 0.0f) ? t + 1.0f : t - 1.0f;
}

/* Round to integer in the current rounding direction, without touching the
 * exception flags (shared by rintf and nearbyintf). */
static float rintf_core(float x)
{
    switch (__c23_fenv_getround()) {
    case 1: return floorf(x);
    case 2: return ceilf(x);
    case 3: return truncf(x);
    default: break;
    }
    return roundevenf(x);
}

float rintf(float x)
{
    float r = rintf_core(x);
    /* C23 7.12.14.6: rint raises the inexact exception when the result
     * differs from the argument (nearbyint does not). */
    if (r != x && !isnan(x))
        __c23_fenv_raise(FE_INEXACT);
    return r;
}

float nearbyintf(float x)
{
    return rintf_core(x);
}

long lrintf(float x)
{
    return (long)rintf(x);
}

long long llrintf(float x)
{
    return (long long)rintf(x);
}

long lroundf(float x)
{
    return (long)roundf(x);
}

long long llroundf(float x)
{
    return (long long)roundf(x);
}
