/* strtod / strtof / strtold / atof — correctly rounded string -> floating.
 *
 * Strategy (Clinger/Gay style, exact): the parsed value is built as an exact
 * fraction num/den of two big integers (bignum.c), then rounded once to the
 * target IEEE format according to the current rounding mode (nearest-even by
 * default, or the direction set with fesetround):
 *
 *   decimal "d1..dn e E"   ->  value = D * 10^E
 *       E >= 0:  num = D * 5^E << E,  den = 1
 *       E <  0:  num = D << -E,        den = 5^-E
 *   hex "0x h1..hn p P"    ->  value = M * 2^P
 *       P >= 0:  num = M << P, den = 1;   P < 0:  num = M, den = 2^-P
 *
 * With q = num/den in [2^bl, 2^(bl+1)) (bl = bitlen(num) - bitlen(den)), the
 * significand is floor(q * 2^-S) with S = bl - p' + 1, where p' is the format
 * precision p, or less for subnormal results.  The exact remainder decides
 * rounding: 2r > divisor rounds up, 2r == divisor is a tie (round to even).
 * The computation is exact, so the result is always correctly rounded.
 *
 * Input caps (far beyond anything a real program uses, but they bound the
 * bignum): 5000 significant decimal digits / 500 hex digits, and a magnitude
 * clamp |log10(value)| <= 6200 (decimal) / |log2(value)| <= 16500 (hex);
 * beyond those the value is provably inf / 0 for every supported format.
 *
 * The caps never lose information: leading zeros do not count as significant
 * digits, and every significant digit past the cap is only dropped after the
 * binary/decimal exponent is compensated by one position per dropped digit
 * (its nonzero part survives as a single sticky bit added to the mantissa).
 * The converted value therefore stays exact for any input length.
 *
 * errno: ERANGE on overflow (-> inf, or under a directed rounding mode that
 * rounds toward zero -> the largest finite value) and on inexact underflow
 * (subnormal or zero result from a nonzero value), matching glibc.
 */
#include <errno.h>
#include <fenv.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "bignum.h"

/* ---------------- target formats ---------------- */
typedef struct {
    int p;      /* significand bits (double 53, float 24, x87 64) */
    int minexp; /* exponent of the smallest normal (2^minexp) */
    int emax;   /* exponent of the largest normal (< 2^(emax+1)) */
    int bias;
} fp_fmt_t;

static const fp_fmt_t fmt_double = {53, -1022, 1023, 1023};
static const fp_fmt_t fmt_float = {24, -126, 127, 127};
static const fp_fmt_t fmt_ld = {64, -16382, 16383, 16383};

/* ---------------- parsing ---------------- */
#define FP_KIND_NUM 0
#define FP_KIND_INF 1
#define FP_KIND_NAN 2
#define FP_KIND_ZERO_UF 3 /* nonzero value that provably underflows to 0 */

#define DEC_DIGIT_CAP 5000
#define HEX_DIGIT_CAP 500

typedef struct {
    int kind;
    int sign;    /* 0/1 */
    int oflow;   /* 1 when FP_KIND_INF came from magnitude overflow, not "inf" */
    bn num, den; /* exact value = num/den (kind == FP_KIND_NUM) */
    const char *end;
} fp_parse_t;

static int ci_eq(char c, char lower) {
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return c == lower;
}

static int is_cspace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Parse "[+/-]digits" starting at *pp (the sign is part of the exponent).
 * Advances *pp past the digits; returns the clamped value.  *sat is set when
 * the true magnitude exceeded the clamp. */
static long parse_exp(const char **pp, int *sat) {
    const char *p = *pp;
    long v = 0;
    int neg = 0, any = 0;
    if (*p == '+' || *p == '-') {
        neg = (*p == '-');
        p++;
    }
    while (*p >= '0' && *p <= '9') {
        any = 1;
        if (v < 40000) v = v * 10 + (*p - '0');
        else *sat = 1;
        p++;
    }
    if (!any) return 0; /* caller resets the position */
    *pp = p;
    return neg ? -v : v;
}

