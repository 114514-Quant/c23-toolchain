/* strfromd / strfromf / strfroml — floating point -> string (C23 7.22.6.x).
 *
 * The format is a single conversion specifier (%f, %e, %E, %g, %G, %a, %A)
 * with an optional precision.  The value is converted exactly: a binary
 * float m * 2^e is either an integer times a power of two (e >= 0) or
 * m * 5^k * 10^-k with k = -e (e < 0), so its full decimal expansion is the
 * digit string of the big integer m << e resp. m * 5^k (bignum.c).  All
 * rounding (round half even, like printf under the default rounding mode)
 * then happens on that digit string, so %f / %e / %g output is correctly
 * rounded.  %a is bit-level too: the fraction is rounded to P nibbles, half
 * to even, like printf %a.
 *
 * Output follows snprintf truncation rules: at most n-1 chars plus the
 * terminator are written; the return value is the untruncated length.
 */
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "bignum.h"

#define SF_FINITE 0
#define SF_INF 1
#define SF_NAN 2
#define SF_ZERO 3

/* digit work buffer: the longest expansion is 2 + k <= 16510 chars
 * (long double min subnormal), plus slack */
#define FBUF 17000

/* ---------------- output buffer ---------------- */
typedef struct {
    char *s;
    size_t cap; /* writable chars (n-1) */
    size_t len;
    size_t n; /* total buffer size (0 = write nothing, not even the NUL) */
} ob_t;

static void ob_putc(ob_t *o, char c) {
    if (o->len < o->cap) o->s[o->len] = c;
    o->len++;
}

static void ob_puts(ob_t *o, const char *t) {
    while (*t) ob_putc(o, *t++);
}

static void ob_putn(ob_t *o, char c, size_t n) {
    while (n--) ob_putc(o, c);
}

static int ob_finish(ob_t *o) {
    if (o->n > 0) o->s[o->len < o->n - 1 ? o->len : o->n - 1] = 0;
    return (int)o->len;
}

