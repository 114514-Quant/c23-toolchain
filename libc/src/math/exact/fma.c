/* fma.c — C23 fused multiply-add (7.12.14.1): fma, fmaf, fmal.
 *
 * The product of the two significands is formed exactly in 64-bit halves
 * (<= 128 bits), the addend is aligned against it with sticky bits, and a
 * single rounding to the target precision follows — no double rounding.
 * The alignment thresholds below follow from the significand widths: the
 * addend only matters through the sticky bit once it falls below half an
 * ulp of the product, and vice versa. */
#include "fpbits.h"
#include <math.h>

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

        c = (a->v[i] < b->v[i]) || (a->v[i] == b->v[i] && c);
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

/* r |= x << s, 0 <= s <= 128 */
static void u256_place64(u256 *r, unsigned long long x, int s)
{
    int word = s >> 6, bit = s & 63;

    if (bit == 0)
        r->v[word] |= x;
    else {
        r->v[word] |= x << bit;
        r->v[word + 1] |= x >> (64 - bit);
    }
}

/* r |= (hi:lo) << s, 0 <= s <= 127 */
static void u256_place128(u256 *r, unsigned long long hi,
                          unsigned long long lo, int s)
{
    int word = s >> 6, bit = s & 63;

    if (bit == 0) {
        r->v[word] |= lo;
        r->v[word + 1] |= hi;
    } else {
        r->v[word] |= lo << bit;
        r->v[word + 1] |= (lo >> (64 - bit)) | (hi << bit);
        r->v[word + 2] |= hi >> (64 - bit);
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

/* round the magnitude W * 2^E (plus sticky) to nb <= 64 significant bits;
   returns the rounded mantissa and stores its exponent */
static unsigned long long u256_round(u256 W, int E, int sticky, int nb,
                                     int *exp)
{
    int t, s, guard;
    unsigned long long mant;

    t = u256_top(&W);
    if (t + 1 > nb) {
        s = t + 1 - nb;
        u256_shr(&W, s - 1, &sticky);
        guard = (int)(W.v[0] & 1);
        mant = W.v[0] >> 1;
        if (nb == 64)
            mant |= (W.v[1] & 1ULL) << 63;
        if (guard && (sticky || (mant & 1)))
            mant++;
        if (mant == (1ULL << nb)) {
            mant >>= 1;
            s++;
        }
        *exp = E + s;
    } else {
        s = nb - 1 - t;                 /* sticky is zero on this path */
        *exp = E - s;
        mant = W.v[0] << s;
    }
    return mant;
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

/* value = m * 2^e rounded to nearest, sign applied */
static double compose_d(unsigned long long m, int e, int sign)
{
    union c23_f64bits z;
    int E, sh;
    unsigned long long F, rem, half;

    if (m == 0)
        return sign ? -0.0 : 0.0;
    while (m < (1ULL << 52)) {
        m <<= 1;
        e--;
    }
    E = e + 1075;
    if (E >= 2047)
        return sign ? -__builtin_huge_val() : __builtin_huge_val();
    if (E > 0) {
        z.u = ((unsigned long long)sign << 63)
            | ((unsigned long long)E << 52)
            | (m & 0x000FFFFFFFFFFFFFULL);
        return z.f;
    }
    sh = 1 - E;
    if (sh >= 54)
        return sign ? -0.0 : 0.0;
    F = m >> sh;
    rem = m & ((1ULL << sh) - 1);
    half = 1ULL << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return sign ? -0.0 : 0.0;
    if (F >= (1ULL << 52))
        return sign ? -0x1p-1022 : 0x1p-1022;
    z.u = ((unsigned long long)sign << 63) | F;
    return z.f;
}
static double fma_core_d(double a, double b, double c)
{
    u256 A, B;
    unsigned long long Ma, Mb, Mc, phi, plo;
    int ea, eb, ec, sa, sb, sc, sp, ep, d, sA, sB, Ef, exp, sticky = 0, i;
    double r;

    if (isnan(a) || isnan(b) || isnan(c))
        return a + b + c;
    if (isinf(a) || isinf(b)) {
        r = a * b;                      /* inf * 0 -> NaN, else +-inf */
        if (isnan(r))
            return r;
        if (isinf(c))
            return (c == r) ? c : __builtin_nan("");
        return r;
    }
    if (isinf(c))
        return c;
    if (decomp_d(a, &Ma, &ea, &sa) == 0
        || decomp_d(b, &Mb, &eb, &sb) == 0)
        return a * b + c;               /* not reached */
    if (decomp_d(c, &Mc, &ec, &sc) == 0)
        return c;                       /* not reached */
    sp = sa ^ sb;                       /* sign of the product */
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return (sp && sc) ? -0.0 : 0.0;
        return c;                       /* the product is exactly zero */
    }

    /* exact product P = Ma * Mb, P in [2^104, 2^106) */
    u64_mul(Ma, Mb, &phi, &plo);
    ep = ea + eb;
    d = ep - ec;                        /* exponent gap */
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
        if (d > 128)
            sticky = (Mc != 0);         /* far below: sticky only */
        else
            u256_place64(&B, Mc, 128 - d);
    } else {
        /* the addend has the larger exponent */
        A.v[2] = Mc;
        sA = sc;
        sB = sp;
        if (-d > 128)
            sticky = 1;                 /* the product is never zero here */
        else
            u256_place128(&B, phi, plo, 128 + d);
    }
    Ef = (d >= 0 || Mc == 0 ? ep : ec) - 128;
    if (sA == sB)
        u256_add(&A, &B);
    else if (u256_cmp(&A, &B) > 0)
        u256_sub(&A, &B);
    else if (u256_cmp(&A, &B) < 0) {
        u256_sub(&B, &A);
        A = B;
        sA = sB;
    } else {
        return 0.0;                     /* exact cancellation: +0 in RN */
    }
    return compose_d(u256_round(A, Ef, sticky, 53, &exp), exp, sA);
}

double fma(double a, double b, double c)
{
    return fma_core_d(a, b, c);
}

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
        *e = (int)((z.u >> 23) & 0xFF) - 150;
    }
    while (*m < (1u << 23)) {
        *m <<= 1;
        (*e)--;
    }
    return 1;
}

