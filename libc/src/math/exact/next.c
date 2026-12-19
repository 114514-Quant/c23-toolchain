/* next.c — C23 nextafter/nexttoward (7.12.11.3-4) and nextup/nextdown
 * (7.12.11.10-11).  All widths move one representable step at the bit level. */
#include "fpbits.h"
#include <math.h>

/* ---- double -------------------------------------------------------------- */

static double nextafter_d(double x, double y)
{
    union c23_f64bits bx;
    unsigned long long u;
    bx.f = x;
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return y;
    if (x == 0.0)                       /* covers +0.0 and -0.0 */
        return (y > 0) ? 0x1p-1074 : -0x1p-1074;
    u = bx.u;
    if ((x > 0) == (y > x))
        u++;
    else
        u--;
    bx.u = u;
    return bx.f;
}

double nextafter(double x, double y) { return nextafter_d(x, y); }

double nexttoward(double x, long double y)
{
    if (x != x || y != y)
        return x + y;
    if ((long double)x == y)
        return (double)y;
    return nextafter_d(x, y > x ? __builtin_huge_val() : -__builtin_huge_val());
}

double nextup(double x) { return nextafter_d(x, __builtin_huge_val()); }
double nextdown(double x) { return nextafter_d(x, -__builtin_huge_val()); }

/* ---- float --------------------------------------------------------------- */

static float nextafter_f(float x, float y)
{
    union c23_f32bits bx;
    unsigned int u;
    bx.f = x;
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return y;
    if (x == 0.0f)
        return (y > 0) ? 0x1p-149f : -0x1p-149f;
    u = bx.u;
    if ((x > 0) == (y > x))
        u++;
    else
        u--;
    bx.u = u;
    return bx.f;
}

float nextafterf(float x, float y) { return nextafter_f(x, y); }

float nexttowardf(float x, long double y)
{
    if (x != x || y != y)
        return x + y;
    if ((long double)x == y)
        return (float)y;
    return nextafter_f(x, y > x ? __builtin_inff() : -__builtin_inff());
}

float nextupf(float x) { return nextafter_f(x, __builtin_inff()); }
float nextdownf(float x) { return nextafter_f(x, -__builtin_inff()); }

/* ---- long double ---------------------------------------------------------- */

static long double nextafter_l(long double x, long double y)
{
    union c23_f80bits bx;
    unsigned long long m;
    unsigned short mag;
    bx.f = x;
    if (x != x || y != y)
        return x + y;
    if (x == 0.0L)
        return (y > 0) ? 0x1p-16445L : -0x1p-16445L;
    if (x == y)
        return y;
    /* order by (exponent, mantissa) magnitude; x87 subnormals have se == 0 */
    m = (unsigned long long)bx.w[0]
      | ((unsigned long long)bx.w[1] << 16)
      | ((unsigned long long)bx.w[2] << 32)
      | ((unsigned long long)bx.w[3] << 48);
    mag = bx.w[4] & 0x7FFF;
    if ((x > 0) == (y > x)) {
        if (m == 0xFFFFFFFFFFFFFFFFull) { m = 0; mag++; }
        else m++;
    } else {
        if (m == 0) { m = 0xFFFFFFFFFFFFFFFFull; mag--; }
        else m--;
    }
    bx.w[0] = (unsigned short)m;
    bx.w[1] = (unsigned short)(m >> 16);
    bx.w[2] = (unsigned short)(m >> 32);
    bx.w[3] = (unsigned short)(m >> 48);
    bx.w[4] = mag | (unsigned short)(bx.w[4] & 0x8000);
    return bx.f;
}

long double nextafterl(long double x, long double y) { return nextafter_l(x, y); }

long double nexttowardl(long double x, long double y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return y;
    return nextafter_l(x, y > x ? __builtin_huge_vall() : -__builtin_huge_vall());
}

double nexttoward(double x, long double y);

long double nextupl(long double x) { return nextafter_l(x, __builtin_huge_vall()); }
long double nextdownl(long double x) { return nextafter_l(x, -__builtin_huge_vall()); }
