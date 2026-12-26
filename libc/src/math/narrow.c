/* narrow.c -- C23 7.12.14 narrowing operations.
 *
 * fadd/fsub/fmul/fdiv/ffma/fsqrt      : double  -> float
 * faddl/fsubl/fmull/fdivl/ffmal/fsqrtl: long double -> float
 * daddl/dsubl/dmull/ddivl/dfmal/dsqrtl: long double -> double
 *
 * All 18 entry points share long-double cores: converting a double or a
 * float to long double is exact, so the f* forms and the f*l forms run the
 * same code with a 24-bit target significand and the d*l forms with 53.
 * Each core computes the exact result in a 256-bit fixed-point frame and
 * rounds once (nf_round), so no double-rounding can occur.
 */
#include <errno.h>
#include <math.h>
#include <fenv.h>
#include "exact/fpbits.h"
#include "exact/fenv_internal.h"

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

static void u256_zero(u256 *a)
{
    a->v[0] = a->v[1] = a->v[2] = a->v[3] = 0;
}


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

/* ---- decompose / compose ------------------------------------------------ */

/* value = m * 2^e; returns 2 for zero (m = 0), 0 for inf/NaN, 1 otherwise.
 * m is normalized to [2^63, 2^64) for nonzero finite values. */
static int decomp_w(long double x, unsigned long long *m, int *e, int *s)
{
    union c23_f80bits z;
    int E;

    z.f = x;
    *s = (z.w[4] >> 15) & 1;
    E = z.w[4] & 0x7FFF;
    *m = (unsigned long long)z.w[0]
       | ((unsigned long long)z.w[1] << 16)
       | ((unsigned long long)z.w[2] << 32)
       | ((unsigned long long)z.w[3] << 48);
    if (E == 0) {
        if (*m == 0) {
            *e = 0;
            return 2;
        }
        *e = -16445;                    /* subnormal: value = m * 2^-16445 */
    } else if (E == 0x7FFF) {
        return 0;
    } else {
        *e = E - 16446;
    }
    while (*m < (1ULL << 63)) {
        *m <<= 1;
        (*e)--;
    }
    return 1;
}

/* Normalize value = W * 2^Ef (W != 0) to m * 2^*e with m in [2^63, 2^64),
 * collecting the bits dropped below the 64-bit window into *sticky. */
static unsigned long long nf_norm(u256 W, int Ef, int *e, int *sticky)
{
    int t = u256_top(&W);

    if (t >= 64) {
        int s = t - 63;

        u256_shr(&W, s, sticky);
        *e = Ef + s;
    } else {
        *e = Ef + t - 63;
        W.v[0] <<= 63 - t;
    }
    return W.v[0];
}

/* Round value = m * 2^e (m != 0, any magnitude; sticky counts bits below the
 * LSB of m) to nb significant bits with a single rounding, applying the
 * range-error errno and the overflow/underflow exceptions required of the
 * narrowing operations. */