static void parse_fp(const char *nptr, fp_parse_t *out) {
    const char *p = nptr;
    int sign = 0, sat = 0;
    long e2 = 0, e10 = 0;
    bn num, den;

    out->kind = FP_KIND_NUM;
    out->sign = 0;
    out->oflow = 0;
    out->end = nptr;
    bn_from_u64(&out->num, 0);
    bn_from_u64(&out->den, 1);
    bn_from_u64(&num, 0);
    bn_from_u64(&den, 1);

    while (is_cspace(*p)) p++;
    if (*p == '+' || *p == '-') {
        sign = (*p == '-');
        p++;
    }

    /* inf / infinity */
    if (ci_eq(p[0], 'i') && ci_eq(p[1], 'n') && ci_eq(p[2], 'f')) {
        p += 3;
        if (ci_eq(p[0], 'i') && ci_eq(p[1], 'n') && ci_eq(p[2], 'i') && ci_eq(p[3], 't') &&
            ci_eq(p[4], 'y'))
            p += 5;
        out->kind = FP_KIND_INF;
        out->sign = sign;
        out->end = p;
        return;
    }
    /* nan, optionally nan(n-char-sequence) */
    if (ci_eq(p[0], 'n') && ci_eq(p[1], 'a') && ci_eq(p[2], 'n')) {
        p += 3;
        if (*p == '(') {
            const char *q = p + 1;
            while (*q && *q != ')') q++;
            if (*q == ')') p = q + 1; /* unterminated: only "nan" is consumed */
        }
        out->kind = FP_KIND_NAN;
        out->sign = sign;
        out->end = p;
        return;
    }

    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X') &&
        (hexval(p[2]) >= 0 || (p[2] == '.' && hexval(p[3]) >= 0))) {
        /* hexadecimal floating constant: value = M * 2^e2 */
        char digits[HEX_DIGIT_CAP];
        int nd = 0, sticky = 0, after_dot = 0, seen_dot = 0, dropped = 0;
        const char *q = p + 2;
        bn m;
        int bitlen_m, i;

        while (hexval(*q) >= 0 || (*q == '.' && !seen_dot)) {
            if (*q == '.') {
                seen_dot = 1;
                q++;
                continue;
            }
            if (seen_dot) after_dot++;
            /* leading zeros are positionally free: they neither fill the cap
             * nor need exponent compensation */
            if (nd > 0 || hexval(*q) > 0) {
                if (nd < HEX_DIGIT_CAP) {
                    digits[nd++] = *q;
                } else {
                    dropped++; /* one hex position (4 bits) to give back below */
                    if (hexval(*q) > 0) sticky = 1;
                }
            }
            q++;
        }
        if (*q == 'p' || *q == 'P') {
            const char *save = q;
            q++;
            e2 = parse_exp(&q, &sat);
            if (q == save + 1) q = save; /* no exponent digits: 'p' unconsumed */
        }
        if (sat) e2 = (e2 < 0) ? -40000 : 40000;
        /* every fraction digit shifts one hex position; every digit dropped
         * past the cap gave up one hex position that must come back */
        e2 += 4L * (long)(dropped - after_dot);

        bn_zero(&m);
        for (i = 0; i < nd; i++) {
            bn_shift_left(&m, 4);
            bn_add_small(&m, (uint32_t)hexval(digits[i]));
        }
        if (sticky) bn_add_small(&m, 1);
        bitlen_m = bn_bitlen(&m);

        out->sign = sign;
        out->end = q;
        if (bitlen_m == 0) return; /* zero */
        if (bitlen_m + e2 > 16500) {
            out->kind = FP_KIND_INF;
            out->oflow = 1;
            return;
        }
        if (bitlen_m + e2 < -16500) {
            out->kind = FP_KIND_ZERO_UF;
            return;
        }
        if (e2 >= 0) {
            bn_copy(&num, &m);
            bn_shift_left(&num, (int)e2);
        } else {
            bn_copy(&num, &m);
            bn_shift_left(&den, (int)-e2);
        }
        bn_copy(&out->num, &num);
        bn_copy(&out->den, &den);
        return;
    }

    /* decimal */
    {
        char digits[DEC_DIGIT_CAP];
        int nd = 0, sticky = 0, any_digit = 0, dropped = 0;
        long frac_digits = 0;
        const char *q = p;
        int t;

        while (*q >= '0' && *q <= '9') {
            any_digit = 1;
            /* leading zeros are positionally free: they neither fill the cap
             * nor need exponent compensation */
            if (nd > 0 || *q != '0') {
                if (nd < DEC_DIGIT_CAP) digits[nd++] = *q;
                else {
                    dropped++; /* one decimal position to give back below */
                    if (*q != '0') sticky = 1;
                }
            }
            q++;
        }
        if (*q == '.') {
            q++;
            while (*q >= '0' && *q <= '9') {
                any_digit = 1;
                frac_digits++;
                if (nd > 0 || *q != '0') {
                    if (nd < DEC_DIGIT_CAP) digits[nd++] = *q;
                    else {
                        dropped++;
                        if (*q != '0') sticky = 1;
                    }
                }
                q++;
            }
        }
        if (!any_digit) return; /* no conversion: end stays nptr */
        if (*q == 'e' || *q == 'E') {
            const char *save = q;
            q++;
            e10 = parse_exp(&q, &sat);
            if (q == save + 1) q = save; /* no exponent digits: 'e' unconsumed */
        }
        if (sat) e10 = (e10 < 0) ? -40000 : 40000;
        /* every fraction digit shifts one decimal position; every digit
         * dropped past the cap gave up one position that must come back */
        e10 += (long)dropped - frac_digits;

        out->sign = sign;
        out->end = q;
        if (nd == 0) return; /* all digits zero */

        t = nd + (int)e10; /* ~ log10(value) + 1 */
        if (t > 6200) {
            out->kind = FP_KIND_INF;
            out->oflow = 1;
            return;
        }
        if (t < -6200) {
            out->kind = FP_KIND_ZERO_UF;
            return;
        }
        bn_from_dec(&num, digits, (size_t)nd);
        if (sticky) bn_add_small(&num, 1);
        if (e10 >= 0) {
            long i;
            for (i = 0; i < e10; i++) bn_mul_small(&num, 5);
            bn_shift_left(&num, (int)e10);
        } else {
            /* value = D / 10^k */
            long k = -e10, i;
            bn_from_u64(&den, 1);
            for (i = 0; i < k; i++) bn_mul_small(&den, 10);
        }
        bn_copy(&out->num, &num);
        bn_copy(&out->den, &den);
    }
}

