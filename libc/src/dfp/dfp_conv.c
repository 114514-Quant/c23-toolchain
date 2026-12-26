/* dfp_conv.c — conversions between the three BID widths, integers and the
 * binary floating types.
 *
 * Width<->width: widening is exact; narrowing rounds once through the
 * generic decimal core (dfp_round), so inexact/overflow/underflow flags
 * match the arithmetic paths.  Specials map sign-preserving to the
 * canonical qNaN / infinity of the target width; a signaling NaN input
 * raises FE_INVALID and quiets.
 *
 * Decimal->binary rounds the exact decimal value to the target binary
 * format under the thread-local decimal rounding mode (so tests can drive
 * every directed mode deterministically); binary->decimal is exact
 * arithmetic on the binary significand (M * 2^k, and M * 2^k =
 * M * 5^-k * 10^k for negative k) followed by one decimal rounding.
 */
#include <stdint.h>
#include <fenv.h>
#include "dfp_core.h"

/* ---- specials helpers ---------------------------------------------------- */

static uint32_t sp32(int sign, int cls)
{
	if (cls == 2) return (sign ? 0x80000000u : 0u) | 0x78000000u;
	return (sign ? 0x80000000u : 0u) | 0x7c000000u;
}

static uint64_t sp64(int sign, int cls)
{
	if (cls == 2)
		return (sign ? 0x8000000000000000ull : 0ull) | 0x7800000000000000ull;
	return (sign ? 0x8000000000000000ull : 0ull) | 0x7c00000000000000ull;
}

static void sp128(int sign, int cls, uint64_t *lo, uint64_t *hi)
{
	*lo = 0;
	*hi = (sign ? 0x8000000000000000ull : 0ull) |
	      (cls == 2 ? 0x7800000000000000ull : 0x7c00000000000000ull);
}

static int64_t neg_i64(uint64_t uv)   /* requires uv <= 2^63 */
{
	return (int64_t)(0ull - uv);
}

static uint64_t neg_u64(int64_t v)
{
	return v < 0 ? 0ull - (uint64_t)v : (uint64_t)v;
}

/* ---- decimal width <-> decimal width ------------------------------------- */

/* round the finite decoded value (sign, m, exp) into pm's width */
static void conv_fin(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp,
                     int *cls, dfp_bn_t *om, long long *oexp, int *flags)
{
	dfp_round(pm, sign, m, exp, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, cls, om, oexp, flags);
}

static uint32_t conv32(int scls, int sign, const dfp_bn_t *m, long long exp, int *flags)
{
	int cls;
	dfp_bn_t om;
	long long oexp;

	if (scls >= 3) {
		if (scls == 4) *flags |= FE_INVALID;
		return sp32(sign, 3);
	}
	if (scls == 2) return sp32(sign, 2);
	conv_fin(&dfp_p32, sign, m, exp, &cls, &om, &oexp, flags);
	if (cls == 2) return sp32(sign, 2);
	return dfp_pack32(&dfp_p32, sign, &om, oexp);
}

static uint64_t conv64(int scls, int sign, const dfp_bn_t *m, long long exp, int *flags)
{
	int cls;
	dfp_bn_t om;
	long long oexp;

	if (scls >= 3) {
		if (scls == 4) *flags |= FE_INVALID;
		return sp64(sign, 3);
	}
	if (scls == 2) return sp64(sign, 2);
	conv_fin(&dfp_p64, sign, m, exp, &cls, &om, &oexp, flags);
	if (cls == 2) return sp64(sign, 2);
	return dfp_pack64(&dfp_p64, sign, &om, oexp);
}

static void conv128(int scls, int sign, const dfp_bn_t *m, long long exp, int *flags,
                    uint64_t *lo, uint64_t *hi)
{
	int cls;
	dfp_bn_t om;
	long long oexp;

	if (scls >= 3) {
		if (scls == 4) *flags |= FE_INVALID;
		sp128(sign, 3, lo, hi);
		return;
	}
	if (scls == 2) { sp128(sign, 2, lo, hi); return; }
	conv_fin(&dfp_p128, sign, m, exp, &cls, &om, &oexp, flags);
	if (cls == 2) { sp128(sign, 2, lo, hi); return; }
	dfp_pack128(&dfp_p128, sign, &om, oexp, lo, hi);
}

