/* bitint.c — runtime helpers for wide _BitInt(N), N > 64 (C23 6.2.5).
 *
 * Representation: little-endian arrays of `unsigned long` (64-bit) limbs,
 * two's complement, n = (N + 63) / 64 limbs.  The top limb's padding bits
 * (64*n - N of them) are the sign extension (signed) / zero (unsigned) of
 * bit N-1 — the canonical form every helper here produces.  Helpers
 * normalize their inputs where the algorithm needs it and always produce
 * normalized outputs.  The destination may alias a source unless noted.
 *
 * Plain C only: no wide _BitInt, no inline asm, no 128-bit arithmetic, so
 * the compiler can lower wide _BitInt operations onto these helpers.
 */
#include <fenv.h>
#include <string.h>

typedef unsigned long ul;
typedef unsigned long long ull;

#define BI_MAXLIMBS 1024 /* (65535 + 63) / 64 */
#define LIMB_BITS   64

static int nlimbs(int bits)
{
    return (bits + LIMB_BITS - 1) / LIMB_BITS;
}

/* Mask of the valid bits of the top limb (all ones when N % 64 == 0). */
static ul top_mask(int bits)
{
    int r = bits % LIMB_BITS;
    return r == 0 ? ~(ul)0 : (((ul)1 << r) - 1);
}

/* Canonicalize the top limb: clear the padding bits (64*n - N of them) and,
 * for signed types with bit N-1 set, fill them with ones. */
static void norm(ul *a, int bits, int sgn)
{
    int n = nlimbs(bits);
    int r = bits % LIMB_BITS;
    ul m = top_mask(bits);
    ul hi = r ? ((a[n - 1] >> (r - 1)) & 1) : ((a[n - 1] >> (LIMB_BITS - 1)) & 1);
    if (sgn && hi)
        a[n - 1] |= ~m;
    else
        a[n - 1] &= m;
}

/* Sign bit (bit N-1) of a normalized value. */
static int isneg(const ul *a, int bits)
{
    int r = bits % LIMB_BITS;
    if (r == 0)
        return (int)((a[nlimbs(bits) - 1] >> (LIMB_BITS - 1)) & 1);
    return (int)((a[nlimbs(bits) - 1] >> (r - 1)) & 1);
}

static void cp(ul *d, const ul *a, int n)
{
    memcpy(d, a, (size_t)n * sizeof(ul));
}

static void zero(ul *a, int n)
{
    memset(a, 0, (size_t)n * sizeof(ul));
}

/* Two's complement negate in place over n limbs. */
static void neg_arr(ul *a, int n)
{
    ul c = 1;
    for (int i = 0; i < n; i++) {
        ul s = ~a[i] + c;
        c = (s < c) ? 1 : 0; /* ~a[i] + c overflowed iff s < c */
        a[i] = s;
    }
}

static void add_arr(ul *d, const ul *a, const ul *b, int n)
{
    ul c = 0;
    for (int i = 0; i < n; i++) {
        ul s = a[i] + b[i];
        ul c1 = (s < a[i]) ? 1 : 0;
        ul s2 = s + c;
        ul c2 = (s2 < s) ? 1 : 0;
        d[i] = s2;
        c = c1 | c2;
    }
}

static void sub_arr(ul *d, const ul *a, const ul *b, int n)
{
    ul c = 0;
    for (int i = 0; i < n; i++) {
        ul t = a[i] - b[i];
        ul b1 = (a[i] < b[i]) ? 1 : 0;
        ul t2 = t - c;
        ul b2 = (t < c) ? 1 : 0;
        d[i] = t2;
        c = b1 | b2;
    }
}

static int cmp_arr(const ul *a, const ul *b, int n)
{
    for (int i = n - 1; i >= 0; i--)
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    return 0;
}

static int is_zero(const ul *a, int n)
{
    ul v = 0;
    for (int i = 0; i < n; i++)
        v |= a[i];
    return v == 0;
}

/* Number of significant bits of a non-negative magnitude. */
static int bitlen(const ul *a, int n)
{
    for (int i = n - 1; i >= 0; i--)
        if (a[i]) {
            int b = LIMB_BITS - 1;
            while (!((a[i] >> b) & 1))
                b--;
            return i * LIMB_BITS + b + 1;
        }
    return 0;
}