/* ---------------- rounding core ---------------- */

/* Round the exact fraction num/den to the format.  Returns:
 *   0 -> zero (mant = 0, expfield = 0; *inexact set if from a nonzero value)
 *   1 -> finite (expfield/mant filled; subnormal has expfield == 0)
 *   2 -> overflow (inf)
 */
/* The rounding directions fenv.h encodes in the FP control word, as a small
 * enum: strtod must round to the current mode (C23 7.24.1.7). */
enum { RM_NEAREST = 0, RM_DOWNWARD, RM_UPWARD, RM_TOWARDZERO };

static int current_round_mode(void)
{
    switch (fegetround()) {
    case FE_DOWNWARD:   return RM_DOWNWARD;
    case FE_UPWARD:     return RM_UPWARD;
    case FE_TOWARDZERO: return RM_TOWARDZERO;
    default:            return RM_NEAREST;
    }
}

static int round_frac(const bn *num, const bn *den, const fp_fmt_t *f, int sign, int mode,
                      int *expfield, uint64_t *mant, int *inexact) {
    int bl, pp, s;
    bn q, r, divisor, num2;
    uint64_t m0;

    *inexact = 0;
    if (bn_is_zero(num)) return 0;
    bl = bn_bitlen(num) - bn_bitlen(den);
    /* q = num/den lies in [2^(bl-1), 2^(bl+1)); tighten to [2^bl, 2^(bl+1)) */
    {
        bn t;
        if (bl >= 0) {
            bn_copy(&t, den);
            bn_shift_left(&t, bl);
            if (bn_cmp(num, &t) < 0) bl--;
        } else {
            bn_copy(&t, num);
            bn_shift_left(&t, -bl);
            if (bn_cmp(&t, den) < 0) bl--;
        }
    }
    if (bl > f->emax) return 2;

    if (bl >= f->minexp) {
        pp = f->p;
    } else {
        pp = bl - f->minexp + f->p;
        if (pp < 1) {
            /* below the first subnormal bit: the result is 0 or 1 ulp
             * (m0 = q * 2^(p-1-minexp) rounded to the current mode) */
            int S = f->p - 1 - f->minexp;
            bn t, t2;
            int exact_ulp;
            bn_copy(&t2, num);
            bn_shift_left(&t2, S);
            exact_ulp = (bn_cmp(&t2, den) == 0); /* q == 2^-S exactly */
            if (mode == RM_NEAREST) {
                bn_copy(&t, num);
                bn_shift_left(&t, S + 1);
                if (bn_cmp(&t, den) > 0) {
                    *expfield = 0;
                    *mant = 1;
                    *inexact = !exact_ulp;
                    return 1;
                }
            } else if (mode == RM_TOWARDZERO) {
                if (exact_ulp) {
                    *expfield = 0;
                    *mant = 1;
                    return 1;
                }
            } else if (mode == RM_UPWARD ? sign == 0 : sign != 0) {
                /* directed mode matching the sign: any nonzero value below
                 * the first subnormal bit rounds away from zero to 1 ulp */
                *expfield = 0;
                *mant = 1;
                *inexact = !exact_ulp;
                return 1;
            }
            *inexact = 1; /* nonzero value rounds (or ties) to zero */
            return 0;
        }
    }
    s = bl - pp + 1;

    if (s >= 0) {
        bn_copy(&divisor, den);
        bn_shift_left(&divisor, s);
        bn_divmod(num, &divisor, &q, &r);
    } else {
        bn_copy(&num2, num);
        bn_shift_left(&num2, -s);
        bn_divmod(&num2, den, &q, &r);
        bn_copy(&divisor, den);
    }
    m0 = (uint64_t)q.d[0] | ((uint64_t)q.d[1] << 32); /* q < 2^pp <= 2^64 */
    *inexact = !bn_is_zero(&r);

    /* Round to the current mode: nearest-even compares 2r with the divisor;
     * the directed modes round the magnitude away from zero when the
     * direction matches the sign (upward rounds +q up, downward -q up). */
    if (mode == RM_NEAREST) {
        bn r2;
        bn_copy(&r2, &r);
        bn_shift_left(&r2, 1);
        if (bn_cmp(&r2, &divisor) > 0) m0++;
        else if (bn_cmp(&r2, &divisor) == 0) m0 += m0 & 1;
    } else if (mode != RM_TOWARDZERO && !bn_is_zero(&r) &&
               (mode == RM_UPWARD ? sign == 0 : sign != 0)) {
        m0++;
    }

    if (bl >= f->minexp) {
        /* normal path: m0 in [2^(p-1), 2^p] */
        int lead = bl;
        int carried;
        if (f->p >= 64) {
            /* p == 64: a true m0 of 2^64 wraps to 0 in uint64_t */
            if (m0 == 0) {
                if (bl + 1 > f->emax) return 2;
                *expfield = bl + 1 + f->bias;
                *mant = 0;
                return 1;
            }
            carried = 0;
        } else {
            carried = (m0 >> f->p) != 0;
            if (carried) m0 >>= 1;
        }
        if (carried) {
            lead = bl + 1;
            if (lead > f->emax) return 2;
        }
        *expfield = lead + f->bias;
        *mant = m0 - ((uint64_t)1 << (f->p - 1));
        return 1;
    } else {
        /* subnormal path: value = m0 * 2^(minexp - p + 1), fixed scale */
        *expfield = 0;
        if (m0 >> pp) { /* carry: m0 == 2^pp */
            if (bl + 1 == f->minexp) {
                /* rounded up to the smallest normal */
                *expfield = f->minexp + f->bias;
                *mant = 0;
                return 1;
            }
            /* still subnormal: m0 = 2^pp fits the field (pp <= p-1) */
        }
        *mant = m0;
        return 1;
    }
}

