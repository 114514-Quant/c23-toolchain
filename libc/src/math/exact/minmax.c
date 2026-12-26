/* minmax.c — C23 fdim (7.12.8.1), fmax/fmin (7.12.12.2-3) and the C23
 * fmaximum/fminimum families (7.12.12.4-7). */
#include <math.h>

/* ---- fdim ---------------------------------------------------------------- */

double fdim(double x, double y)
{
    if (x != x || y != y)
        return x + y;
    return x > y ? x - y : 0.0;
}

float fdimf(float x, float y)
{
    if (x != x || y != y)
        return x + y;
    return x > y ? x - y : 0.0f;
}

long double fdiml(long double x, long double y)
{
    if (x != x || y != y)
        return x + y;
    return x > y ? x - y : 0.0L;
}

/* ---- fmax / fmin (NaN-ignoring; sign-sensitive on zeros) ------------------
 * C23 7.12.12.2-3 / F.10.9.2: when both arguments are zeros, fmax returns
 * +0 and fmin returns -0 (a negative zero compares less than a positive
 * zero), matching glibc. */

double fmax(double x, double y)
{
    if (x != x)
        return y;
    if (y != y)
        return x;
    if (x == 0.0 && y == 0.0)
        return signbit(x) ? y : x;
    return x < y ? y : x;
}

float fmaxf(float x, float y)
{
    if (x != x)
        return y;
    if (y != y)
        return x;
    if (x == 0.0f && y == 0.0f)
        return signbit(x) ? y : x;
    return x < y ? y : x;
}

long double fmaxl(long double x, long double y)
{
    if (x != x)
        return y;
    if (y != y)
        return x;
    if (x == 0.0L && y == 0.0L)
        return signbit(x) ? y : x;
    return x < y ? y : x;
}

double fmin(double x, double y)
{
    if (x != x)
        return y;
    if (y != y)
        return x;
    if (x == 0.0 && y == 0.0)
        return signbit(x) ? x : y;
    return x > y ? y : x;
}

float fminf(float x, float y)
{
    if (x != x)
        return y;
    if (y != y)
        return x;
    if (x == 0.0f && y == 0.0f)
        return signbit(x) ? x : y;
    return x > y ? y : x;
}

long double fminl(long double x, long double y)
{
    if (x != x)
        return y;
    if (y != y)
        return x;
    if (x == 0.0L && y == 0.0L)
        return signbit(x) ? x : y;
    return x > y ? y : x;
}

/* ---- fmaximum / fminimum (NaN-propagating) -------------------------------- */

double fmaximum(double x, double y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return (x == 0.0 && signbit(x)) ? y : x;
    return x > y ? x : y;
}

float fmaximumf(float x, float y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return (x == 0.0 && signbit(x)) ? y : x;
    return x > y ? x : y;
}

long double fmaximuml(long double x, long double y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return (x == 0.0 && signbit(x)) ? y : x;
    return x > y ? x : y;
}

double fminimum(double x, double y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return (x == 0.0 && !signbit(x)) ? y : x;
    return x < y ? x : y;
}

float fminimumf(float x, float y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return (x == 0.0 && !signbit(x)) ? y : x;
    return x < y ? x : y;
}

long double fminimuml(long double x, long double y)
{
    if (x != x || y != y)
        return x + y;
    if (x == y)
        return (x == 0.0 && !signbit(x)) ? y : x;
    return x < y ? x : y;
}

/* ---- fmaximum_num / fminimum_num (NaN-ignoring) --------------------------- */

double fmaximum_num(double x, double y)
{
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return x > y ? x : y;
}

float fmaximum_numf(float x, float y)
{
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return x > y ? x : y;
}

long double fmaximum_numl(long double x, long double y)
{
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return x > y ? x : y;
}

double fminimum_num(double x, double y)
{
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return x < y ? x : y;
}

float fminimum_numf(float x, float y)
{
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return x < y ? x : y;
}

long double fminimum_numl(long double x, long double y)
{
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return x < y ? x : y;
}

/* ---- _mag variants (compare magnitudes) ----------------------------------- */

double fmaximum_mag(double x, double y)
{
    double ax, ay;
    if (x != x || y != y)
        return x + y;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax > ay ? x : (ax < ay ? y : x);
}

float fmaximum_magf(float x, float y)
{
    float ax, ay;
    if (x != x || y != y)
        return x + y;
    ax = fabsf(x);
    ay = fabsf(y);
    return ax > ay ? x : (ax < ay ? y : x);
}

long double fmaximum_magl(long double x, long double y)
{
    long double ax, ay;
    if (x != x || y != y)
        return x + y;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax > ay ? x : (ax < ay ? y : x);
}

double fminimum_mag(double x, double y)
{
    double ax, ay;
    if (x != x || y != y)
        return x + y;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax < ay ? x : (ax > ay ? y : x);
}

float fminimum_magf(float x, float y)
{
    float ax, ay;
    if (x != x || y != y)
        return x + y;
    ax = fabsf(x);
    ay = fabsf(y);
    return ax < ay ? x : (ax > ay ? y : x);
}

long double fminimum_magl(long double x, long double y)
{
    long double ax, ay;
    if (x != x)
        return x + y;
    if (y != y)
        return x + y;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax < ay ? x : (ax > ay ? y : x);
}

/* ---- _mag_num variants (magnitudes, NaN-ignoring) -------------------------- */

double fmaximum_mag_num(double x, double y)
{
    double ax, ay;
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax > ay ? x : (ax < ay ? y : x);
}

float fmaximum_mag_numf(float x, float y)
{
    float ax, ay;
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    ax = fabsf(x);
    ay = fabsf(y);
    return ax > ay ? x : (ax < ay ? y : x);
}

long double fmaximum_mag_numl(long double x, long double y)
{
    long double ax, ay;
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax > ay ? x : (ax < ay ? y : x);
}

double fminimum_mag_num(double x, double y)
{
    double ax, ay;
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax < ay ? x : (ax > ay ? y : x);
}

float fminimum_mag_numf(float x, float y)
{
    float ax, ay;
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    return fabsf(x) < fabsf(y) ? x : (fabsf(x) > fabsf(y) ? y : x);
}

long double fminimum_mag_numl(long double x, long double y)
{
    long double ax, ay;
    if (x != x && y != y)
        return x + y;
    if (x != x)
        return y;
    if (y != y)
        return x;
    ax = fabsl(x);
    ay = fabsl(y);
    return ax < ay ? x : (ax > ay ? y : x);
}