uint32_t __c23_bid64_to_bid32(uint64_t a)
{
	int sign, cls, can, fl = 0;
	dfp_bn_t m;
	long long exp;

	dfp_decode64(&dfp_p64, a, &sign, &m, &exp, &cls, &can);
	{
		uint32_t r = conv32(cls, sign, &m, exp, &fl);
		if (fl) feraiseexcept(fl);
		return r;
	}
}

uint32_t __c23_bid128_to_bid32(const __c23_bid128_t *a)
{
	int sign, cls, can, fl = 0;
	dfp_bn_t m;
	long long exp;

	dfp_decode128(&dfp_p128, a->lo, a->hi, &sign, &m, &exp, &cls, &can);
	{
		uint32_t r = conv32(cls, sign, &m, exp, &fl);
		if (fl) feraiseexcept(fl);
		return r;
	}
}

uint64_t __c23_bid32_to_bid64(uint32_t a)
{
	int sign, cls, can, fl = 0;
	dfp_bn_t m;
	long long exp;

	dfp_decode32(&dfp_p32, a, &sign, &m, &exp, &cls, &can);
	{
		uint64_t r = conv64(cls, sign, &m, exp, &fl);
		if (fl) feraiseexcept(fl);
		return r;
	}
}

uint64_t __c23_bid128_to_bid64(const __c23_bid128_t *a)
{
	int sign, cls, can, fl = 0;
	dfp_bn_t m;
	long long exp;

	dfp_decode128(&dfp_p128, a->lo, a->hi, &sign, &m, &exp, &cls, &can);
	{
		uint64_t r = conv64(cls, sign, &m, exp, &fl);
		if (fl) feraiseexcept(fl);
		return r;
	}
}

void __c23_bid32_to_bid128(__c23_bid128_t *out, uint32_t a)
{
	int sign, cls, can, fl = 0;
	dfp_bn_t m;
	long long exp;

	dfp_decode32(&dfp_p32, a, &sign, &m, &exp, &cls, &can);
	conv128(cls, sign, &m, exp, &fl, &out->lo, &out->hi);
	if (fl) feraiseexcept(fl);
}

void __c23_bid64_to_bid128(__c23_bid128_t *out, uint64_t a)
{
	int sign, cls, can, fl = 0;
	dfp_bn_t m;
	long long exp;

	dfp_decode64(&dfp_p64, a, &sign, &m, &exp, &cls, &can);
	conv128(cls, sign, &m, exp, &fl, &out->lo, &out->hi);
	if (fl) feraiseexcept(fl);
}


/* ---- decode helpers ---- */

static void dec32(uint32_t w, int *sign, dfp_bn_t *m, long long *exp, int *cls)
{
	int can;
	dfp_decode32(&dfp_p32, w, sign, m, exp, cls, &can);
}

static void dec64(uint64_t w, int *sign, dfp_bn_t *m, long long *exp, int *cls)
{
	int can;
	dfp_decode64(&dfp_p64, w, sign, m, exp, cls, &can);
}

static void dec128(const __c23_bid128_t *a, int *sign, dfp_bn_t *m, long long *exp, int *cls)
{
	int can;
	dfp_decode128(&dfp_p128, a->lo, a->hi, sign, m, exp, cls, &can);
}

/* ---- integer -> decimal ---- */

static uint32_t int_to_b32(int sign, uint64_t v, int *flags)
{
	dfp_bn_t m, om;
	int cls;
	long long oexp;

	dfp_bn_set_u64(&m, v);
	if (dfp_bn_digits(&m) <= dfp_p32.p)
		return dfp_pack32(&dfp_p32, sign, &m, 0);
	dfp_round(&dfp_p32, sign, &m, 0, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, &cls, &om, &oexp, flags);
	if (cls == 3) return sp32(sign, 3);
	if (cls == 2) return sp32(sign, 2);
	return dfp_pack32(&dfp_p32, sign, &om, oexp);
}

static uint64_t int_to_b64(int sign, uint64_t v, int *flags)
{
	dfp_bn_t m, om;
	int cls;
	long long oexp;

	dfp_bn_set_u64(&m, v);
	if (dfp_bn_digits(&m) <= dfp_p64.p)
		return dfp_pack64(&dfp_p64, sign, &m, 0);
	dfp_round(&dfp_p64, sign, &m, 0, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, &cls, &om, &oexp, flags);
	if (cls == 3) return sp64(sign, 3);
	if (cls == 2) return sp64(sign, 2);
	return dfp_pack64(&dfp_p64, sign, &om, oexp);
}

