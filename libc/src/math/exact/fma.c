/* fma.c — C23 fused multiply-add (7.12.14.1): fma, fmaf, fmal.
 *
 * The product of the two significands is formed exactly in 64-bit halves
 * (<= 128 bits), the addend is aligned against it with sticky bits, and a
 * single rounding to the target precision follows — no double rounding, for
 * normal and subnormal results alike.  The rounding honours the current
 * rounding direction (FE_TONEAREST / FE_UPWARD / FE_DOWNWARD /
 * FE_TOWARDZERO), and the IEC 60559 exceptions (invalid on inf*0 and
 * inf-inf, overflow, underflow, inexact) are raised as required of a
 * correctly rounded fused operation. */
#include "fpbits.h"
#include "fenv_internal.h"
#include <errno.h>
#include <fenv.h>
#include <math.h>

/* rounding directions, as returned by __c23_fenv_getround() */
#define FMA_RN 0                /* to nearest, ties to even */
#define FMA_RD 1                /* toward -inf */
#define FMA_RU 2                /* toward +inf */
#define FMA_RZ 3                /* toward 0 */

/* ---- 64 x 64 -> 128 bit product ---- */

static void u64_mul(unsigned long long a, unsigned long long b,
                    unsigned long long *hi, unsigned long long *lo)
{
    unsigned int a0 = (unsigned int)a, a1 = (unsigned int)(a >> 32);
    unsigned int b0 = (unsigned int)b, b1 = (unsigned int)(b >> 32);
    unsigned long long p00 = (unsigned long long)a0 * b0;
    unsigned long long p01 = (unsigned long long)a0 * b1;
    unsigned long long p10 = (unsigned long long)a1 * b0;
    unsigned long long p11 = (unsigned long long)a1 * b1;
    unsigned long long mid = (p00 >> 32) + (p01 & 0xFFFFFFFFULL)
                           + (p10 & 0xFFFFFFFFULL);

    *lo = (p00 & 0xFFFFFFFFULL) | (mid << 32);
    *hi = (p01 >> 32) + (p10 >> 32) + (mid >> 32) + p11;
}

/* ---- 256-bit fixed-point frame ----
 *
 * Both operands are aligned into a 256-bit frame with the larger-exponent
 * term at bits [128, 256).  The frame is exact whenever the exponent gap is
 * at most 128 — which covers every case in which the terms can cancel — so
 * the only inexactness is a provably negligible sticky bit. */

typedef struct { unsigned long long v[4]; } u256;

/* index of the highest set bit, -1 if a is zero */
static int u256_top(const u256 *a)
{
    int w, b;

    for (w = 3; w >= 0; w--)
        if (a->v[w])
            for (b = 63; b >= 0; b--)
                if ((a->v[w] >> b) & 1)
                    return (w << 6) + b;
    return -1;
}

static void u256_add(u256 *a, const u256 *b)
{
    unsigned int c = 0;
    int i;

    for (i = 0; i < 4; i++) {
        unsigned long long s = a->v[i] + b->v[i] + c;

        c = (s < a->v[i]) || (s == a->v[i] && c);
        a->v[i] = s;
    }
}

/* a -= b; only called with a >= b */
static void u256_sub(u256 *a, const u256 *b)
{
    unsigned int c = 0;
    int i;

    for (i = 0; i < 4; i++) {
        unsigned long long s = a->v[i] - b->v[i] - c;

        c = (b->v[i] > a->v[i]) || (b->v[i] == a->v[i] && c);
        a->v[i] = s;
    }
}

static int u256_cmp(const u256 *a, const u256 *b)
{
    int i;

    for (i = 3; i >= 0; i--)
        if (a->v[i] != b->v[i])
            return a->v[i] < b->v[i] ? -1 : 1;
    return 0;
}

/* a-- ; only called with a > 0 */
static void u256_dec(u256 *a)
{
    int i;

    for (i = 0; i < 4; i++)
        if (a->v[i]-- != 0)
            break;
}