/* Any set bit in [0, sh)? */
static int sticky_below(const ul *a, int n, int sh)
{
    int w = sh / LIMB_BITS, b = sh % LIMB_BITS;
    for (int i = 0; i < n && i * LIMB_BITS < sh; i++)
        if (a[i])
            return 1;
    if (w < n && b) {
        ul mask = ((ul)1 << b) - 1;
        if (a[w] & mask)
            return 1;
    }
    return 0;
}

/* The top `take` bits (take <= 64) of a magnitude whose bit length is L. */
static ull top_bits(const ul *a, int n, int L, int take)
{
    int sh = L - take;
    int w = sh / LIMB_BITS, b = sh % LIMB_BITS;
    ull v = 0;
    if (w < n)
        v = (ull)(a[w] >> b);
    if (b && w + 1 < n)
        v |= (ull)(a[w + 1] << (LIMB_BITS - b));
    return v;
}

/* 64x64 -> 128 multiply via 32-bit halves. */
static void mul64(ul x, ul y, ul *lo, ul *hi)
{
    ul xl = x & 0xFFFFFFFFu, xh = x >> 32;
    ul yl = y & 0xFFFFFFFFu, yh = y >> 32;
    ul ll = xl * yl;
    ul t1 = xh * yl + (ll >> 32);
    ul t2 = xl * yh + (t1 & 0xFFFFFFFFu);
    *lo = (ll & 0xFFFFFFFFu) | (t2 << 32);

    *hi = xh * yh + (t1 >> 32) + (t2 >> 32);
}

/* ---- integer operations ------------------------------------------------ */

void __c23_bitint_from_u64(ul *d, ull v, int bits, int sgn)
{
    int n = nlimbs(bits);
    d[0] = (ul)v;
    ul ext = (sgn && (long)v < 0) ? ~(ul)0 : 0;
    for (int i = 1; i < n; i++)
        d[i] = ext;
    norm(d, bits, sgn);
}

/* Wide -> wide conversion (any widths/signs). */
void __c23_bitint_cast(ul *d, const ul *a, int sbits, int ssgn, int dbits, int dsgn)
{
    int sn = nlimbs(sbits), dn = nlimbs(dbits);
    ul t[BI_MAXLIMBS], ta[BI_MAXLIMBS];
    cp(ta, a, sn);
    norm(ta, sbits, ssgn);
    ul ext = (ssgn && (ta[sn - 1] >> (LIMB_BITS - 1))) ? ~(ul)0 : 0;
    for (int i = 0; i < dn; i++)
        t[i] = (i < sn) ? ta[i] : ext;
    norm(t, dbits, dsgn);
    cp(d, t, dn);
}

void __c23_bitint_add(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    add_arr(d, a, b, nlimbs(bits));
    norm(d, bits, sgn);
}

void __c23_bitint_sub(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    ul t[BI_MAXLIMBS];
    sub_arr(t, a, b, n);
    norm(t, bits, sgn);
    cp(d, t, n);
}

void __c23_bitint_mul(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    ul t[BI_MAXLIMBS], ta[BI_MAXLIMBS], tb[BI_MAXLIMBS];
    cp(ta, a, n); norm(ta, bits, sgn);
    cp(tb, b, n); norm(tb, bits, sgn);
    zero(t, n);
    for (int i = 0; i < n; i++) {
        ul ai = ta[i];
        if (!ai)
            continue;
        ul carry = 0;
        for (int j = 0; i + j < n; j++) {
            ul lo, hi;
            mul64(ai, tb[j], &lo, &hi);
            ul l1 = t[i + j] + lo;
            ul c1 = (l1 < lo) ? 1 : 0;
            ul l2 = l1 + carry;
            ul c2 = (l2 < l1) ? 1 : 0;
            t[i + j] = l2;
            carry = hi + c1 + c2;
        }
    }
    norm(t, bits, sgn);
    cp(d, t, n);
}

/* Schoolbook division on magnitudes: q = am / bm, r = am % bm. */
static void udivmod(ul *q, ul *r, const ul *am, const ul *bm, int n)
{
    zero(q, n);
    zero(r, n);
    if (is_zero(bm, n))
        return; /* division by zero is UB; do not crash */
    for (int i = n * LIMB_BITS - 1; i >= 0; i--) {
        /* r = r << 1 | bit i of am */
        ul carry = 0;
        for (int j = 0; j < n; j++) {
            ul nc = r[j] >> (LIMB_BITS - 1);
            r[j] = (r[j] << 1) | carry;
            carry = nc;
        }
        r[0] |= (am[i / LIMB_BITS] >> (i % LIMB_BITS)) & 1;
        if (cmp_arr(r, bm, n) >= 0) {
            sub_arr(r, r, bm, n);
            q[i / LIMB_BITS] |= (ul)1 << (i % LIMB_BITS);
        }
    }
}