static void int_to_b128(int sign, uint64_t v, uint64_t *lo, uint64_t *hi)
{
	dfp_bn_t m;

	dfp_bn_set_u64(&m, v);
	dfp_pack128(&dfp_p128, sign, &m, 0, lo, hi);
}

uint32_t __c23_bid32_from_i64(int64_t v)
{
	int fl = 0;
	uint32_t r = int_to_b32(v < 0, neg_u64(v), &fl);
	if (fl) feraiseexcept(fl);
	return r;
}

uint32_t __c23_bid32_from_u64(uint64_t v)
{
	int fl = 0;
	uint32_t r = int_to_b32(0, v, &fl);
	if (fl) feraiseexcept(fl);
	return r;
}

uint64_t __c23_bid64_from_i64(int64_t v)
{
	int fl = 0;
	uint64_t r = int_to_b64(v < 0, neg_u64(v), &fl);
	if (fl) feraiseexcept(fl);
	return r;
}

uint64_t __c23_bid64_from_u64(uint64_t v)
{
	int fl = 0;
	uint64_t r = int_to_b64(0, v, &fl);
	if (fl) feraiseexcept(fl);
	return r;
}

void __c23_bid128_from_i64(__c23_bid128_t *out, int64_t v)
{
	int_to_b128(v < 0, neg_u64(v), &out->lo, &out->hi);
}

void __c23_bid128_from_u64(__c23_bid128_t *out, uint64_t v)
{
	int_to_b128(0, v, &out->lo, &out->hi);
}

/* ---- decimal -> integer (truncate toward zero) ---- */

static int to_int_core(const dfp_bn_t *m, long long exp, uint64_t *out)
{
	dfp_bn_t x, d10, rr;

	if (exp >= 0) {
		dfp_bn_copy(&x, m);
		if (exp) dfp_bn_mul_pow10(&x, &x, (int)exp);
	} else {
		dfp_bn_pow10(&d10, (int)(-exp));
		dfp_bn_divmod(&x, &rr, m, &d10);
	}
	{
		dfp_bn_t lim;
		dfp_bn_set_u64(&lim, 0xffffffffffffffffull);
		if (dfp_bn_cmp(&x, &lim) > 0) return -1;
	}
	*out = dfp_bn_get_u64(&x);
	return 0;
}

static int64_t dec_to_i64(const dfp_bn_t *m, long long exp, int sign)
{
	uint64_t uv;
	if (to_int_core(m, exp, &uv)) { feraiseexcept(FE_INVALID); return 0; }
	if (sign) {
		if (uv > 0x8000000000000000ull) { feraiseexcept(FE_INVALID); return 0; }
		return neg_i64(uv);
	}
	if (uv > 0x7fffffffffffffffull) { feraiseexcept(FE_INVALID); return 0; }
	return (int64_t)uv;
}

static uint64_t dec_to_u64(const dfp_bn_t *m, long long exp, int sign)
{
	uint64_t uv;
	if (to_int_core(m, exp, &uv)) { feraiseexcept(FE_INVALID); return 0; }
	if (uv > 0xffffffffffffffffull) { feraiseexcept(FE_INVALID); return 0; }
	if (sign && uv) { feraiseexcept(FE_INVALID); return 0; }
	return uv;
}

int64_t __c23_bid32_to_i64(uint32_t a)
{
	int sign, cls;
	dfp_bn_t m;
	long long exp;
	dec32(a, &sign, &m, &exp, &cls);
	if (cls >= 2) { feraiseexcept(FE_INVALID); return 0; }
	return dec_to_i64(&m, exp, sign);
}

uint64_t __c23_bid32_to_u64(uint32_t a)
{
	int sign, cls;
	dfp_bn_t m;
	long long exp;
	dec32(a, &sign, &m, &exp, &cls);
	if (cls >= 2) { feraiseexcept(FE_INVALID); return 0; }
	return dec_to_u64(&m, exp, sign);
}

int64_t __c23_bid64_to_i64(uint64_t a)
{
	int sign, cls;
	dfp_bn_t m;
	long long exp;
	dec64(a, &sign, &m, &exp, &cls);
	if (cls >= 2) { feraiseexcept(FE_INVALID); return 0; }
	return dec_to_i64(&m, exp, sign);
}