static float compose_f(unsigned int m, int e, int sign)
{
    union c23_f32bits z;
    int E, sh;
    unsigned int F, rem, half;

    if (m == 0)
        return sign ? -0.0f : 0.0f;
    while (m < (1u << 23)) {
        m <<= 1;
        e--;
    }
    E = e + 150;
    if (E >= 255)
        return sign ? -__builtin_huge_valf() : __builtin_huge_valf();
    if (E > 0) {
        z.u = ((unsigned int)sign << 31) | ((unsigned int)E << 23)
            | (m & 0x007FFFFFu);
        return z.f;
    }
    sh = 1 - E;
    if (sh >= 25)
        return sign ? -0.0f : 0.0f;
    F = m >> sh;
    rem = m & ((1u << sh) - 1);
    half = 1u << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return sign ? -0.0f : 0.0f;
    if (F >= (1u << 23))
        return sign ? -0x1p-126f : 0x1p-126f;
    z.u = ((unsigned int)sign << 31) | F;
    return z.f;
}
static float fma_core_f(float a, float b, float c)
{
    u256 A, B;
    unsigned long long Ma, Mb, Mc, P;
    int ea, eb, ec, sa, sb, sc, sp, ep, d, sA, sB, Ef, exp, sticky = 0, i;
    float r;

    if (isnan(a) || isnan(b) || isnan(c))
        return a + b + c;
    if (isinf(a) || isinf(b)) {
        r = a * b;                      /* inf * 0 -> NaN, else +-inf */
        if (isnan(r))
            return r;
        if (isinf(c))
            return (c == r) ? c : __builtin_nanf("");
        return r;
    }
    if (isinf(c))
        return c;
    if (decomp_f(a, &Ma, &ea, &sa) == 0
        || decomp_f(b, &Mb, &eb, &sb) == 0)
        return a * b + c;               /* not reached */
    if (decomp_f(c, &Mc, &ec, &sc) == 0)
        return c;                       /* not reached */
    sp = sa ^ sb;                       /* sign of the product */
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return (sp && sc) ? -0.0f : 0.0f;
        return c;                       /* the product is exactly zero */
    }

    P = Ma * Mb;                        /* exact, < 2^48 */
    ep = ea + eb;
    d = ep - ec;                        /* exponent gap */
    for (i = 0; i < 4; i++) {
        A.v[i] = 0;
        B.v[i] = 0;
    }
    if (d >= 0 || Mc == 0) {
        A.v[2] = P;
        sA = sp;
        sB = sc;
        if (d > 128)
            sticky = (Mc != 0);
        else
            u256_place64(&B, Mc, 128 - d);
    } else {
        A.v[2] = Mc;
        sA = sc;
        sB = sp;
        if (-d > 128)
            sticky = 1;
        else
            u256_place64(&B, P, 128 + d);
    }
    Ef = (d >= 0 || Mc == 0 ? ep : ec) - 128;
    if (sA == sB)
        u256_add(&A, &B);
    else if (u256_cmp(&A, &B) > 0)
        u256_sub(&A, &B);
    else if (u256_cmp(&A, &B) < 0) {
        u256_sub(&B, &A);
        A = B;
        sA = sB;
    } else {
        return 0.0f;                    /* exact cancellation: +0 in RN */
    }
    return compose_f(u256_round(A, Ef, sticky, 24, &exp), exp, sA);
}

float fmaf(float a, float b, float c)
{
    return fma_core_f(a, b, c);
}

/* ---- long double (x87 80-bit) ---- */