/* Overflow (the exact value exceeds the largest finite number): C23
 * 7.24.1.5p10 only promises +-HUGE_VAL "under the default rounding mode",
 * and Annex F.5 requires the conversion to honor the current rounding
 * direction.  Per IEEE 754 the result is +-inf only when the mode rounds
 * the magnitude away from zero (nearest-even, or a directed mode whose
 * direction matches the sign); toward zero, or in the direction opposite
 * to the sign, the result is +-the largest finite value.  errno is ERANGE
 * either way. */
static int overflow_rounds_to_inf(int mode, int sign) {
    return mode == RM_NEAREST || (mode == RM_UPWARD && sign == 0) ||
           (mode == RM_DOWNWARD && sign != 0);
}

/* ---------------- encoders ---------------- */

static double enc_double(int sign, int code, int expfield, uint64_t mant) {
    union {
        double d;
        uint64_t u;
    } v;
    uint64_t bits = 0;
    if (code == 2) bits = (uint64_t)0x7FF << 52;
    else if (code == 1) bits = ((uint64_t)expfield << 52) | mant;
    if (sign) bits |= (uint64_t)1 << 63;
    v.u = bits;
    return v.d;
}

static float enc_float(int sign, int code, int expfield, uint32_t mant) {
    union {
        float f;
        uint32_t u;
    } v;
    uint32_t bits = 0;
    if (code == 2) bits = (uint32_t)0xFF << 23;
    else if (code == 1) bits = ((uint32_t)expfield << 23) | mant;
    if (sign) bits |= (uint32_t)1 << 31;
    v.u = bits;
    return v.f;
}