/* r |= x << s, 0 <= s <= 128 */
static void u256_place64(u256 *r, unsigned long long x, int s)
{
    int word = s >> 6, bit = s & 63;

    if (bit == 0)
        r->v[word] |= x;
    else {
        r->v[word] |= x << bit;
        r->v[word + 1] |= (unsigned long long)x >> (64 - bit);
    }
}

/* r |= (hi:lo) << s, 0 <= s <= 127 */
static void u256_place128(u256 *r, unsigned long long hi,
                          unsigned long long lo, int s)
{
    int word = s >> 6, bit = s & 63;

    r->v[word] |= lo << bit;
    if (bit == 0) {
        r->v[word + 1] |= hi;
    } else {
        r->v[word + 1] |= (unsigned long long)(lo >> (64 - bit)) | (hi << bit);
        r->v[word + 2] |= (unsigned long long)hi >> (64 - bit);
    }
}

/* r |= x << s; a negative s drops the bits below bit 0 into *sticky */
static void u256_place64_s(u256 *r, unsigned long long x, int s, int *sticky)
{
    if (s >= 0) {
        u256_place64(r, x, s);
        return;
    }
    s = -s;
    if (s >= 64) {
        if (x)
            *sticky = 1;
        return;
    }
    if (x & ((1ULL << s) - 1))
        *sticky = 1;
    r->v[0] |= x >> s;
}

/* r |= hi:lo << s; a negative s drops the low bits into *sticky */
static void u256_place128_s(u256 *r, unsigned long long hi,
                            unsigned long long lo, int s, int *sticky)
{
    int sh;

    if (s >= 0) {
        u256_place64(r, lo, s);
        u256_place64(r, hi, s + 64);
        return;
    }
    sh = -s;
    if (sh < 64) {
        if (lo & ((1ULL << sh) - 1))
            *sticky = 1;
        r->v[0] |= (lo >> sh) | ((unsigned long long)hi << (64 - sh));
        r->v[1] |= (unsigned long long)hi >> sh;
    } else if (sh < 128) {
        if (lo != 0 || (hi & ((1ULL << (sh - 64)) - 1)) != 0)
            *sticky = 1;
        r->v[0] |= (unsigned long long)hi >> (sh - 64);
    } else {
        if (lo != 0 || hi != 0)
            *sticky = 1;
    }
}

/* a >>= s, collecting sticky bits */
static void u256_shr(u256 *a, int s, int *sticky)
{
    int word = s >> 6, bit = s & 63, i;

    if (s <= 0)
        return;
    if (s >= 256) {
        if (a->v[0] | a->v[1] | a->v[2] | a->v[3])
            *sticky = 1;
        a->v[0] = a->v[1] = a->v[2] = a->v[3] = 0;
        return;
    }
    for (i = 0; i < word; i++)
        if (a->v[i]) {
            *sticky = 1;
            break;
        }
    if (bit == 0) {
        for (i = 0; i + word < 4; i++)
            a->v[i] = a->v[i + word];
        for (; i < 4; i++)
            a->v[i] = 0;
    } else {
        if (a->v[word] & ((1ULL << bit) - 1))
            *sticky = 1;
        for (i = 0; i + word < 3; i++)
            a->v[i] = (a->v[i + word] >> bit)
                    | (a->v[i + word + 1] << (64 - bit));
        a->v[i] = a->v[3] >> bit;
        for (i++; i < 4; i++)
            a->v[i] = 0;
    }
}

/* bit i of a (0 for i outside [0,256)) */
static int u256_bit(const u256 *a, int i)
{
    if (i < 0 || i > 255)
        return 0;
    return (int)((a->v[i >> 6] >> (i & 63)) & 1);
}

/* any bit below i set? */
static int u256_low(const u256 *a, int i)
{
    int w;

    if (i <= 0)
        return 0;
    for (w = 0; w < 4 && w * 64 < i; w++) {
        unsigned long long m = (i - w * 64 >= 64) ? ~(unsigned long long)0
                                                  : ((1ULL << (i - w * 64)) - 1);
        if (a->v[w] & m)
            return 1;
    }
    return 0;
}