void __c23_bitint_div(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    ul am[BI_MAXLIMBS], bm[BI_MAXLIMBS], q[BI_MAXLIMBS], r[BI_MAXLIMBS];
    cp(am, a, n); norm(am, bits, sgn);
    cp(bm, b, n); norm(bm, bits, sgn);
    int flip = 0;
    if (sgn) {
        int sa = isneg(am, bits), sb = isneg(bm, bits);
        if (sa) neg_arr(am, n);
        if (sb) neg_arr(bm, n);
        udivmod(q, r, am, bm, n);
        if (sa ^ sb) neg_arr(q, n);
    } else {
        udivmod(q, r, am, bm, n);
    }
    norm(q, bits, sgn);
    cp(d, q, n);
}

void __c23_bitint_rem(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    ul am[BI_MAXLIMBS], bm[BI_MAXLIMBS], q[BI_MAXLIMBS], r[BI_MAXLIMBS];
    cp(am, a, n); norm(am, bits, sgn);
    cp(bm, b, n); norm(bm, bits, sgn);
    int sa = 0;
    if (sgn) {
        sa = isneg(am, bits);
        if (sa) neg_arr(am, n);
        if (isneg(bm, bits)) neg_arr(bm, n);
    }
    udivmod(q, r, am, bm, n);
    if (sa) neg_arr(r, n);
    norm(r, bits, sgn);
    cp(d, r, n);
}

void __c23_bitint_neg(ul *d, const ul *a, int bits, int sgn)
{
    int n = nlimbs(bits);
    cp(d, a, n);
    norm(d, bits, sgn);
    neg_arr(d, n);
    norm(d, bits, sgn);
}

void __c23_bitint_not(ul *d, const ul *a, int bits, int sgn)
{
    int n = nlimbs(bits);
    for (int i = 0; i < n; i++)
        d[i] = ~a[i];
    norm(d, bits, sgn);
}

void __c23_bitint_and(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    for (int i = 0; i < n; i++)
        d[i] = a[i] & b[i];
    norm(d, bits, sgn);
}

void __c23_bitint_or(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    for (int i = 0; i < n; i++)
        d[i] = a[i] | b[i];
    norm(d, bits, sgn);
}

void __c23_bitint_xor(ul *d, const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    for (int i = 0; i < n; i++)
        d[i] = a[i] ^ b[i];
    norm(d, bits, sgn);
}

void __c23_bitint_shl(ul *d, const ul *a, ull sh, int bits, int sgn)
{
    int n = nlimbs(bits);
    ul t[BI_MAXLIMBS];
    if (sh >= (ull)bits) {
        zero(d, n);
        return;
    }
    cp(t, a, n);
    norm(t, bits, sgn);
    int w = (int)(sh / LIMB_BITS), b = (int)(sh % LIMB_BITS);
    for (int i = n - 1; i >= 0; i--) {
        ul v = 0;
        if (i - w >= 0) {
            v = t[i - w] << b;
            if (b && i - w - 1 >= 0)
                v |= t[i - w - 1] >> (LIMB_BITS - b);
        }
        d[i] = v;
    }
    norm(d, bits, sgn);
}

void __c23_bitint_shr(ul *d, const ul *a, ull sh, int bits, int sgn)
{
    int n = nlimbs(bits);
    ul t[BI_MAXLIMBS];
    cp(t, a, n);
    norm(t, bits, sgn);
    if (sh >= (ull)bits) {
        int fill = (sgn && isneg(t, bits)) ? 1 : 0;
        for (int i = 0; i < n; i++)
            d[i] = fill ? ~(ul)0 : 0;
        return;
    }
    int w = (int)(sh / LIMB_BITS), b = (int)(sh % LIMB_BITS);
    for (int i = 0; i < n; i++) {
        ul v = 0;
        if (i + w < n) {
            v = t[i + w] >> b;
            if (b && i + w + 1 < n)
                v |= t[i + w + 1] << (LIMB_BITS - b);
        }
        d[i] = v;
    }
    if (sgn && isneg(t, bits)) {
        /* arithmetic shift: fill the vacated high bits with ones */
        int start = (int)(bits - sh); /* 0 < start < bits */
        for (int i = 0; i < n; i++) {
            int lo = i * LIMB_BITS;
            if (lo + LIMB_BITS <= start)
                continue;
            ul m = ~(ul)0;
            if (lo < start)
                m = ~(((ul)1 << (start - lo)) - 1); /* bits >= start-lo set */
            d[i] |= m;
        }
    }
    norm(d, bits, sgn);
}