static long double enc_ld(int sign, int code, int expfield, uint64_t mant) {
    /* x87 80-bit extended, stored in 16 bytes (10 significant) */
    union {
        unsigned char b[16];
        long double ld;
    } v;
    int i;
    uint64_t sig;
    unsigned se;
    if (code == 2) {
        sig = (uint64_t)1 << 63;
        se = 0x7FFF;
    } else if (code == 1) {
        sig = (expfield == 0) ? mant : (mant | ((uint64_t)1 << 63));
        se = (unsigned)expfield;
    } else {
        sig = 0;
        se = 0;
    }
    if (sign) se |= 0x8000u;
    for (i = 0; i < 8; i++) v.b[i] = (unsigned char)((sig >> (8 * i)) & 0xFF);
    v.b[8] = (unsigned char)(se & 0xFF);
    v.b[9] = (unsigned char)(se >> 8);
    for (i = 10; i < 16; i++) v.b[i] = 0;
    return v.ld;
}

/* the overflow result for the target format: +-inf, or +-the largest
 * finite value when the rounding direction rounds toward zero */
static double overflow_result_d(int mode, int sign) {
    if (overflow_rounds_to_inf(mode, sign)) return enc_double(sign, 2, 0, 0);
    return enc_double(sign, 1, fmt_double.emax + fmt_double.bias, 0xFFFFFFFFFFFFFull);
}

static float overflow_result_f(int mode, int sign) {
    if (overflow_rounds_to_inf(mode, sign)) return enc_float(sign, 2, 0, 0);
    return enc_float(sign, 1, fmt_float.emax + fmt_float.bias, 0x7FFFFFu);
}

static long double overflow_result_l(int mode, int sign) {
    if (overflow_rounds_to_inf(mode, sign)) return enc_ld(sign, 2, 0, 0);
    return enc_ld(sign, 1, fmt_ld.emax + fmt_ld.bias, 0xFFFFFFFFFFFFFFFFull);
}

static double make_nan(int sign) {
    union {
        double d;
        uint64_t u;
    } v;
    v.u = ((uint64_t)0x7FF << 52) | ((uint64_t)1 << 51);
    if (sign) v.u |= (uint64_t)1 << 63;
    return v.d;
}

static float make_nanf(int sign) {
    union {
        float f;
        uint32_t u;
    } v;
    v.u = ((uint32_t)0xFF << 23) | ((uint32_t)1 << 22);
    if (sign) v.u |= (uint32_t)1 << 31;
    return v.f;
}

static long double make_nanl(int sign) {
    union {
        unsigned char b[16];
        long double ld;
    } v;
    int i;
    for (i = 0; i < 16; i++) v.b[i] = 0;
    v.b[7] = 0xC0; /* integer bit + quiet bit */
    v.b[8] = 0xFF;
    v.b[9] = (unsigned char)(sign ? 0xFF : 0x7F);
    return v.ld;
}