/* a >> sh, truncated to 64 bits (sh may exceed the width) */
static unsigned long long u256_shr64(const u256 *a, int sh)
{
    int word = sh >> 6, bit = sh & 63;
    unsigned long long r;

    if (sh >= 256)
        return 0;
    if (bit == 0)
        return a->v[word];
    r = a->v[word] >> bit;
    if (word + 1 < 4)
        r |= a->v[word + 1] << (64 - bit);
    return r;
}

/* ---- rounding to the target precision in the current direction ---- */

enum { FR_ZERO, FR_SUB, FR_NORM, FR_OVF };

typedef struct {
    int cls;                    /* FR_* */
    int k;                      /* FR_NORM: value = mant * 2^k */
    unsigned long long mant;    /* FR_NORM: nb bits, top set; FR_SUB: < 2^(nb-1) */
    int exc;                    /* exceptions to raise */
} fma_r;

/* Round the finite exact value sign * (W + frac) * 2^E — W a nonzero
 * 256-bit integer, frac in [0,1) nonzero iff sticky — to nb significant
 * bits in the current rounding direction.  Normal and subnormal results
 * are rounded in one step from the exact value (no double rounding), and
 * the exceptions to raise are returned in exc. */
static fma_r fma_round(u256 W, int E, int sticky, int sign, int nb,
                       int bias, int emax)
{
    fma_r r;
    int mode = __c23_fenv_getround();
    int t = u256_top(&W);
    int emin = 1 - bias;

    r.cls = FR_NORM;
    r.k = 0;
    r.mant = 0;
    r.exc = 0;
    if (t < 0 && !sticky) {             /* exact zero (defensive) */
        r.cls = FR_ZERO;
        return r;
    }

    if (t >= emin - E) {
        /* normal range: one rounding to nb significant bits */
        int s, guard, inc, inex;
        unsigned long long m;

        if (t + 1 > nb) {
            s = t + 1 - nb;
            u256_shr(&W, s - 1, &sticky);
            guard = (int)(W.v[0] & 1);
            m = W.v[0] >> 1;
            if (nb == 64)
                m |= (unsigned long long)(W.v[1] & 1ULL) << 63;
        } else {
            s = nb - 1 - t;             /* sticky is zero on this path */
            guard = 0;
            m = W.v[0] << s;
        }
        inex = 0;
        if (guard || sticky)
            inex = 1;
        switch (mode) {
        case FMA_RD:
            inc = sign == 1 && inex;
            break;
        case FMA_RU:
            inc = sign == 0 && inex;
            break;
        case FMA_RZ:
            inc = 0;
            break;
        default:                        /* RN, ties to even */
            inc = guard && (sticky || (m & 1));
            break;
        }
        if (inc) {
            if (m == ~(unsigned long long)0) {
                /* carry out of an nb == 64 mantissa (1ULL << 64 is UB) */
                m = 1ULL << (nb - 1);
                s++;
            } else {
                m++;
                if (m == 1ULL << nb) {
                    m >>= 1;
                    s++;
                }
            }
        }
        r.mant = m;
        r.k = E + s;
        if (inex)
            r.exc |= FE_INEXACT;
        if (r.k + (nb - 1) + bias >= emax) {
            r.exc |= FE_OVERFLOW | FE_INEXACT;
            if (mode == FMA_RN || (mode == FMA_RU && sign == 0)
                || (mode == FMA_RD && sign == 1)) {
                r.cls = FR_OVF;
            } else {                    /* clamp to the largest finite */
                r.cls = FR_NORM;
                r.mant = (nb == 64) ? ~(unsigned long long)0
                                    : ((1ULL << nb) - 1);
                r.k = emax - nb - bias;
            }
        }
        return r;
    }

    /* subnormal range: the frame LSB is always finer than the subnormal
     * grid step 2^(emin-nb+1), so this is still a single rounding */
    {
        int sh = emin - (nb - 1) - E;   /* > 0 on this path */
        int guard = u256_bit(&W, sh - 1);
        int lower = u256_low(&W, sh - 1);
        int any = guard || lower || sticky;
        int gt = guard && (lower || sticky);
        int tie = guard && !lower && !sticky;
        int inc;
        unsigned long long q = u256_shr64(&W, sh);

        switch (mode) {
        case FMA_RD:
            inc = sign == 1 && any;
            break;
        case FMA_RU:
            inc = sign == 0 && any;
            break;
        case FMA_RZ:
            inc = 0;
            break;
        default:
            inc = gt || (tie && (q & 1));
            break;
        }
        q += inc;
        if (any)
            r.exc |= FE_INEXACT;
        if (q == 0) {                   /* nonzero value rounded to zero */
            r.cls = FR_ZERO;
            r.exc |= FE_UNDERFLOW;
            return r;
        }
        if (q >= 1ULL << (nb - 1)) {    /* rounded up to the min normal */
            r.mant = q;                 /* == 2^(nb-1) */
            r.k = emin - (nb - 1);
            return r;
        }
        r.cls = FR_SUB;
        r.mant = q;
        if (any)
            r.exc |= FE_UNDERFLOW;
        return r;
    }
}