int __c23_bitint_cmp(const ul *a, const ul *b, int bits, int sgn)
{
    int n = nlimbs(bits);
    if (sgn) {
        long ta = (long)a[n - 1], tb = (long)b[n - 1];
        if (ta != tb)
            return ta < tb ? -1 : 1;
        for (int i = n - 2; i >= 0; i--)
            if (a[i] != b[i])
                return a[i] < b[i] ? -1 : 1;
        return 0;
    }
    return cmp_arr(a, b, n);
}

int __c23_bitint_eq0(const ul *a, int bits)
{
    return is_zero(a, nlimbs(bits));
}

/* ---- wide -> floating -------------------------------------------------- */

/* Round the magnitude `t` (bit length L) to p significand bits per the
 * current rounding mode.  Returns the p-bit significand (top bit set) and
 * sets *e to the binary exponent of the leading bit, i.e. the value is
 * sig * 2^(*e - p + 1). */
static ull round_sig(const ul *t, int n, int L, int p, int neg, int *e)
{
    ull sig;
    int guard, sticky, inc;
    if (L <= p) { /* exact: magnitude fits in p bits */
        sig = (ull)t[0] << (p - L);
        *e = L - 1;
        return sig;
    } else if (p == 64) { /* explicit-mantissa path: p+1 bits would not fit u64 */
        sig = top_bits(t, n, L, 64);
        guard = (int)((t[(L - 65) / LIMB_BITS] >> ((L - 65) % LIMB_BITS)) & 1);
        sticky = sticky_below(t, n, L - 65);
    } else {
        sig = top_bits(t, n, L, p);
        guard = (int)((t[(L - p - 1) / LIMB_BITS] >> ((L - p - 1) % LIMB_BITS)) & 1);
        sticky = sticky_below(t, n, L - p - 1);
    }
    switch (fegetround()) {
    case FE_DOWNWARD:  inc = neg  && (guard || sticky); break;
    case FE_UPWARD:    inc = !neg && (guard || sticky); break;
    case FE_TOWARDZERO: inc = 0; break;
    default:           inc = guard && (sticky || (sig & 1)); break;
    }
    if (inc) {
        sig++;
        if (sig == (ull)1 << p || sig == 0ULL) { /* carry out of p bits */
            sig = (ull)1 << (p - 1);
            *e = L;
            return sig;
        }
    }
    *e = L - 1;
    return sig;
}

double __c23_bitint_to_f64(const ul *a, int bits, int sgn)
{
    ul t[BI_MAXLIMBS];
    int n = nlimbs(bits);
    cp(t, a, n);
    norm(t, bits, sgn);
    int neg = sgn && isneg(t, bits);
    if (neg) neg_arr(t, n);
    int L = bitlen(t, n);
    if (L == 0)
        return neg ? -0.0 : 0.0;
    int e = 0;
    ull sig = round_sig(t, n, L, 53, neg, &e);
    union { double d; ull b; } u;
    if (e + 1023 >= 2047) {
        u.b = neg ? 0xFFE0000000000000ULL : 0x7FF0000000000000ULL;
        return u.d;
    }
    u.b = ((ull)neg << 63) | ((ull)(e + 1023) << 52) | (sig & (((ull)1 << 52) - 1));
    return u.d;
}

float __c23_bitint_to_f32(const ul *a, int bits, int sgn)
{
    ul t[BI_MAXLIMBS];
    int n = nlimbs(bits);
    cp(t, a, n);
    norm(t, bits, sgn);
    int neg = sgn && isneg(t, bits);
    if (neg) neg_arr(t, n);
    int L = bitlen(t, n);
    if (L == 0)
        return neg ? -0.0f : 0.0f;
    int e = 0;
    ull sig = round_sig(t, n, L, 24, neg, &e);
    union { float f; unsigned b; } u;
    if (e + 127 >= 255) {
        u.b = neg ? 0xFF800000u : 0x7F800000u;
        return u.f;
    }
    u.b = ((unsigned)neg << 31) | ((unsigned)(e + 127) << 23) | (unsigned)(sig & ((1u << 23) - 1));
    return u.f;
}