uint64_t __c23_bid64_to_u64(uint64_t a)
{
	int sign, cls;
	dfp_bn_t m;
	long long exp;
	dec64(a, &sign, &m, &exp, &cls);
	if (cls >= 2) { feraiseexcept(FE_INVALID); return 0; }
	return dec_to_u64(&m, exp, sign);
}

long long __c23_bid128_to_i64(const __c23_bid128_t *a)
{
	int sign, cls;
	dfp_bn_t m;
	long long exp;
	dec128(a, &sign, &m, &exp, &cls);
	if (cls >= 2) { feraiseexcept(FE_INVALID); return 0; }
	return dec_to_i64(&m, exp, sign);
}

unsigned long long __c23_bid128_to_u64(const __c23_bid128_t *a)
{
	int sign, cls;
	dfp_bn_t m;
	long long exp;
	dec128(a, &sign, &m, &exp, &cls);
	if (cls >= 2) { feraiseexcept(FE_INVALID); return 0; }
	return dec_to_u64(&m, exp, sign);
}

/* ---- binary <-> decimal -------------------------------------------------- */

struct bin_params {
	int n;          /* significand bits incl. implicit bit */
	int mant_bits;  /* mantissa field width */
	int implicit;   /* implicit integer bit */
	int bias;
	int emin;
	int emax;
};

static const struct bin_params f32p = { 24, 23, 1, 127, -126, 127 };
static const struct bin_params f64p = { 53, 52, 1, 1023, -1022, 1023 };
static const struct bin_params f80p = { 64, 64, 0, 16383, -16382, 16383 };

/* 5^k (k >= 0) by binary exponentiation */
static void dfp_bn_pow5(dfp_bn_t *r, int k)
{
	dfp_bn_t base, t;

	dfp_bn_set_u32(r, 1);
	dfp_bn_set_u32(&base, 5);
	while (k > 0) {
		if (k & 1) {
			dfp_bn_mul(&t, r, &base);
			dfp_bn_copy(r, &t);
		}
		k >>= 1;
		if (k) {
			dfp_bn_mul(&t, &base, &base);
			dfp_bn_copy(&base, &t);
		}
	}
}

/* exact M * 2^k as a decimal value, then one decimal rounding */
static void bin_to_dec(const dfp_params_t *pm, int sign, uint64_t M, long long k,
                       int *ocls, dfp_bn_t *om, long long *oexp, int *flags)
{
	dfp_bn_t C, T, p5;
	long long E;

	if (k >= 0) {
		dfp_bn_set_u64(&T, M);
		dfp_bn_shl(&C, &T, (int)k);
		E = 0;
	} else {
		dfp_bn_pow5(&p5, (int)(-k));
		dfp_bn_set_u64(&T, M);
		dfp_bn_mul(&C, &T, &p5);
		E = k;
	}
	dfp_round(pm, sign, &C, E, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, ocls, om, oexp, flags);
	/* exact conversions keep the ideal exponent: strip trailing zeros, but
	 * never past exponent 0 (IEEE 754-2008 5.5.2 convertFromBinary) */
	if (*ocls == 1 && !(*flags & FE_INEXACT)) {
		while (*oexp < 0 && om->n > 0) {
			dfp_bn_t t;
			uint32_t rem;
			rem = dfp_bn_divrem_u32(&t, om, 10u);
			if (rem) break;
			*om = t;
			(*oexp)++;
		}
	}
}

static int inc_p(int mode, int sign, int guard, int sticky, uint64_t mv)
{
	switch (mode) {
	case 0: return guard && (sticky || (mv & 1u));
	case 4: return guard;
	case 1: return sign && (guard || sticky);
	case 2: return !sign && (guard || sticky);
	default: return 0;
	}
}