/* IEC 60559 sign of an exact zero merging two operand signs (6.3): like
 * signs keep their sign, unlike signs give +0 — except -0 in
 * roundTowardNegative. */
static int fma_zero_sign(int s1, int s2)
{
    if (s1 == s2)
        return s1;
    return __c23_fenv_getround() == FMA_RD;
}

/* ---- double ---- */

/* value = m * 2^e, any m > 0; returns 2 for zero, 0 for inf/NaN */
static int decomp_d(double x, unsigned long long *m, int *e, int *s)
{
    union c23_f64bits z;

    z.f = x;
    *s = (int)(z.u >> 63);
    if ((z.u & 0x7FFFFFFFFFFFFFFFULL) == 0) {
        *m = 0;
        *e = 0;
        return 2;
    }
    if ((z.u & 0x7FF0000000000000ULL) == 0x7FF0000000000000ULL)
        return 0;
    if ((z.u & 0x7FF0000000000000ULL) == 0) {
        *m = z.u & 0x000FFFFFFFFFFFFFULL;
        *e = -1074;
    } else {
        *m = (z.u & 0x000FFFFFFFFFFFFFULL) | 0x0010000000000000ULL;
        *e = (int)((z.u >> 52) & 0x7FF) - 1075;
    }
    while (*m < (1ULL << 52)) {
        *m <<= 1;
        (*e)--;
    }
    return 1;
}

/* apply the flags and convert a rounded value to a double, sign applied */
static double fma_fin_d(const fma_r *r, int sign)
{
    union c23_f64bits z;
    unsigned long long s = (unsigned long long)sign << 63;

    if (r->exc)
        __c23_fenv_raise(r->exc);
    if ((r->exc & FE_UNDERFLOW) || r->cls == FR_OVF)
        errno = ERANGE;
    if (r->cls == FR_OVF)
        return sign ? -__builtin_huge_val() : __builtin_huge_val();
    if (r->cls == FR_ZERO)
        return sign ? -0.0 : 0.0;
    if (r->cls == FR_SUB) {
        z.u = s | r->mant;
        return z.f;
    }
    z.u = s | ((unsigned long long)(r->k + 1075) << 52)
        | (r->mant & 0x000FFFFFFFFFFFFFULL);
    return z.f;
}