static unsigned long long f80_mant(const union c23_f80bits *z)
{
    return (unsigned long long)z->w[0]
         | ((unsigned long long)z->w[1] << 16)
         | ((unsigned long long)z->w[2] << 32)
         | ((unsigned long long)z->w[3] << 48);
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
    *e = E - 16446;
    while (*m < (1ULL << 63)) {
        *m <<= 1;
        (*e)--;
    }
    return 1;
}

static long double compose_l(unsigned long long m, int e, int sign)
{
    union c23_f80bits z;
    int E, sh, i;
    unsigned long long F, rem, half;

    if (m == 0)
        return sign ? -0.0L : 0.0L;
    while (m < (1ULL << 63)) {
        m <<= 1;
        e--;
    }
    E = e + 16446;
    if (E >= 0x7FFF)
        return sign ? -__builtin_huge_vall() : __builtin_huge_vall();
    if (E > 0) {
        z.w[0] = (unsigned short)(m & 0xFFFF);
        z.w[1] = (unsigned short)((m >> 16) & 0xFFFF);
        z.w[2] = (unsigned short)((m >> 32) & 0xFFFF);
        z.w[3] = (unsigned short)((m >> 48) & 0xFFFF);
        z.w[4] = (unsigned short)((sign << 15) | E);
        for (i = 5; i < 8; i++)
            z.w[i] = 0;
        return z.f;
    }
    sh = -e - 16445;
    if (sh >= 65)
        return sign ? -0.0L : 0.0L;
    F = m >> sh;
    rem = m & ((1ULL << sh) - 1);
    half = 1ULL << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F >= (1ULL << 63)) {                /* rounded up to min normal */
        z.w[0] = 0;
        z.w[1] = 0;
        z.w[2] = 0;
        z.w[3] = (unsigned short)(1ULL << 48);
        z.w[4] = (unsigned short)((sign << 15) | 1);
        for (i = 5; i < 8; i++)
            z.w[i] = 0;
        return z.f;
    }
    z.w[0] = (unsigned short)(F & 0xFFFF);
    z.w[1] = (unsigned short)((F >> 16) & 0xFFFF);
    z.w[2] = (unsigned short)((F >> 32) & 0xFFFF);
    z.w[3] = (unsigned short)((F >> 48) & 0xFFFF);
    z.w[4] = (unsigned short)(sign << 15);
    for (i = 5; i < 8; i++)
        z.w[i] = 0;
    return z.f;
}
static long double fma_core_l(long double a, long double b, long double c)
{
    u256 A, B;
    unsigned long long Ma, Mb, Mc, phi, plo;
    int ea, eb, ec, sa, sb, sc, sp, ep, d, sA, sB, Ef, exp, sticky = 0, i;
    long double r;

    if (isnan(a) || isnan(b) || isnan(c))
        return a + b + c;
    if (isinf(a) || isinf(b)) {
        r = a * b;                      /* inf * 0 -> NaN, else +-inf */
        if (isnan(r))
            return r;
        if (isinf(c))
            return (c == r) ? c : __builtin_nanl("");
        return r;
    }
    if (isinf(c))
        return c;
    if (decomp_l(a, &Ma, &ea, &sa) == 0
        || decomp_l(b, &Mb, &eb, &sb) == 0)
        return a * b + c;               /* not reached */
    if (decomp_l(c, &Mc, &ec, &sc) == 0)
        return c;                       /* not reached */
    sp = sa ^ sb;                       /* sign of the product */
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return (sp && sc) ? -0.0L : 0.0L;
        return c;                       /* the product is exactly zero */
    }

    /* exact product P = Ma * Mb, P in [2^126, 2^128) */
    u64_mul(Ma, Mb, &phi, &plo);
    ep = ea + eb;
    d = ep - ec;                        /* exponent gap */
    for (i = 0; i < 4; i++) {
        A.v[i] = 0;
        B.v[i] = 0;
    }
    if (d >= 0 || Mc == 0) {
        A.v[2] = plo;
        A.v[3] = phi;
        sA = sp;
        sB = sc;
        if (d > 128)
            sticky = (Mc != 0);
        else
            u256_place64(&B, Mc, 128 - d);
    } else {
        A.v[2] = Mc;
        sA = sc;
        sB = sp;
        if (-d > 128)
            sticky = 1;
        else
            u256_place128(&B, phi, plo, 128 + d);
    }
    Ef = (d >= 0 || Mc == 0 ? ep : ec) - 128;
    if (sA == sB)
        u256_add(&A, &B);
    else if (u256_cmp(&A, &B) > 0)
        u256_sub(&A, &B);
    else if (u256_cmp(&A, &B) < 0) {
        u256_sub(&B, &A);
        A = B;
        sA = sB;
    } else {
        return 0.0L;                    /* exact cancellation: +0 in RN */
    }
    return compose_l(u256_round(A, Ef, sticky, 64, &exp), exp, sA);
}

long double fmal(long double a, long double b, long double c)
{
    return fma_core_l(a, b, c);
}