/* decimal (sign, C, E) -> binary significand; returns 0 zero, 1 finite, 2 inf */
static int bin_from_dec(const struct bin_params *bp, int sign, const dfp_bn_t *C, long long E,
                        int *expf, uint64_t *mant, int *flags)
{
	int mode = dfp_roundmode();
	dfp_bn_t q, d10, rr;
	long long k, S;
	int sticky = 0, st2, n1 = bp->n + 1, nb;

	*mant = 0;
	if (dfp_bn_is_zero(C)) return 0;
	if (E >= 0) {
		dfp_bn_mul_pow10(&q, C, (int)E);
		k = 0;
	} else {
		dfp_bn_pow10(&d10, (int)(-E));
		dfp_bn_copy(&q, C);
		S = (long long)bp->n + 3 + ((-E) * 33323LL) / 10000LL - dfp_bn_bitlen(C);
		if (S >= 0) {
			if (S) dfp_bn_shl(&q, &q, (int)S);
		} else {
			dfp_bn_shr(&q, &q, (int)(-S), &st2);
			if (st2) sticky = 1;
		}
		dfp_bn_divmod(&q, &rr, &q, &d10);
		if (!dfp_bn_is_zero(&rr)) sticky = 1;
		k = -S;
	}
	nb = dfp_bn_bitlen(&q);
	if (nb > n1) {
		dfp_bn_shr(&q, &q, nb - n1, &st2);
		if (st2) sticky = 1;
		k += nb - n1;   /* value = q * 2^k must track the right shift */
	} else {
		dfp_bn_shl(&q, &q, n1 - nb);
		k -= n1 - nb;
	}
	{
		long long e_unb = k + bp->n;
		if (e_unb > bp->emax) {
			*flags |= FE_INEXACT | FE_OVERFLOW;
			if (mode == 0 || mode == 4) return 2;
			*expf = bp->emax + bp->bias;
			*mant = bp->mant_bits >= 64 ? 0xffffffffffffffffull
			                            : ((1ull << bp->mant_bits) - 1);
			return 1;
		}
		if (e_unb >= bp->emin) {
			int guard = q.n ? (int)(q.d[0] & 1u) : 0;
			uint64_t mv;
			dfp_bn_shr(&q, &q, 1, &st2);
			mv = q.n ? dfp_bn_get_u64(&q) : 0;
			if (guard && inc_p(mode, sign, guard, sticky, mv)) {
				mv += 1;
				if (bp->n == 64 ? mv == 0 : mv == (1ull << bp->n)) {
					mv = 1ull << (bp->n - 1);
					e_unb++;
				}
			}
			*expf = (int)(e_unb + bp->bias);
			*mant = bp->implicit ? mv - (1ull << (bp->n - 1)) : mv;
			return 1;
		}
		{
			long long sh = (long long)bp->emin - bp->n + 1 - k;
			int guard;
			uint64_t mv;
			if (sh > 1) {
				dfp_bn_shr(&q, &q, (int)(sh - 1), &st2);
				if (st2) sticky = 1;
			}
			guard = q.n ? (int)(q.d[0] & 1u) : 0;
			dfp_bn_shr(&q, &q, 1, &st2);
			mv = q.n ? dfp_bn_get_u64(&q) : 0;
			if (guard && inc_p(mode, sign, guard, sticky, mv)) { mv += 1; }
			if (mv == 0) {
				if (guard || sticky) *flags |= FE_INEXACT | FE_UNDERFLOW;
				return 0;
			}
			if (mv >= 1ull << (bp->n - 1)) {
				*expf = bp->emin + bp->bias;
				*mant = bp->implicit ? mv - (1ull << (bp->n - 1)) : mv;
				return 1;
			}
			*expf = 0;
			*mant = mv;
			if (guard || sticky) *flags |= FE_INEXACT | FE_UNDERFLOW;
			return 1;
		}
	}
}

/* ---- binary decode helpers ---------------------------------------------- */

static void f32_bits(float f, int *sign, int *cls, uint64_t *M, long long *k)
{
	union { float f; uint32_t u; } cv;
	uint32_t ex, fr;

	cv.f = f;
	*sign = (int)(cv.u >> 31);
	ex = (cv.u >> 23) & 0xffu;
	fr = cv.u & 0x7fffffu;
	if (ex == 0xffu) {
		*cls = fr ? ((fr & 0x400000u) ? 3 : 4) : 2;
		*M = fr;
		*k = 0;
	} else if (ex == 0) {
		if (fr == 0) { *cls = 0; *M = 0; *k = 0; }
		else { *cls = 1; *M = fr; *k = -149; }
	} else {
		*cls = 1;
		*M = fr | 0x800000u;
		*k = (long long)ex - 150;
	}
}

