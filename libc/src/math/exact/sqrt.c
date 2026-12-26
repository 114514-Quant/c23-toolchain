/* sqrt.c — C23 sqrt (7.12.7.3).  Software implementation, correctly rounded:
 * the mantissa is scaled so the square root has a full mantissa of bits, the
 * integer square root is computed bit by bit, and the remainder decides the
 * final rounding (a square root is never exactly halfway, so no tie rule). */
#include "fenv_internal.h"
#include "fpbits.h"
#include <errno.h>
#include <fenv.h>
#include <math.h>

/* Floor square root of the 128-bit value hi:lo; the remainder N - root^2 is
 * returned through *rhi:*rlo. */
static unsigned long long u128_isqrt(unsigned long long hi, unsigned long long lo,
                                     unsigned long long *rhi,
                                     unsigned long long *rlo)
{
    unsigned long long root = 0;
    unsigned long long rem_hi = 0, rem_lo = 0;
    unsigned long long v_hi, v_lo, t_hi, t_lo, d;
    int i;

    for (i = 63; i >= 0; i--) {
        /* next base-4 digit of N (2 bits at position 2i) */
        if (i >= 32)
            d = (hi >> (2 * i - 64)) & 3ULL;
        else
            d = (lo >> (2 * i)) & 3ULL;
        /* v = 4*rem + d */
        v_hi = (rem_hi << 2) | (rem_lo >> 62);
        v_lo = (rem_lo << 2) | d;
        /* t = 4*root + 1 */
        t_lo = (root << 2) + 1;
        t_hi = root >> 62;
        if (v_hi > t_hi || (v_hi == t_hi && v_lo >= t_lo)) {
            rem_hi = v_hi - t_hi - (v_lo < t_lo ? 1u : 0u);
            rem_lo = v_lo - t_lo;
            root = (root << 1) + 1;
        } else {
            rem_hi = v_hi;
            rem_lo = v_lo;
            root <<= 1;
        }
    }
    *rhi = rem_hi;
    *rlo = rem_lo;
    return root;
}

/* Round value = m * 2^e (m in [2^52, 2^53)) to binary64. */
static double compose_d(unsigned long long m, int e)
{
    unsigned long long F, rem, half;
    union { double f; unsigned long long u; } z;
    int E, sh;

    E = e + 1075;
    if (E >= 2047)
        return __builtin_huge_val();
    if (E >= 1) {
        z.u = (unsigned long long)E << 52 | (m & 0x000FFFFFFFFFFFFFull);
        return z.f;
    }
    /* subnormal or underflow */
    if (1 - E >= 54)
        return 0.0;
    sh = 1 - E;
    F = m >> sh;
    rem = m & ((1ULL << sh) - 1);
    half = 1ULL << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return 0.0;
    if (F >= (1ULL << 52))
        return 0x1p-1022;
    z.u = F;
    return z.f;
}

/* Round value = m * 2^e (m in [2^23, 2^24)) to binary32. */
static float compose_f(unsigned int m, int e)
{
    unsigned int F, rem, half;
    union { float f; unsigned int u; } z;
    int E, sh;

    E = e + 150;
    if (E >= 255)
        return __builtin_huge_valf();
    if (E >= 1) {
        z.u = (unsigned int)E << 23 | (m & 0x007FFFFFu);
        return z.f;
    }
    /* subnormal or underflow */
    if (1 - E >= 25)
        return 0.0f;
    sh = 1 - E;
    F = m >> sh;
    rem = m & ((1u << sh) - 1);
    half = 1u << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return 0.0f;
    if (F >= (1u << 23))
        return 0x1p-126f;
    z.u = F;
    return z.f;
}