static double fma_core_d(double a, double b, double c)
{
    u256 A, B;
    fma_r r;
    unsigned long long Ma, Mb, Mc, phi, plo;
    int ea, eb, ec, sa, sb, sc, sp, d, sA, sB, Ef, sticky = 0, i;

    if (isnan(a) || isnan(b) || isnan(c))
        return a + b + c;               /* quiet NaN propagation */
    if (isinf(a) || isinf(b)) {
        double p = a * b;               /* inf * 0 -> NaN, else +-inf */

        if (isnan(p)) {
            __c23_fenv_raise(FE_INVALID);       /* inf * 0 */
            return p;
        }
        if (isinf(c) && c != p) {
            __c23_fenv_raise(FE_INVALID);       /* inf - inf */
            return __builtin_nan("");
        }
        return p;
    }
    if (isinf(c))
        return c;                       /* finite product + +-inf */
    if (decomp_d(a, &Ma, &ea, &sa) == 0
        || decomp_d(b, &Mb, &eb, &sb) == 0
        || decomp_d(c, &Mc, &ec, &sc) == 0)
        return c;                       /* not reached */
    sp = sa ^ sb;                       /* sign of the product */
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return fma_zero_sign(sp, sc) ? -0.0 : 0.0;
        return c;                       /* the product is exactly zero */
    }

    /* exact product P = Ma * Mb, P in [2^104, 2^106) */
    u64_mul(Ma, Mb, &phi, &plo);
    d = (ea + eb) - ec;                 /* exponent gap */
    for (i = 0; i < 4; i++) {
        A.v[i] = 0;
        B.v[i] = 0;
    }
    if (d >= 0 || Mc == 0) {
        /* the product has the larger exponent: it sits at bits [128, 256) */
        A.v[2] = plo;
        A.v[3] = phi;
        sA = sp;
        sB = sc;
        u256_place64_s(&B, Mc, 128 - d, &sticky);
        Ef = (ea + eb) - 128;
    } else {
        /* the addend has the larger exponent */
        A.v[2] = Mc;
        sA = sc;
        sB = sp;
        u256_place128_s(&B, phi, plo, 128 + d, &sticky);
        Ef = ec - 128;
    }
    if (sA == sB) {
        u256_add(&A, &B);
    } else {
        int c3 = u256_cmp(&A, &B);

        if (c3 > 0) {
            u256_sub(&A, &B);
            if (sticky) {
                u256_dec(&A);           /* true value = (A - eps) * 2^Ef */
                sticky = 1;             /* model (A-1) + frac, frac in (0,1) */
            }
        } else if (c3 < 0) {
            u256_sub(&B, &A);
            A = B;
            sA = sB;                    /* B's dropped bits add to the result */
        } else {
            if (!sticky)
                return fma_zero_sign(sA, sB) ? -0.0 : 0.0;
            A.v[0] = A.v[1] = A.v[2] = A.v[3] = 0;
        }
    }
    r = fma_round(A, Ef, sticky, sA, 53, 1023, 2047);
    return fma_fin_d(&r, sA);
}

/* ---- float ---- */

/* value = m * 2^e, any m > 0; returns 2 for zero, 0 for inf/NaN */
static int decomp_f(float x, unsigned long long *m, int *e, int *s)
{
    union c23_f32bits z;

    z.f = x;
    *s = (int)(z.u >> 31);
    if ((z.u & 0x7FFFFFFFu) == 0) {
        *m = 0;
        *e = 0;
        return 2;
    }
    if ((z.u & 0x7F800000u) == 0x7F800000u)
        return 0;
    if ((z.u & 0x7F800000u) == 0) {
        *m = z.u & 0x007FFFFFu;
        *e = -149;
    } else {
        *m = (z.u & 0x007FFFFFu) | 0x00800000u;
        *e = ((int)((z.u >> 23) & 0xFF)) - 150;
    }
    while (*m < (1ULL << 23)) {
        *m <<= 1;
        (*e)--;
    }
    return 1;
}

/* apply the flags and convert a rounded value to a float, sign applied */
static float fma_fin_f(const fma_r *r, int sign)
{
    union c23_f32bits z;
    unsigned int s = (unsigned int)sign << 31;

    if (r->exc)
        __c23_fenv_raise(r->exc);
    if ((r->exc & FE_UNDERFLOW) || r->cls == FR_OVF)
        errno = ERANGE;
    if (r->cls == FR_OVF)
        return sign ? -__builtin_huge_valf() : __builtin_huge_valf();
    if (r->cls == FR_ZERO)
        return sign ? -0.0f : 0.0f;
    if (r->cls == FR_SUB) {
        z.u = s | (unsigned int)r->mant;
        return z.f;
    }
    z.u = s | ((unsigned int)(r->k + 150) << 23)
        | ((unsigned int)r->mant & 0x007FFFFFu);
    return z.f;
}