static void f64_bits(double f, int *sign, int *cls, uint64_t *M, long long *k)
{
	union { double f; uint64_t u; } cv;
	uint64_t fr;
	unsigned ex;

	cv.f = f;
	*sign = (int)(cv.u >> 63);
	ex = (unsigned)((cv.u >> 52) & 0x7ffu);
	fr = cv.u & 0xfffffffffffffull;
	if (ex == 0x7ffu) {
		*cls = fr ? ((fr & (1ull << 51)) ? 3 : 4) : 2;
		*M = fr;
		*k = 0;
	} else if (ex == 0) {
		if (fr == 0) { *cls = 0; *M = 0; *k = 0; }
		else { *cls = 1; *M = fr; *k = -1074; }
	} else {
		*cls = 1;
		*M = fr | (1ull << 52);
		*k = (long long)ex - 1075;
	}
}

static void f80_bits(long double f, int *sign, int *cls, uint64_t *M, long long *k)
{
	union { struct { uint64_t lo; uint16_t hi; } b; long double f; } cv;
	unsigned ex;
	uint64_t mant;

	cv.f = f;
	*sign = (int)(cv.b.hi >> 15);
	ex = (unsigned)(cv.b.hi & 0x7fffu);
	mant = cv.b.lo;
	if (ex == 0x7fffu) {
		if (!(mant & 0x7fffffffffffffffull)) { *cls = 2; *M = 0; *k = 0; }
		else { *cls = (mant & (1ull << 62)) ? 3 : 4; *M = mant; *k = 0; }
	} else if (ex == 0) {
		if (mant == 0) { *cls = 0; *M = 0; *k = 0; }
		else { *cls = 1; *M = mant; *k = -16445; }
	} else {
		*cls = 1;
		*M = mant;
		*k = (long long)ex - 16446;
	}
}

/* decimal -> binary, then assemble the three float widths */

float __c23_bid32_to_f32(uint32_t a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { uint32_t u; float f; } cv;

	dec32(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.u = ((uint32_t)sign << 31) | (cls == 2 ? 0x7f800000u : 0x7fc00000u);
		return cv.f;
	}
	if (cls == 0) { cv.u = (uint32_t)sign << 31; return cv.f; }
	kind = bin_from_dec(&f32p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) cv.u = ((uint32_t)sign << 31) | 0x7f800000u;
	else if (kind == 0) cv.u = (uint32_t)sign << 31;
	else cv.u = ((uint32_t)sign << 31) | ((uint32_t)expf << 23) | (uint32_t)mant;
	return cv.f;
}

double __c23_bid64_to_f64(uint64_t a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { uint64_t u; double f; } cv;

	dec64(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.u = ((uint64_t)sign << 63) | (cls == 2 ? 0x7ff0000000000000ull
		                                          : 0x7ff8000000000000ull);
		return cv.f;
	}
	if (cls == 0) { cv.u = (uint64_t)sign << 63; return cv.f; }
	kind = bin_from_dec(&f64p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) cv.u = ((uint64_t)sign << 63) | 0x7ff0000000000000ull;
	else if (kind == 0) cv.u = (uint64_t)sign << 63;
	else cv.u = ((uint64_t)sign << 63) | ((uint64_t)expf << 52) | mant;
	return cv.f;
}

long double __c23_bid128_to_f80(const __c23_bid128_t *a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { struct { uint64_t lo; uint16_t hi; } b; long double f; } cv;

	dec128(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.b.lo = cls == 2 ? 0x8000000000000000ull : 0xc000000000000000ull;
		cv.b.hi = (uint16_t)((sign << 15) | 0x7fffu);
		return cv.f;
	}
	if (cls == 0) { cv.b.lo = 0; cv.b.hi = (uint16_t)(sign << 15); return cv.f; }
	kind = bin_from_dec(&f80p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) { cv.b.lo = 0x8000000000000000ull; cv.b.hi = (uint16_t)((sign << 15) | 0x7fffu); }
	else if (kind == 0) { cv.b.lo = 0; cv.b.hi = (uint16_t)(sign << 15); }
	else { cv.b.lo = mant; cv.b.hi = (uint16_t)((sign << 15) | expf); }
	return cv.f;
}

/* ---- binary -> decimal --------------------------------------------------- */