/* ---------------- small string helpers ---------------- */
static int slen(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

/* rest[0..n) is the discarded part of a digit string: decide round-up.
 * A tie (exactly 5000...) rounds up iff the last kept digit is odd. */
static int round_up(const char *rest, int n, char last_kept) {
    int i;
    if (n <= 0) return 0;
    if (rest[0] > '5') return 1;
    if (rest[0] < '5') return 0;
    for (i = 1; i < n; i++)
        if (rest[i] != '0') return 1;
    return (last_kept - '0') & 1;
}

/* ---------------- exact decimal digits ---------------- */

/* value = m * 2^e  ->  digit string D (nd digits) with value = D * 10^-k */
static void value_digits(uint64_t m, int e, char *D, int *nd, int *k) {
    bn a;
    if (m == 0) {
        D[0] = '0';
        D[1] = 0;
        *nd = 1;
        *k = 0;
        return;
    }
    bn_from_u64(&a, m);
    if (e >= 0) {
        bn_shift_left(&a, e);
        *k = 0;
    } else {
        int kk = -e, i;
        for (i = 0; i < kk; i++) bn_mul_small(&a, 5);
        *k = kk;
    }
    bn_to_dec(&a, D);
    *nd = slen(D);
}

/* ---------------- format spec ---------------- */
typedef struct {
    char conv; /* f e E g G a A */
    int prec;  /* -1 = default */
    int alt;   /* '#' flag */
} spec_t;

static int parse_spec(const char *fmt, spec_t *sp) {
    const char *p = fmt;
    sp->conv = 'f';
    sp->prec = -1;
    sp->alt = 0;
    if (!fmt || *p != '%') return 1;
    p++;
    while (*p == '#' || *p == '0' || *p == '-' || *p == '+' || *p == ' ') {
        if (*p == '#') sp->alt = 1;
        p++;
    }
    while (*p >= '0' && *p <= '9') p++; /* width is not part of strfrom, skip */
    if (*p == '.') {
        long v = 0;
        p++;
        while (*p >= '0' && *p <= '9') {
            if (v < 1000000) v = v * 10 + (*p - '0');
            p++;
        }
        sp->prec = (int)v;
    }
    switch (*p) {
    case 'f':
    case 'e':
    case 'E':
    case 'g':
    case 'G':
    case 'a':
    case 'A':
        sp->conv = *p;
        return 0;
    default:
        return 1;
    }
}

/* ---------------- emitters ---------------- */

static void emit_sign(ob_t *o, int sign) {
    if (sign) ob_putc(o, '-');
}

static void emit_exp(ob_t *o, char echar, int e10) {
    char buf[16];
    int n = 0, i;
    unsigned v;
    ob_putc(o, echar);
    if (e10 < 0) {
        ob_putc(o, '-');
        v = (unsigned)(-(long)e10);
    } else {
        ob_putc(o, '+');
        v = (unsigned)e10;
    }
    do {
        buf[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n < 2) buf[n++] = '0'; /* at least two exponent digits */
    for (i = n - 1; i >= 0; i--) ob_putc(o, buf[i]);
}

/* %f: fixed notation with prec P; value = D * 10^-k.
 * strip: drop trailing fraction zeros (and the '.') — used by %g. */
static void fmt_f(ob_t *o, int sign, const char *D, int nd, int k, int P, int strip) {
    char F[FBUF];
    int point, flen, idx, carried = 0, real, emitn, i;

    /* F[0] is a spare '0' for carry; the expansion starts at F[1] */
    if (nd - k > 0) {
        F[0] = '0';
        for (i = 0; i < nd; i++) F[1 + i] = D[i];
        point = nd - k;
        flen = 1 + nd;
    } else {
        int zeros = k - nd;
        F[0] = '0';
        F[1] = '0'; /* integer part "0" */
        for (i = 0; i < zeros; i++) F[2 + i] = '0';
        for (i = 0; i < nd; i++) F[2 + zeros + i] = D[i];
        point = 1;
        flen = 2 + zeros + nd;
    }

    real = flen - 1 - point; /* fraction digits present in F */
    if (P < real) {
        /* round at fraction digit P (F index 1 + point + P) */
        idx = 1 + point + P;
        if (round_up(F + idx, flen - idx, F[idx - 1])) {
            int j = idx - 1;
            while (F[j] == '9') {
                F[j] = '0';
                j--;
            }
            F[j]++;
            if (j == 0) carried = 1;
        }
        real = P;
    }

    emit_sign(o, sign);
    for (i = carried ? 0 : 1; i < 1 + point; i++) ob_putc(o, F[i]);
    if (P == 0) return;

    emitn = P;
    if (emitn > real) emitn = real; /* only `real` digits exist in F */
    if (strip) {
        int r = emitn; /* strip within the real digits; padding is all zeros */
        while (r > 0 && F[1 + point + r - 1] == '0') r--;
        if (r == 0) return; /* no fraction left: no '.' either */
        emitn = r;
    }
    ob_putc(o, '.');
    for (i = 0; i < emitn; i++) ob_putc(o, F[1 + point + i]);
    if (emitn < P && !strip) ob_putn(o, '0', (size_t)(P - emitn));
}

/* %e: scientific notation, prec P = digits after the point; value = D * 10^-k */
static void fmt_e(ob_t *o, int sign, const char *D, int nd, int k, int P, int strip,
                  char echar) {
    char F[FBUF];
    int e10 = nd - 1 - k;
    int slen, want = P + 1, carried = 0, avail, emitn, i;

    /* significant digits: value = 0.D x 10^(e10+1); D itself is the
     * significand (its leading digit is nonzero), so no zero padding here */
    F[0] = '0'; /* spare slot for a carry */
    for (i = 0; i < nd; i++) F[1 + i] = D[i];
    slen = nd;

    if (slen > want) {
        if (round_up(F + 1 + want, slen - want, F[want])) {
            int j = want;
            while (F[j] == '9') {
                F[j] = '0';
                j--;
            }
            F[j]++;
            if (j == 0) {
                carried = 1;
                e10++;
            }
        }
    }

    emit_sign(o, sign);
    avail = (slen < want) ? slen : want; /* real digits incl. the leading one */
    ob_putc(o, F[carried ? 0 : 1]);
    if (carried) {
        /* carry consumed the spare slot: digits are F[0..want) */
        int j;
        if (P > 0) {
            int r = want - 1;
            while (r > 0 && F[r] == '0') r--;
            if (r > 0) {
                ob_putc(o, '.');
                for (j = 0; j < r; j++) ob_putc(o, F[1 + j]);
            }
        }
        emit_exp(o, echar, e10);
        return;
    }
    if (P == 0) {
        emit_exp(o, echar, e10);
        return;
    }

    emitn = P;
    if (strip) {
        int r = avail - 1; /* strip within real fraction digits */
        while (r > 0 && F[1 + r] == '0') r--;
        if (r == 0) {
            emit_exp(o, echar, e10);
            return;
        }
        emitn = r;
    } else if (emitn > avail - 1) {
        emitn = avail - 1; /* the rest is emitted as padding zeros below */
    }
    ob_putc(o, '.');
    for (i = 0; i < emitn; i++) ob_putc(o, F[2 + i]);
    if (emitn < P && !strip) ob_putn(o, '0', (size_t)(P - emitn));
    emit_exp(o, echar, e10);
}

/* %a: hex float; P < 0 emits minimal digits, P >= 0 rounds to P nibbles */
static void fmt_a(ob_t *o, int sign, uint64_t m, int e, int P, int upper) {
    int top, nibs, i, lead, lead2 = 0;
    char x = upper ? 'X' : 'x';
    char p = upper ? 'P' : 'p';
    char hd = upper ? 'A' : 'a';
    if (m == 0) {
        emit_sign(o, sign);
        ob_putc(o, '0');
        ob_putc(o, x);
        ob_putc(o, '0');
        ob_putc(o, p);
        ob_putc(o, '+');
        ob_putc(o, '0');
        return;
    }
    top = 0;
    {
        uint64_t t = m;
        while (t >>= 1) top++;
    }
    lead = e + top;
    nibs = (top + 3) / 4;
    emit_sign(o, sign);
    ob_putc(o, '0');
    ob_putc(o, x);
    if (P < 0) {
        while (nibs > 0) {
            int shift = top - 4 * nibs;
            unsigned d = (shift >= 0) ? (unsigned)((m >> shift) & 0xF)
                                      : (unsigned)((m << -shift) & 0xF);
            if (d) break;
            nibs--;
        }
    } else if (P < nibs) {
        /* round the fraction to P nibbles, half to even (like printf %a) */
        int keep = top - 4 * P; /* the kept part: the leading bit + 4P bits */
        uint64_t kept = m >> keep;
        uint64_t disc = m & (((uint64_t)1 << keep) - 1);
        if ((disc >> (keep - 1)) & 1) {
            uint64_t sticky = disc & (((uint64_t)1 << (keep - 1)) - 1);
            if (sticky != 0 || (kept & 1)) {
                kept++;
                if (kept >> (4 * P + 1)) { /* carry: the leading digit is 2 */
                    kept >>= 1;
                    lead2 = 1;
                }
            }
        }
        m = kept << keep;
        nibs = P;
    }
    ob_putc(o, (char)('0' + 1 + lead2)); /* 1, or 2 when rounding carried */
    if (nibs > 0) {
        ob_putc(o, '.');
        for (i = 0; i < nibs; i++) {
            int shift = top - 4 * (i + 1);
            unsigned d = (shift >= 0) ? (unsigned)((m >> shift) & 0xF)
                                      : (unsigned)((m << -shift) & 0xF);
            ob_putc(o, (char)(d < 10 ? '0' + d : hd + d - 10));
        }
        if (P > nibs) ob_putn(o, '0', (size_t)(P - nibs));
    }
    ob_putc(o, p);
    {
        char buf[16];
        int n = 0;
        unsigned v;
        if (lead < 0) {
            ob_putc(o, '-');
            v = (unsigned)(-(long)lead);
        } else {
            ob_putc(o, '+');
            v = (unsigned)lead;
        }
        do {
            buf[n++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        for (i = n - 1; i >= 0; i--) ob_putc(o, buf[i]);
    }
}

/* ---------------- driver ---------------- */

static int do_format(char *s, size_t n, const char *format, int sign, uint64_t m, int e,
                     int kind) {
    ob_t o;
    spec_t sp;
    char D[BN_LIMBS * 10 + 8];
    int nd, k, P;

    o.s = s;
    o.n = n;
    o.cap = n > 0 ? n - 1 : 0;
    o.len = 0;
    parse_spec(format, &sp);

    if (kind == SF_INF || kind == SF_NAN) {
        int up = (sp.conv == 'E' || sp.conv == 'G' || sp.conv == 'A');
        emit_sign(&o, sign);
        ob_puts(&o, kind == SF_INF ? (up ? "INF" : "inf") : (up ? "NAN" : "nan"));
        return ob_finish(&o);
    }

    if (sp.conv == 'a' || sp.conv == 'A') {
        fmt_a(&o, sign, m, e, sp.prec, sp.conv == 'A');
        return ob_finish(&o);
    }

    if (kind == SF_ZERO) {
        m = 0;
        e = 0;
    }
    value_digits(m, e, D, &nd, &k);

    P = sp.prec;
    switch (sp.conv) {
    case 'e':
    case 'E':
        if (P < 0) P = 6;
        fmt_e(&o, sign, D, nd, k, P, 0, sp.conv == 'E' ? 'E' : 'e');
        break;
    case 'g':
    case 'G': {
        int e10 = nd - 1 - k;
        int up = sp.conv == 'G';
        if (P == 0) P = 1;
        if (P < 0) P = 6;
        if (e10 < -4 || e10 >= P) {
            fmt_e(&o, sign, D, nd, k, P - 1, !sp.alt, up ? 'E' : 'e');
        } else {
            fmt_f(&o, sign, D, nd, k, P - 1 - e10, !sp.alt);
        }
        break;
    }
    default: /* 'f' and anything unparsable */
        if (P < 0) P = 6;
        fmt_f(&o, sign, D, nd, k, P, 0);
        break;
    }
    return ob_finish(&o);
}

/* ---------------- public entry points ---------------- */

int strfromd(char *restrict s, size_t n, const char *restrict format, double fp) {
    union {
        double d;
        uint64_t u;
    } v;
    uint64_t bits;
    int sign, ef;
    v.d = fp;
    bits = v.u;
    sign = (int)(bits >> 63);
    ef = (int)((bits >> 52) & 0x7FF);
    if (ef == 0x7FF) {
        uint64_t frac = bits & (((uint64_t)1 << 52) - 1);
        return do_format(s, n, format, sign, 0, 0, frac ? SF_NAN : SF_INF);
    }
    if (ef == 0) {
        uint64_t frac = bits & (((uint64_t)1 << 52) - 1);
        if (frac == 0) return do_format(s, n, format, sign, 0, 0, SF_ZERO);
        return do_format(s, n, format, sign, frac, -1074, SF_FINITE);
    }
    return do_format(s, n, format, sign,
                     (bits & (((uint64_t)1 << 52) - 1)) | ((uint64_t)1 << 52), ef - 1023 - 52,
                     SF_FINITE);
}

int strfromf(char *restrict s, size_t n, const char *restrict format, float fp) {
    union {
        float f;
        uint32_t u;
    } v;
    uint32_t bits;
    int sign, ef;
    v.f = fp;
    bits = v.u;
    sign = (int)(bits >> 31);
    ef = (int)((bits >> 23) & 0xFF);
    if (ef == 0xFF) {
        uint32_t frac = bits & ((1u << 23) - 1);
        return do_format(s, n, format, sign, 0, 0, frac ? SF_NAN : SF_INF);
    }
    if (ef == 0) {
        uint32_t frac = bits & ((1u << 23) - 1);
        if (frac == 0) return do_format(s, n, format, sign, 0, 0, SF_ZERO);
        return do_format(s, n, format, sign, frac, -149, SF_FINITE);
    }
    return do_format(s, n, format, sign, (bits & ((1u << 23) - 1)) | (1u << 23), ef - 127 - 23,
                     SF_FINITE);
}

int strfroml(char *restrict s, size_t n, const char *restrict format, long double fp) {
    const unsigned char *pb = (const unsigned char *)&fp;
    uint64_t sig;
    unsigned se;
    int sign, ef, i;
    sig = 0;
    for (i = 7; i >= 0; i--) sig = (sig << 8) | pb[i];
    se = (unsigned)pb[8] | ((unsigned)pb[9] << 8);
    sign = (int)(se >> 15);
    ef = (int)(se & 0x7FFF);
    if (ef == 0x7FFF) {
        return do_format(s, n, format, sign, 0, 0, sig == ((uint64_t)1 << 63) ? SF_INF : SF_NAN);
    }
    if (ef == 0) {
        if (sig == 0) return do_format(s, n, format, sign, 0, 0, SF_ZERO);
        return do_format(s, n, format, sign, sig, -16445, SF_FINITE);
    }
    return do_format(s, n, format, sign, sig, ef - 16383 - 63, SF_FINITE);
}