static float fma_core_f(float a, float b, float c)
{
    u256 A, B;
    fma_r r;
    unsigned long long Ma, Mb, Mc, P;
    int ea, eb, ec, sa, sb, sc, sp, d, sA, sB, Ef, sticky = 0, i;

    if (isnan(a) || isnan(b) || isnan(c))
        return a + b + c;               /* quiet NaN propagation */
    if (isinf(a) || isinf(b)) {
        float p = a * b;                /* inf * 0 -> NaN, else +-inf */

        if (isnan(p)) {
            __c23_fenv_raise(FE_INVALID);       /* inf * 0 */
            return p;
        }
        if (isinf(c) && isinf(p) && c != p) {
            __c23_fenv_raise(FE_INVALID);       /* inf - inf */
            return __builtin_nanf("");
        }
        return p;
    }
    if (isinf(c))
        return c;                       /* finite product + +-inf */
    if (decomp_f(a, &Ma, &ea, &sa) == 0
        || decomp_f(b, &Mb, &eb, &sb) == 0
        || decomp_f(c, &Mc, &ec, &sc) == 0)
        return c;                       /* not reached */
    sp = sa ^ sb;                       /* sign of the product */
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return fma_zero_sign(sp, sc) ? -0.0f : 0.0f;
        return c;                       /* the product is exactly zero */
    }

    P = Ma * Mb;                        /* exact, < 2^48 */
    d = (ea + eb) - ec;                 /* exponent gap */
    for (i = 0; i < 4; i++) {
        A.v[i] = 0;
        B.v[i] = 0;
    }
    if (d >= 0 || Mc == 0) {
        A.v[2] = P;                     /* product at bits [128, 192) */
        sA = sp;
        sB = sc;
        u256_place64_s(&B, Mc, 128 - d, &sticky);
        Ef = (ea + eb) - 128;
    } else {
        A.v[2] = Mc;                    /* addend at bits [128, 192) */
        u256_place64_s(&B, P, 128 + d, &sticky);
        sA = sc;
        sB = sp;
        Ef = ec - 128;
    }
    if (sA == sB) {
        u256_add(&A, &B);
    } else {
        int c3 = u256_cmp(&A, &B);

        if (c3 > 0) {
            u256_sub(&A, &B);
            if (sticky) {
                u256_dec(&A);           /* true value = (A - eps) * 2^Ef */
                sticky = 1;             /* model (A-1) + frac, frac in (0,1) */
            }
        } else if (c3 < 0) {
            u256_sub(&B, &A);
            A = B;
            sA = sB;                    /* B's dropped bits add to the result */
        } else {
            if (!sticky)
                return fma_zero_sign(sA, sB) ? -0.0f : 0.0f;
            /* only the dropped fraction remains: +-eps * 2^Ef */
            A.v[0] = A.v[1] = A.v[2] = A.v[3] = 0;
        }
    }
    r = fma_round(A, Ef, sticky, sA, 24, 127, 255);
    return fma_fin_f(&r, sA);
}

/* ---- long double (x87 80-bit) ---- */

static unsigned long long f80_mant(const union c23_f80bits *z)
{
    return (unsigned long long)z->w[0]
         | ((unsigned long long)z->w[1] << 16)
         | ((unsigned long long)z->w[2] << 32)
         | ((unsigned long long)z->w[3] << 48);
}

static long double fma_fin_l(const fma_r *r, int sign)
{
    union c23_f80bits z;
    unsigned short s = (unsigned short)((sign & 1) << 15);
    int i;

    if (r->exc)
        __c23_fenv_raise(r->exc);
    if ((r->exc & FE_UNDERFLOW) || r->cls == FR_OVF)
        errno = ERANGE;
    if (r->cls == FR_OVF) {
        /* __builtin_huge_vall() yields the x87 indefinite (qNaN) pattern,
         * not +inf: compose the infinity explicitly. */
        for (i = 0; i < 4; i++)
            z.w[i] = 0;
        z.w[4] = (unsigned short)(s | 0x7FFF);
        for (i = 5; i < 8; i++)
            z.w[i] = 0;
        return z.f;
    }
    if (r->cls == FR_ZERO)
        return sign ? -0.0L : 0.0L;
    z.w[0] = (unsigned short)(r->mant & 0xFFFF);
    z.w[1] = (unsigned short)((r->mant >> 16) & 0xFFFF);
    z.w[2] = (unsigned short)((r->mant >> 32) & 0xFFFF);
    z.w[3] = (unsigned short)((r->mant >> 48) & 0xFFFF);
    z.w[4] = (unsigned short)(s | (r->cls == FR_SUB ? 0 : (r->k + 16446)));
    for (i = 5; i < 8; i++)
        z.w[i] = 0;
    return z.f;
}