static double nf_round(unsigned long long m, int e, int sticky, int sign,
                       int nb)
{
    int bias = (nb == 24) ? 150 : 1075;
    int emax = (nb == 24) ? 255 : 2047;
    int mode = __c23_fenv_getround();           /* 0=RN 1=RD 2=RU 3=RZ */
    int any, inc, shift, guard, E, sh, inexact = (sticky != 0);
    unsigned long long dropped, F, rem;

    shift = 64;                                 /* bit length of m */
    while (((m >> (shift - 1)) & 1) == 0)
        shift--;
    E = e + shift - nb + bias;                  /* biased exponent if normalized */

    if (E >= 1) {                               /* normal: one rounding to nb bits */
        if (shift > nb) {
            int s = shift - nb;

            guard = (int)((m >> (s - 1)) & 1);
            dropped = m & ((1ULL << (s - 1)) - 1);
            if (guard || dropped)
                inexact = 1;
            m >>= s;
            e += s;
            any = (guard || dropped || sticky) != 0;
            if (mode == 0)                      /* roundTiesToEven */
                inc = guard && (dropped || sticky || (m & 1));
            else if (mode == 2)                 /* toward +inf */
                inc = !sign && any;
            else if (mode == 1)                 /* toward -inf */
                inc = sign && any;
            else                                /* toward zero */
                inc = 0;
            if (inc)
                m++;
            if (m == (1ULL << nb)) {
                m >>= 1;
                e++;
            }
        } else {
            m <<= nb - shift;
            e -= nb - shift;
        }
        E = e + bias;
        if (E >= emax) {                        /* overflow */
            __c23_fenv_raise(FE_OVERFLOW | FE_INEXACT);
            errno = ERANGE;
            if (mode == 0 || (mode == 2 && !sign) || (mode == 1 && sign))
                return nb == 24 ? (double)(sign ? -__builtin_huge_valf()
                                                : __builtin_huge_valf())
                                : (sign ? -__builtin_huge_val()
                                        : __builtin_huge_val());
            E = emax - 1;                       /* clamp to the largest finite */
            m = (1ULL << nb) - 1;
        }
        if (inexact)
            __c23_fenv_raise(FE_INEXACT);
        if (nb == 24) {
            union c23_f32bits zf;
            zf.u = ((unsigned int)sign << 31) | ((unsigned int)E << 23)
                 | ((unsigned int)m & 0x007FFFFFu);
            return (double)zf.f;
        }
        {
            union c23_f64bits zd;
            zd.u = ((unsigned long long)sign << 63)
                 | ((unsigned long long)E << 52)
                 | (m & 0x000FFFFFFFFFFFFFULL);
            return zd.f;
        }
    }
    /* subnormal grid: value = F * 2^(1 - bias), F = round(m * 2^(e + bias - 1)) */
    sh = 1 - bias - e;                          /* >= 1 on this path */
    if (sh > shift) {                           /* everything is dropped */
        F = 0;
        inexact = 1;                            /* m != 0: always inexact */
        if (mode == 2 && !sign)                 /* toward +inf: value is > 0 */
            F = 1;
    } else {
        guard = (int)((m >> (sh - 1)) & 1);
        rem = m & ((1ULL << (sh - 1)) - 1);
        F = (sh >= 64) ? 0 : (m >> sh);
        if (mode == 0)                          /* roundTiesToEven */
            inc = guard && (rem || sticky || (F & 1));
        else if (mode == 2)                     /* toward +inf */
            inc = !sign && (guard || rem || sticky);
        else if (mode == 1)                     /* toward -inf */
            inc = sign && (guard || rem || sticky);
        else                                    /* toward zero */
            inc = 0;
        if (inc)
            F++;
        if (guard || rem || sticky)
            inexact = 1;    /* the value lies strictly between two grid points */
    }
    if (F == 0) {                               /* underflow to zero */
        errno = ERANGE;
        __c23_fenv_raise(FE_UNDERFLOW | FE_INEXACT);
        return sign ? -0.0 : 0.0;
    }
    if (F >= (1ULL << (nb - 1))) {              /* rounded up to the min normal */
        if (inexact)
            __c23_fenv_raise(FE_INEXACT);
        return nb == 24 ? (double)(sign ? -0x1p-126f : 0x1p-126f)
                        : (double)(sign ? -0x1p-1022 : 0x1p-1022);
    }
    if (inexact) {
        errno = ERANGE;
        __c23_fenv_raise(FE_UNDERFLOW | FE_INEXACT);
    }
    if (nb == 24) {
        union c23_f32bits zf;
        zf.u = ((unsigned int)sign << 31) | (unsigned int)F;
        return (double)zf.f;
    }
    {
        union c23_f64bits zd;
        zd.u = ((unsigned long long)sign << 63) | F;
        return zd.f;
    }
}

/* Sign of a zero result formed by merging two operand signs (IEC 60559
 * 6.3): equal signs keep the sign, opposite signs give +0 except under
 * roundTowardNegative (FE_DOWNWARD), where the result is -0. */
static int zero_sign(int s1, int s2)
{
    if (s1 == s2)
        return s1;
    return __c23_fenv_getround() == 1 ? 1 : 0;  /* 1 = FE_DOWNWARD */
}

/* FE_INVALID + EDOM + NaN, shared by the domain/pole error paths */
static double narrow_invalid(void)
{
    errno = EDOM;
    __c23_fenv_raise(FE_INVALID);
    return __builtin_nan("");
}

/* ---- add / subtract ------------------------------------------------------ */