long double __c23_bitint_to_f80(const ul *a, int bits, int sgn)
{
    ul t[BI_MAXLIMBS];
    int n = nlimbs(bits);
    cp(t, a, n);
    norm(t, bits, sgn);
    int neg = sgn && isneg(t, bits);
    if (neg)
        neg_arr(t, n);
    int L = bitlen(t, n);
    if (L == 0)
        return neg ? -0.0L : 0.0L;
    int e = 0;
    ull sig = round_sig(t, n, L, 64, neg, &e);
    if (e + 16383 >= 32767) {
        union { long double ld; struct { ull m; unsigned short se; unsigned short pad[3]; } p; } u;
        u.p.m = (ull)1 << 63; /* explicit integer bit for infinity */
        u.p.se = (unsigned short)(((unsigned)neg << 15) | 0x7FFF);
        u.p.pad[0] = u.p.pad[1] = u.p.pad[2] = 0;
        return u.ld;
    }
    /* x86-64 long double: 64-bit explicit mantissa + 15-bit biased exponent. */
    union { long double ld; struct { ull m; unsigned short se; unsigned short pad[3]; } p; } u;
    u.p.m = sig;
    u.p.se = (unsigned short)(((unsigned)neg << 15) | (unsigned)(e + 16383));
    u.p.pad[0] = u.p.pad[1] = u.p.pad[2] = 0;
    return u.ld;
}

/* ---- floating -> wide (truncation toward zero, C23 6.3.1.4) ------------ */

static int bitlen64(ull v)
{
    int b = 0;
    while (v) {
        b++;
        v >>= 1;
    }
    return b;
}

/* d = sign * m * 2^e truncated to an integer (m > 0). */
static void fp_to_limbs(ul *d, int n, int neg, ull m, int e, int bits, int sgn)
{
    zero(d, n);
    int lm = bitlen64(m);
    for (int i = 0; i < n; i++) {
        int s = 64 * i - e; /* m-bit index of limb i's lowest bit */
        ull limb = 0;
        if (s >= 0) {
            if (s < lm)
                limb = m >> s;
        } else if (-s < LIMB_BITS) {
            limb = m << -s;
        }
        d[i] = (ul)limb;
    }
    if (neg)
        neg_arr(d, n);
    norm(d, bits, sgn);
}

void __c23_bitint_from_f64(ul *d, double v, int bits, int sgn)
{
    int n = nlimbs(bits);
    union { double d; ull b; } u;
    u.d = v;
    ull b = u.b;
    int neg = (int)(b >> 63);
    int exp = (int)((b >> 52) & 0x7FF);
    ull mant = b & (((ull)1 << 52) - 1);
    zero(d, n);
    if (exp == 0 || exp == 0x7FF)
        return; /* zero/subnormal -> 0; NaN/Inf -> UB, produce 0 */
    fp_to_limbs(d, n, neg, mant | ((ull)1 << 52), exp - 1075, bits, sgn);
}

void __c23_bitint_from_f32(ul *d, float v, int bits, int sgn)
{
    int n = nlimbs(bits);
    union { float f; unsigned b; } u;
    u.f = v;
    unsigned b = u.b;
    int neg = (int)(b >> 31);
    int exp = (int)((b >> 23) & 0xFF);
    unsigned mant = b & ((1u << 23) - 1);
    zero(d, n);
    if (exp == 0 || exp == 0xFF)
        return;
    fp_to_limbs(d, n, neg, (ull)mant | ((ull)1 << 23), exp - 150, bits, sgn);
}

void __c23_bitint_from_f80(ul *d, long double v, int bits, int sgn)
{
    int n = nlimbs(bits);
    union { long double ld; struct { ull m; unsigned short se; unsigned short pad[3]; } p; } u;
    u.ld = v;
    ull m = u.p.m;
    int neg = (u.p.se >> 15) & 1;
    int exp = u.p.se & 0x7FFF;
    zero(d, n);
    if (exp == 0 || exp == 0x7FFF)
        return; /* zero/subnormal -> 0; NaN/Inf -> UB, produce 0 */
    fp_to_limbs(d, n, neg, m, exp - 16446, bits, sgn);
}