static int decomp_l(long double x, unsigned long long *m, int *e, int *s)
{
    union c23_f80bits z;
    int E;

    z.f = x;
    *s = (z.w[4] >> 15) & 1;
    E = z.w[4] & 0x7FFF;
    *m = f80_mant(&z);
    if (E == 0 && *m == 0) {
        *e = 0;
        return 2;
    }
    if (E == 0x7FFF)
        return 0;
    /* E == 0 with m != 0 is a subnormal: value = m * 2^-16445 */
    *e = (E == 0) ? -16445 : E - 16446;
    while (*m < (1ULL << 63)) {
        *m <<= 1;
        (*e)--;
    }
    return 1;
}

static long double fma_core_l(long double a, long double b, long double c)
{
    u256 A, B;
    fma_r r;
    unsigned long long Ma, Mb, Mc, phi, plo;
    int ea, eb, ec, sa, sb, sc, sp, d, sA, sB, Ef, sticky = 0, i;

    if (isnan(a) || isnan(b) || isnan(c))
        return a + b + c;
    if (isinf(a) || isinf(b)) {
        long double p = a * b;
        if (isnan(p)) {
            __c23_fenv_raise(FE_INVALID);
            return p;
        }
        if (isinf(c) && isinf(p) && c != p) {
            __c23_fenv_raise(FE_INVALID);
            return __builtin_nanl("");
        }
        return p;
    }
    if (isinf(c))
        return c;
    if (decomp_l(a, &Ma, &ea, &sa) == 0
        || decomp_l(b, &Mb, &eb, &sb) == 0
        || decomp_l(c, &Mc, &ec, &sc) == 0)
        return c;
    sp = sa ^ sb;
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return fma_zero_sign(sp, sc) ? -0.0L : 0.0L;
        return c;
    }
    u64_mul(Ma, Mb, &phi, &plo);
    d = (ea + eb) - ec;
    for (i = 0; i < 4; i++) {
        A.v[i] = 0;
        B.v[i] = 0;
    }
    if (d >= 0 || Mc == 0) {
        A.v[2] = plo;
        A.v[3] = phi;
        sA = sp;
        sB = sc;
        u256_place64_s(&B, Mc, 128 - d, &sticky);
        Ef = (ea + eb) - 128;
    } else {
        A.v[2] = Mc;
        sA = sc;
        sB = sp;
        u256_place128_s(&B, phi, plo, 128 + d, &sticky);
        Ef = ec - 128;
    }
    if (sA == sB) {
        u256_add(&A, &B);
    } else {
        int c3 = u256_cmp(&A, &B);
        if (c3 > 0) {
            u256_sub(&A, &B);
            if (sticky) {
                u256_dec(&A);
                sticky = 1;
            }
        } else if (c3 < 0) {
            u256_sub(&B, &A);
            A = B;
            sA = sB;
        } else {
            if (!sticky)
                return fma_zero_sign(sA, sB) ? -0.0L : 0.0L;
            A.v[0] = A.v[1] = A.v[2] = A.v[3] = 0;
        }
    }
    r = fma_round(A, Ef, sticky, sA, 64, 16383, 0x7FFF);
    return fma_fin_l(&r, sA);
}

double fma(double a, double b, double c)
{
    return fma_core_d(a, b, c);
}

float fmaf(float a, float b, float c)
{
    return fma_core_f(a, b, c);
}

long double fmal(long double a, long double b, long double c)
{
    return fma_core_l(a, b, c);
}