static double narrow_add(long double a, long double b, int nb)
{
    unsigned long long Ma, Mb, mant;
    int ea, eb, sa, sb, d, Ef, exp, sticky = 0, st2 = 0, sA;
    u256 A, B;

    if (!isfinite(a) || !isfinite(b)) {
        if (isnan(a) || isnan(b))
            return (double)(a + b);
        if (isinf(a) && isinf(b) && (signbit(a) != signbit(b)))
            return narrow_invalid();
        return (double)(a + b);             /* +-inf result, exact */
    }
    decomp_w(a, &Ma, &ea, &sa);
    decomp_w(b, &Mb, &eb, &sb);
    if (Ma == 0 && Mb == 0)
        return zero_sign(sa, sb) ? -0.0 : 0.0;
    if (Ma == 0) {
        u256_zero(&B);
        B.v[2] = Mb;
        mant = nf_norm(B, eb - 128, &exp, &st2);
        return nf_round(mant, exp, st2, sb, nb);
    }
    if (Mb == 0) {
        u256_zero(&B);
        B.v[2] = Ma;
        mant = nf_norm(B, ea - 128, &exp, &st2);
        return nf_round(mant, exp, st2, sa, nb);
    }
    if (ea < eb) {
        unsigned long long tm = Ma; Ma = Mb; Mb = tm;
        int te = ea; ea = eb; eb = te;
        int ts = sa; sa = sb; sb = ts;
    }
    u256_zero(&A);
    u256_zero(&B);
    A.v[2] = Ma;                            /* larger term at [128, 192) */
    u256_place64_s(&B, Mb, 128 - (ea - eb), &sticky);   /* smaller term aligned */
    Ef = ea - 128;
    sA = sa;
    if (sa == sb) {
        u256_add(&A, &B);
    } else {
        int c3 = u256_cmp(&A, &B);

        if (c3 > 0) {
            u256_sub(&A, &B);
            if (sticky) {
                u256_dec(&A);       /* true value = (A - eps) * 2^Ef */
                sticky = 1;         /* model (A-1) + frac, frac in (0,1) */
            }
        } else if (c3 < 0) {
            u256_sub(&B, &A);
            A = B;
            sA = sb;                /* B's dropped bits add to the result */
        } else {
            return zero_sign(sa, sb) ? -0.0 : 0.0;  /* exact cancellation */
        }
    }
    mant = nf_norm(A, Ef, &exp, &st2);
    return nf_round(mant, exp, sticky | st2, sA, nb);
}

/* ---- multiply ------------------------------------------------------------ */

static double narrow_mul(long double a, long double b, int nb)
{
    unsigned long long Ma, Mb, phi, plo, mant;
    int ea, eb, sa, sb, exp, st2 = 0;
    u256 A;

    if (!isfinite(a) || !isfinite(b)) {
        long double r = a * b;
        if (isnan(r)) {
            if (isnan(a) || isnan(b))
                return (double)r;
            return narrow_invalid();        /* inf * 0 */
        }
        return (double)r;
    }
    decomp_w(a, &Ma, &ea, &sa);
    decomp_w(b, &Mb, &eb, &sb);
    if (Ma == 0 || Mb == 0)
        return (sa ^ sb) ? -0.0 : 0.0;
    u64_mul(Ma, Mb, &phi, &plo);

    u256_zero(&A);
    A.v[2] = plo;                           /* product at [128, 256) */
    A.v[3] = phi;
    mant = nf_norm(A, ea + eb - 128, &exp, &st2);
    return nf_round(mant, exp, st2, sa ^ sb, nb);
}

/* ---- divide -------------------------------------------------------------- */

/* q = floor(a * 2^s / b) for a, b in [2^63, 2^64); the remainder is returned
 * through *rem.  The ratio a/b lies in (0.5, 2), so the first quotient bit
 * is handled up front and the loop below is exact. */
static unsigned long long udiv_frac(unsigned long long a, unsigned long long b,
                                    int s, unsigned long long *rem)
{
    unsigned long long q = 0, r = a;
    int i;

    if (r >= b) {
        q = 1;
        r -= b;
    }
    for (i = 0; i < s; i++) {
        int carry = (int)(r >> 63);

        r <<= 1;
        q <<= 1;
        if (carry || r >= b) {
            r -= b;
            q |= 1;
        }
    }
    *rem = r;
    return q;
}

/* ---- divide, core -------------------------------------------------------- */

static double narrow_div(long double a, long double b, int nb)
{
    unsigned long long Ma, Mb, q, rem;
    int Ma_e, Mb_e, sa, sb, s;

    if (isnan(a) || isnan(b))
        return (double)(a / b);
    if (isinf(a) && isinf(b))
        return narrow_invalid();            /* inf/inf */
    if (isinf(b))
        return (double)(a / b);             /* +-0, exact */
    if (isinf(a))
        return (double)(a / b);             /* +-inf, exact */
    if (b == 0) {
        if (a == 0)
            return narrow_invalid();        /* 0/0 */
        errno = ERANGE;                     /* pole error */
        __c23_fenv_raise(FE_DIVBYZERO);
        return a / b;                       /* +-inf */
    }
    if (a == 0)
        return (double)(a / b);             /* +-0, exact */
    decomp_w(a, &Ma, &Ma_e, &sa);
    decomp_w(b, &Mb, &Mb_e, &sb);
    s = nb + 2;
    q = udiv_frac(Ma, Mb, s, &rem);
    return nf_round(q, Ma_e - Mb_e - s, rem != 0, sa ^ sb, nb);
}

/* ---- fused multiply-add --------------------------------------------------- */