static void from_bin_core(const dfp_params_t *pm, int sign, int cls, uint64_t M, long long k,
                          int *ocls, dfp_bn_t *om, long long *oexp, int *flags)
{
	if (cls >= 2) {
		if (cls == 4) *flags |= FE_INVALID;
		*ocls = (cls == 2) ? 2 : 3;
		return;
	}
	if (cls == 0) { *ocls = 0; dfp_bn_zero(om); *oexp = 0; return; }
	bin_to_dec(pm, sign, M, k, ocls, om, oexp, flags);
}

uint32_t __c23_bid32_from_f32(float f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f32_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p32, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) return sp32(sign, 2);
	if (ocls >= 3) return sp32(sign, 3);
	return dfp_pack32(&dfp_p32, sign, &om, oexp);
}

uint32_t __c23_bid32_from_f64(double f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f64_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p32, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) return sp32(sign, 2);
	if (ocls >= 3) return sp32(sign, 3);
	return dfp_pack32(&dfp_p32, sign, &om, oexp);
}

uint32_t __c23_bid32_from_f80(long double f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f80_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p32, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) return sp32(sign, 2);
	if (ocls >= 3) return sp32(sign, 3);
	return dfp_pack32(&dfp_p32, sign, &om, oexp);
}

uint64_t __c23_bid64_from_f32(float f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f32_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p64, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) return sp64(sign, 2);
	if (ocls >= 3) return sp64(sign, 3);
	return dfp_pack64(&dfp_p64, sign, &om, oexp);
}

uint64_t __c23_bid64_from_f64(double f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f64_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p64, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) return sp64(sign, 2);
	if (ocls >= 3) return sp64(sign, 3);
	return dfp_pack64(&dfp_p64, sign, &om, oexp);
}

uint64_t __c23_bid64_from_f80(long double f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f80_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p64, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) return sp64(sign, 2);
	if (ocls >= 3) return sp64(sign, 3);
	return dfp_pack64(&dfp_p64, sign, &om, oexp);
}

void __c23_bid128_from_f32(__c23_bid128_t *out, float f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;
	uint64_t lo, hi;

	f32_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p128, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) { sp128(sign, 2, &lo, &hi); }
	else if (ocls >= 3) { sp128(sign, 3, &lo, &hi); }
	else { dfp_pack128(&dfp_p128, sign, &om, oexp, &lo, &hi); }
	out->lo = lo;
	out->hi = hi;
}

void __c23_bid128_from_f64(__c23_bid128_t *out, double f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t lo, hi;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;

	f64_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p128, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) { sp128(sign, 2, &lo, &hi); }
	else if (ocls >= 3) { sp128(sign, 3, &lo, &hi); }
	else { dfp_pack128(&dfp_p128, sign, &om, oexp, &lo, &hi); }
	out->lo = lo;
	out->hi = hi;
}

void __c23_bid128_from_f80(__c23_bid128_t *out, long double f)
{
	int sign, cls, fl = 0, ocls;
	uint64_t M;
	long long k;
	dfp_bn_t om;
	long long oexp;
	uint64_t lo, hi;

	f80_bits(f, &sign, &cls, &M, &k);
	from_bin_core(&dfp_p128, sign, cls, M, k, &ocls, &om, &oexp, &fl);
	if (fl) feraiseexcept(fl);
	if (ocls == 2) { sp128(sign, 2, &lo, &hi); }
	else if (ocls >= 3) { sp128(sign, 3, &lo, &hi); }
	else { dfp_pack128(&dfp_p128, sign, &om, oexp, &lo, &hi); }
	out->lo = lo;
	out->hi = hi;
}

float __c23_bid64_to_f32(__c23_bid64_t a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { uint32_t u; float f; } cv;

	dec64(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.u = ((uint32_t)sign << 31) | (cls == 2 ? 0x7f800000u : 0x7fc00000u);
		return cv.f;
	}
	if (cls == 0) { cv.u = (uint32_t)sign << 31; return cv.f; }
	kind = bin_from_dec(&f32p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) cv.u = ((uint32_t)sign << 31) | 0x7f800000u;
	else if (kind == 0) cv.u = (uint32_t)sign << 31;
	else cv.u = ((uint32_t)sign << 31) | ((uint32_t)expf << 23) | (uint32_t)mant;
	return cv.f;
}