/* Round value = m * 2^e (m in [2^63, 2^64)) to x87 80-bit long double. */
static long double compose_l(unsigned long long m, int e)
{
    union { long double f; unsigned short w[8]; } z;
    int E, sh, i;
    unsigned long long F, rem, half;

    for (i = 0; i < 8; i++) z.w[i] = 0;
    E = e + 16446;
    if (E >= 0x7FFF)
        return __builtin_huge_vall();
    if (E >= 1) {
        z.w[0] = (unsigned short)m;
        z.w[1] = (unsigned short)(m >> 16);
        z.w[2] = (unsigned short)(m >> 32);
        z.w[3] = (unsigned short)(m >> 48);
        z.w[4] = (unsigned short)E;
        return z.f;
    }
    /* subnormal: value = m * 2^e = F * 2^-16445 */
    if (1 - E >= 66)
        return 0.0L;
    sh = 1 - E;
    F = m >> sh;
    rem = m & ((1ULL << sh) - 1);
    half = 1ULL << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return 0.0L;
    z.w[0] = (unsigned short)F;
    z.w[1] = (unsigned short)(F >> 16);
    z.w[2] = (unsigned short)(F >> 32);
    z.w[3] = (unsigned short)(F >> 48);
    return z.f;
}

double sqrt(double x)
{
    union { double f; unsigned long long u; } b;
    unsigned long long u, m, n, hi, lo, rhi, rlo;
    int e, j, carry;

    b.f = x;
    u = b.u;
    if ((u & 0x7FF0000000000000ull) == 0x7FF0000000000000ull) {
        if (u & 0x000FFFFFFFFFFFFFull)
            return x + x;                       /* NaN (either sign) */
        if (u >> 63) {
            __c23_fenv_raise(FE_INVALID);
            errno = EDOM;                       /* domain error */
            b.u = 0xFFF8000000000000ull;        /* -inf -> default NaN (sign 1) */
            return b.f;
        }
        return x;                               /* +inf */
    }
    if (u >> 63) {
        if (u == 0x8000000000000000ull)
            return x;                           /* sqrt(-0) = -0 */
        __c23_fenv_raise(FE_INVALID);
        errno = EDOM;                           /* domain error */
        b.u = 0xFFF8000000000000ull;            /* default NaN (sign 1) */
        return b.f;
    }
    if (x == 0.0)
        return x;
    if (u & 0x7FF0000000000000ull) {
        m = (u & 0x000FFFFFFFFFFFFFull) | (1ULL << 52);
        e = (int)((u >> 52) & 0x7FF) - 1075;
    } else {
        m = u & 0x000FFFFFFFFFFFFFull;          /* subnormal */
        e = -1074;
        while (m < (1ULL << 52)) {              /* normalize: m in [2^52,2^53) */
            m <<= 1;
            e--;
        }
    }
    j = (e & 1) ? 53 : 52;
    /* N = m * 2^j fits in 128 bits since m < 2^53 and j <= 55 */
    if (j >= 64) {
        hi = m << (j - 64);
        lo = 0;
    } else {
        hi = m >> (64 - j);
        lo = m << j;
    }
    n = u128_isqrt(hi, lo, &rhi, &rlo);
    if (rhi != 0 || rlo != 0) {                 /* inexact */
        int md = __c23_fenv_getround();

        if (md == 2 || (md == 0 && (rhi != 0 || rlo > n)))
            n++;                                /* toward +inf / to nearest */
        __c23_fenv_raise(FE_INEXACT);
    }
    /* result = n * 2^((e-j)/2), n in [2^53, 2^54] */
    carry = 0;
    if (n == (2ULL << 52)) {
        n >>= 1;
        carry = 1;
    }
    e = (e - j) / 2 + carry;
    return compose_d(n, e);
}