/* finish a conversion: shared by strtod/strtof/strtold */
static int finish_errno(int code, int expfield, int inexact) {
    if (code == 2) return 1;                    /* overflow -> inf */
    if (code == 0 && inexact) return 1;          /* underflow to zero */
    if (code == 1 && expfield == 0 && inexact) return 1; /* inexact subnormal */
    return 0;
}

/* ---------------- public entry points ---------------- */

double strtod(const char *restrict nptr, char **restrict endptr) {
    fp_parse_t ps;
    int code, expfield = 0, inexact = 0, mode = current_round_mode();
    uint64_t mant = 0;
    parse_fp(nptr, &ps);
    if (endptr) *endptr = (char *)ps.end;
    if (ps.kind == FP_KIND_INF) {
        if (ps.oflow) errno = ERANGE; /* magnitude overflow (C23 7.24.1.7) */
        return ps.oflow ? overflow_result_d(mode, ps.sign)
                        : enc_double(ps.sign, 2, 0, 0);
    }
    if (ps.kind == FP_KIND_NAN) return make_nan(ps.sign);
    if (ps.kind == FP_KIND_ZERO_UF) {
        errno = ERANGE;
        return enc_double(ps.sign, 0, 0, 0);
    }
    code = round_frac(&ps.num, &ps.den, &fmt_double, ps.sign, mode, &expfield, &mant,
                      &inexact);
    if (finish_errno(code, expfield, inexact)) errno = ERANGE;
    if (code == 2) return overflow_result_d(mode, ps.sign);
    return enc_double(ps.sign, code, expfield, mant);
}

float strtof(const char *restrict nptr, char **restrict endptr) {
    fp_parse_t ps;
    int code, expfield = 0, inexact = 0, mode = current_round_mode();
    uint64_t mant = 0;
    parse_fp(nptr, &ps);
    if (endptr) *endptr = (char *)ps.end;
    if (ps.kind == FP_KIND_INF) {
        if (ps.oflow) errno = ERANGE; /* magnitude overflow (C23 7.24.1.7) */
        return ps.oflow ? overflow_result_f(mode, ps.sign)
                        : enc_float(ps.sign, 2, 0, 0);
    }
    if (ps.kind == FP_KIND_NAN) return make_nanf(ps.sign);
    if (ps.kind == FP_KIND_ZERO_UF) {
        errno = ERANGE;
        return enc_float(ps.sign, 0, 0, 0);
    }
    code = round_frac(&ps.num, &ps.den, &fmt_float, ps.sign, mode, &expfield, &mant,
                      &inexact);
    if (finish_errno(code, expfield, inexact)) errno = ERANGE;
    if (code == 2) return overflow_result_f(mode, ps.sign);
    return enc_float(ps.sign, code, expfield, (uint32_t)mant);
}

long double strtold(const char *restrict nptr, char **restrict endptr) {
    fp_parse_t ps;
    int code, expfield = 0, inexact = 0, mode = current_round_mode();
    uint64_t mant = 0;
    parse_fp(nptr, &ps);
    if (endptr) *endptr = (char *)ps.end;
    if (ps.kind == FP_KIND_INF) {
        if (ps.oflow) errno = ERANGE; /* magnitude overflow (C23 7.24.1.7) */
        return ps.oflow ? overflow_result_l(mode, ps.sign)
                        : enc_ld(ps.sign, 2, 0, 0);
    }
    if (ps.kind == FP_KIND_NAN) return make_nanl(ps.sign);
    if (ps.kind == FP_KIND_ZERO_UF) {
        errno = ERANGE;
        return enc_ld(ps.sign, 0, 0, 0);
    }
    code = round_frac(&ps.num, &ps.den, &fmt_ld, ps.sign, mode, &expfield, &mant,
                      &inexact);
    if (finish_errno(code, expfield, inexact)) errno = ERANGE;
    if (code == 2) return overflow_result_l(mode, ps.sign);
    return enc_ld(ps.sign, code, expfield, mant);
}

double atof(const char *nptr) {
    return strtod(nptr, (char **)0);
}
