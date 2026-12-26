/* frexp.c — C23 frexp (7.12.6.1): x = m * 2^*exp with m in [0.5, 1). */
#include <math.h>
#include "fpbits.h"

double frexp(double x, int *exp)
{
    union { double f; unsigned long long u; } b;
    unsigned long long m;
    int e, k;
    b.f = x;
    *exp = 0;
    if ((b.u & 0x7FF0000000000000ull) == 0x7FF0000000000000ull)
        return x;                               /* inf, NaN */
    if (x == 0.0)
        return x;                               /* +-0 */
    e = C23_DBL_EXP(b.u);
    m = C23_DBL_MANT(b.u);
    if (e == 0) {                               /* subnormal: normalize */
        k = 0;
        while ((m & (1ULL << 52)) == 0ULL) {
            m <<= 1;
            k += 1;
        }
        *exp = 1 - 1022 - k;
    } else {
        *exp = e - 1022;
    }
    b.u = (b.u & 0x8000000000000000ull) | (1022ull << 52)
        | (m & 0x000FFFFFFFFFFFFFull);
    return b.f;
}

float frexpf(float x, int *exp)
{
    union { float f; unsigned int u; } b;
    unsigned int m;
    int e, k;
    b.f = x;
    *exp = 0;
    if ((b.u & 0x7F800000u) == 0x7F800000u)
        return x;
    if (x == 0.0f)
        return x;                               /* +-0 */
    e = (int)((b.u >> 23) & 0xFF);
    m = b.u & 0x007FFFFFu;
    if (e == 0) {                               /* subnormal: normalize */
        k = 0;
        while ((m & (1u << 23)) == 0u) {
            m <<= 1;
            k += 1;
        }
        *exp = -125 - k;
    } else {
        *exp = e - 126;
    }
    b.u = (b.u & 0x80000000u) | (126u << 23) | (m & 0x007FFFFFu);
    return b.f;
}

long double frexpl(long double x, int *exp)
{
    union { long double f; unsigned short w[8]; } b;
    unsigned long long m;
    unsigned short se;
    int e, k;
    b.f = x;
    se = b.w[4];
    *exp = 0;
    if ((se & 0x7FFF) == 0x7FFF)
        return x;
    if (x == 0.0L)
        return x;
    m = (unsigned long long)b.w[0]
      | ((unsigned long long)b.w[1] << 16)
      | ((unsigned long long)b.w[2] << 32)
      | ((unsigned long long)b.w[3] << 48);
    e = (se & 0x7FFF);
    if (e == 0) {
        k = 0;
        while ((m & (1ULL << 63)) == 0ULL) {
            m <<= 1;
            k += 1;
        }
        *exp = 1 - 16382 - k;
    } else {
        *exp = e - 16382;
    }
    se = (unsigned short)((se & 0x8000u) | 0x3FFEu);
    b.w[0] = (unsigned short)m;
    b.w[1] = (unsigned short)(m >> 16);
    b.w[2] = (unsigned short)(m >> 16 >> 16);
    b.w[3] = (unsigned short)(m >> 48);
    b.w[4] = se;
    b.w[5] = b.w[6] = b.w[7] = 0;
    return b.f;
}