static double narrow_fma(long double a, long double b, long double c, int nb)
{
    unsigned long long Ma, Mb, Mc, phi, plo, mant;
    int ea, eb, ec, sa, sb, sc, sp, d, Ef, exp, sticky = 0, st2 = 0, sA, sB;
    u256 A, B;

    if (!isfinite(a) || !isfinite(b)) {
        long double r = a * b;
        if (isnan(r)) {
            if (isnan(a) || isnan(b))
                return (double)r;
            return narrow_invalid();        /* inf * 0 */
        }
        if (isinf(c)) {
            if (c == r)
                return (double)c;
            return narrow_invalid();
        }
        return (double)r;
    }
    if (isinf(c))
        return (double)c;
    decomp_w(a, &Ma, &ea, &sa);
    decomp_w(b, &Mb, &eb, &sb);
    decomp_w(c, &Mc, &ec, &sc);
    sp = sa ^ sb;
    if (Ma == 0 || Mb == 0) {
        if (Mc == 0)
            return zero_sign(sp, sc) ? -0.0 : 0.0;
        u256_zero(&B);
        B.v[2] = Mc;
        mant = nf_norm(B, ec - 128, &exp, &st2);
        return nf_round(mant, exp, st2, sc, nb);
    }
    u64_mul(Ma, Mb, &phi, &plo);
    u256_zero(&A);
    u256_zero(&B);
    d = (ea + eb) - ec;
    if (d >= 0) {
        A.v[2] = plo;                           /* product at [128, 256) */
        A.v[3] = phi;
        sA = sp;
        sB = sc;
        u256_place64_s(&B, Mc, 128 - d, &sticky);
        Ef = (ea + eb) - 128;
    } else {
        A.v[2] = Mc;                            /* addend at [128, 192) */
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
                u256_dec(&A);       /* true value = (A - eps) * 2^Ef */
                sticky = 1;         /* model (A-1) + frac, frac in (0,1) */
            }
        } else if (c3 < 0) {
            u256_sub(&B, &A);
            A = B;
            sA = sB;                /* B's dropped bits add to the result */
        } else {
            return zero_sign(sA, sB) ? -0.0 : 0.0;  /* exact cancellation */
        }
    }
    mant = nf_norm(A, Ef, &exp, &st2);
    return nf_round(mant, exp, sticky | st2, sA, nb);
}

/* ---- square root ---------------------------------------------------------- */

static double narrow_sqrt(long double a, int nb)
{
    unsigned long long M, hi, lo, R, rhi, rlo;
    int s0, sh, e, sticky;

    if (isnan(a))
        return (double)a;               /* sqrt(qNaN) = qNaN, quiet */
    if (a == 0)
        return (double)a;               /* +-0, sign preserved */
    if (a < 0)
        return narrow_invalid();        /* domain error */
    if (isinf(a))
        return (double)a;               /* sqrt(+inf) = +inf */
    decomp_w(a, &M, &e, &s0);
    /* scale: N = M << sh with (e - sh) even and sqrt(N) of nb+3-ish bits */
    sh = 2 * nb + 5 - 64;
    if (sh < 0)
        sh = 0;
    if (((e - sh) & 1) != 0)
        sh++;
    hi = (sh == 0) ? 0 : (M >> (64 - sh));
    lo = (sh == 0) ? M : (M << sh);
    R = u128_isqrt(hi, lo, &rhi, &rlo);
    sticky = (rhi != 0 || rlo != 0);
    return nf_round(R, (e - sh) / 2, sticky, 0, nb);
}

/* ---- public entry points (C23 7.12.14) ------------------------------------ */

float fadd(double x, double y)   { return (float)narrow_add((long double)x, (long double)y, 24); }
float fsub(double x, double y)   { return (float)narrow_add((long double)x, -(long double)y, 24); }
float fmul(double x, double y)   { return (float)narrow_mul((long double)x, (long double)y, 24); }
float fdiv(double x, double y)   { return (float)narrow_div((long double)x, (long double)y, 24); }
float ffma(double x, double y, double z) { return (float)narrow_fma((long double)x, (long double)y, (long double)z, 24); }
float fsqrt(double x)            { return (float)narrow_sqrt((long double)x, 24); }

float faddl(long double x, long double y) { return (float)narrow_add(x, y, 24); }
float fsubl(long double x, long double y) { return (float)narrow_add(x, -y, 24); }
float fmull(long double x, long double y) { return (float)narrow_mul(x, y, 24); }
float fdivl(long double x, long double y) { return (float)narrow_div(x, y, 24); }
float ffmal(long double x, long double y, long double z) { return (float)narrow_fma(x, y, z, 24); }
float fsqrtl(long double x)      { return (float)narrow_sqrt(x, 24); }

double daddl(long double x, long double y) { return narrow_add(x, y, 53); }
double dsubl(long double x, long double y) { return narrow_add(x, -y, 53); }
double dmull(long double x, long double y) { return narrow_mul(x, y, 53); }
double ddivl(long double x, long double y) { return narrow_div(x, y, 53); }
double dfmal(long double x, long double y, long double z) { return narrow_fma(x, y, z, 53); }
double dsqrtl(long double x)     { return narrow_sqrt(x, 53); }