long double __c23_bid32_to_f80(__c23_bid32_t a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { struct { uint64_t lo; uint16_t hi; } b; long double f; } cv;

	dec32(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.b.lo = cls == 2 ? 0x8000000000000000ull : 0xc000000000000000ull;
		cv.b.hi = (uint16_t)((sign << 15) | 0x7fffu);
		return cv.f;
	}
	if (cls == 0) { cv.b.lo = 0; cv.b.hi = (uint16_t)(sign << 15); return cv.f; }
	kind = bin_from_dec(&f80p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) { cv.b.lo = 0x8000000000000000ull; cv.b.hi = (uint16_t)((sign << 15) | 0x7fffu); }
	else if (kind == 0) { cv.b.lo = 0; cv.b.hi = (uint16_t)(sign << 15); }
	else cv.b.lo = mant, cv.b.hi = (uint16_t)((sign << 15) | expf);
	return cv.f;
}

long double __c23_bid64_to_f80(__c23_bid64_t a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { struct { uint64_t lo; uint16_t hi; } b; long double f; } cv;

	dec64(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.b.lo = cls == 2 ? 0x8000000000000000ull : 0xc000000000000000ull;
		cv.b.hi = (uint16_t)((sign << 15) | 0x7fffu);
		return cv.f;
	}
	if (cls == 0) { cv.b.lo = 0; cv.b.hi = (uint16_t)(sign << 15); return 0.0L; }
	kind = bin_from_dec(&f80p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) { cv.b.lo = 0x8000000000000000ull; cv.b.hi = (uint16_t)((sign << 15) | 0x7fffu); }
	else if (kind == 0) { cv.b.lo = 0; cv.b.hi = (uint16_t)(sign << 15); }
	else cv.b.lo = mant, cv.b.hi = (uint16_t)((sign << 15) | expf);
	return cv.f;
}

double __c23_bid128_to_f64(const __c23_bid128_t *a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { uint64_t u; double f; } cv;

	dec128(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.u = ((uint64_t)sign << 63) | (cls == 2 ? 0x7ff0000000000000ull
		                                          : 0x7ff8000000000000ull);
		return cv.f;
	}
	if (cls == 0) { cv.u = (uint64_t)sign << 63; return cv.f; }
	kind = bin_from_dec(&f64p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) cv.u = ((uint64_t)sign << 63) | 0x7ff0000000000000ull;
	else if (kind == 0) cv.u = (uint64_t)sign << 63;
	else cv.u = ((uint64_t)sign << 63) | ((uint64_t)expf << 52) | mant;
	return cv.f;
}

float __c23_bid128_to_f32(const __c23_bid128_t *a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { uint32_t u; float f; } cv;

	dec128(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.u = ((uint32_t)sign << 31) | (cls == 2 ? 0x7f800000u : 0x7fc00000u);
		return cv.f;
	}
	if (cls == 0) { cv.u = (uint32_t)sign << 31; return cv.f; }
	kind = bin_from_dec(&f32p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) cv.u = ((uint32_t)sign << 31) | 0x7f800000u;
	else if (kind == 0) cv.u = (uint32_t)sign << 31;
	else cv.u = ((uint32_t)sign << 31) | ((uint32_t)expf << 23) | (uint32_t)mant;
	return cv.f;
}


double __c23_bid32_to_f64(__c23_bid32_t a)
{
	int sign, cls, fl = 0, kind, expf;
	uint64_t mant;
	dfp_bn_t m;
	long long exp;
	union { uint64_t u; double f; } cv;

	dec32(a, &sign, &m, &exp, &cls);
	if (cls >= 2) {
		if (cls == 4) fl = FE_INVALID;
		if (fl) feraiseexcept(fl);
		cv.u = ((uint64_t)sign << 63) | (cls == 2 ? 0x7ff0000000000000ull
		                                          : 0x7ff8000000000000ull);
		return cv.f;
	}
	kind = bin_from_dec(&f64p, sign, &m, exp, &expf, &mant, &fl);
	if (fl) feraiseexcept(fl);
	if (kind == 2) cv.u = ((uint64_t)sign << 63) | 0x7ff0000000000000ull;
	else if (kind == 0) cv.u = (uint64_t)sign << 63;
	else cv.u = ((uint64_t)sign << 63) | ((uint64_t)expf << 52) | mant;
	return cv.f;
}