float sqrtf(float x)
{
    union { float f; unsigned int u; } b;
    unsigned int u, m, n;
    unsigned long long N, rhi, rlo;
    int e, j, carry;

    b.f = x;
    u = b.u;
    if (u == 0x80000000u)
        return x;                               /* sqrt(-0) = -0 */
    if ((int)((u >> 23) & 0xFF) == 0xFF) {
        if (u & 0x007FFFFFu)
            return x + x;                       /* NaN */
        if (u >> 31) {
            __c23_fenv_raise(FE_INVALID);
            errno = EDOM;                       /* domain error */
            b.u = 0xFFC00000u;                  /* -inf -> default NaN (sign 1) */
            return b.f;
        }
        return x;                               /* +inf */
    }
    if (u >> 31) {
        __c23_fenv_raise(FE_INVALID);
        errno = EDOM;                           /* domain error */
        b.u = 0xFFC00000u;                      /* default NaN (sign 1) */
        return b.f;
    }
    if (x == 0.0f)
        return x;
    if (u & 0x7F800000u) {
        m = (u & 0x007FFFFFu) | 0x00800000u;
        e = (int)((u >> 23) & 0xFF) - 150;
    } else {
        m = u & 0x007FFFFFu;                    /* subnormal */
        e = -149;
        while (m < (1u << 23)) {                /* normalize: m in [2^23,2^24) */
            m <<= 1;
            e--;
        }
    }
    j = (e & 1) ? 23 : 24;
    N = (unsigned long long)m << j;
    n = u128_isqrt(0, N, &rhi, &rlo);
    if (rhi != 0 || rlo != 0) {                 /* inexact */
        int md = __c23_fenv_getround();

        if (md == 2 || (md == 0 && (rhi != 0 || rlo > n)))
            n++;                                /* toward +inf / to nearest */
        __c23_fenv_raise(FE_INEXACT);
    }
    carry = 0;
    if (n == (1UL << 24)) {
        n >>= 1;
        carry = 1;
    }
    e = (e - j) / 2 + carry;
    return compose_f(n, e);
}

long double sqrtl(long double x)
{
    union { long double f; unsigned short w[8]; } b;
    unsigned long long m, n, hi, lo, rhi, rlo;
    unsigned short se;
    int e, j, i, carry;

    for (i = 0; i < 8; i++) b.w[i] = 0;
    b.f = x;
    se = b.w[4];
    m = (unsigned long long)b.w[0]
      | ((unsigned long long)b.w[1] << 16)
      | ((unsigned long long)b.w[2] << 32)
      | ((unsigned long long)b.w[3] << 48);
    if ((se & 0x7FFF) == 0x7FFF) {
        if ((m & 0x7FFFFFFFFFFFFFFFull) != 0) {  /* NaN (x87 inf has integer bit set) */
            if (!(m >> 63))                     /* signalling NaN */
                __c23_fenv_raise(FE_INVALID);
            return x + x;                       /* NaN */
        }
        if (se & 0x8000) {
            __c23_fenv_raise(FE_INVALID);
            errno = EDOM;                       /* domain error */
            b.w[0] = 0; b.w[1] = 0; b.w[2] = 0;
            b.w[3] = 0xC000; b.w[4] = 0xFFFF;   /* -inf -> default NaN (sign 1) */
            return b.f;
        }
        return x;                               /* +inf */
    }
    if (se & 0x8000) {
        if (m == 0)
            return x;                           /* sqrt(-0) = -0 */
        __c23_fenv_raise(FE_INVALID);
        errno = EDOM;                           /* domain error */
        b.w[0] = 0; b.w[1] = 0; b.w[2] = 0;
        b.w[3] = 0xC000; b.w[4] = 0xFFFF;       /* default NaN (sign 1) */
        return b.f;
    }
    if (m == 0)
        return x;
    e = (se & 0x7FFF);
    if (e == 0) {
        e = -16445;                             /* subnormal */
        while (m < (1ULL << 63)) {              /* normalize: m in [2^63,2^64) */
            m <<= 1;
            e--;
        }
    } else {
        e -= 16446;
    }
    j = (e & 1) ? 63 : 64;
    /* N = m * 2^j < 2^128 */
    if (j >= 64) {
        hi = m;
        lo = 0;
    } else {
        hi = m >> 1;
        lo = m << 63;
    }
    n = u128_isqrt(hi, lo, &rhi, &rlo);
    if (rhi != 0 || rlo != 0) {                 /* inexact */
        int md = __c23_fenv_getround();

        if (md == 2 || (md == 0 && (rhi != 0 || rlo > n)))
            n++;                                /* toward +inf / to nearest */
        __c23_fenv_raise(FE_INEXACT);
    }
    carry = 0;
    if (n == 0) {                           /* rounded up to 2^64 */
        n = 1ULL << 63;
        carry = 1;
    }
    e = (e - j) / 2 + carry;
    return compose_l(n, e);
}
