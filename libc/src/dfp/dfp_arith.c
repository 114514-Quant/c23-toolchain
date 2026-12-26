/* dfp_arith.c — decimal add/sub/mul/div/fma, comparison and classification
 * for all three BID widths.  The generic cores operate on (sign, cls,
 * coefficient bignum, exponent) values; the per-width wrappers handle NaN
 * payload propagation at the bit level (bit-exact with libbid: the first
 * NaN operand is propagated, sNaNs are quieted and raise FE_INVALID).
 */
#include "dfp_core.h"
#include <fenv.h>

typedef struct {
	int sign;
	int cls;          /* 0 zero, 1 finite, 2 inf, 3 qnan (result) */
	dfp_bn_t m;
	long long exp;
} dfp_val_t;

/* ---- decode / encode helpers -------------------------------------------- */

static void dec_val32(dfp_val_t *v, uint32_t w)
{
	int can;
	dfp_decode32(&dfp_p32, w, &v->sign, &v->m, &v->exp, &v->cls, &can);
	if (v->cls >= 3)
		v->cls = 3;
}

static void dec_val64(dfp_val_t *v, uint64_t w)
{
	int can;
	dfp_decode64(&dfp_p64, w, &v->sign, &v->m, &v->exp, &v->cls, &can);
	if (v->cls >= 3)
		v->cls = 3;
}

static void dec_val128(dfp_val_t *v, uint64_t lo, uint64_t hi)
{
	int can;
	dfp_decode128(&dfp_p128, lo, hi, &v->sign, &v->m, &v->exp, &v->cls, &can);
	if (v->cls >= 3)
		v->cls = 3;
}

static uint32_t enc32(int sign, int cls, const dfp_bn_t *m, long long exp)
{
	if (cls == 2)
		return (sign ? 0x80000000u : 0u) | 0x78000000u;
	if (cls >= 3)
		return (sign ? 0x80000000u : 0u) | 0x7c000000u;
	return dfp_pack32(&dfp_p32, sign, m, exp);
}

static uint64_t enc64(int sign, int cls, const dfp_bn_t *m, long long exp)
{
	if (cls == 2)
		return (sign ? 0x8000000000000000ull : 0ull) | 0x7800000000000000ull;
	if (cls == 3)
		return (sign ? 0x8000000000000000ull : 0ull) | 0x7c00000000000000ull;
	return dfp_pack64(&dfp_p64, sign, m, exp);
}

static void enc128(int sign, int cls, const dfp_bn_t *m, long long exp,
                   uint64_t *lo, uint64_t *hi)
{
	if (cls == 2) {
		*hi = (sign ? 0x8000000000000000ull : 0ull) | 0x7800000000000000ull;
		*lo = 0;
	} else if (cls == 3) {
		*hi = (sign ? 0x8000000000000000ull : 0ull) | 0x7c00000000000000ull;
		*lo = 0;
	} else {
		dfp_pack128(&dfp_p128, sign, m, exp, lo, hi);
	}
}

/* ------------------------------------------------------------------ cores */

/* zero + nonzero: IEEE 754-2008 preferred exponent is min(e_zero, e_nonzero)
 * clamped to the encoding range; the nonzero coefficient is scaled to it */
static void add_zero_nonzero(const dfp_params_t *pm, const dfp_val_t *z,
                             const dfp_val_t *v, int *sign, int *cls,
                             dfp_bn_t *co, long long *exp)
{
	long long e0 = (z->exp < v->exp) ? z->exp : v->exp;
	long long adj = v->exp + (long long)dfp_bn_digits(&v->m) - 1;
	long long e_t = e0;
	int fl;
	dfp_bn_t M;

	if (e_t < DFP_ETINY(pm))
		e_t = DFP_ETINY(pm);
	if (adj - (pm->p - 1) > e_t)
		e_t = adj - (pm->p - 1);
	dfp_bn_copy(&M, &v->m);
	if (v->exp - e_t > 0)
		dfp_bn_mul_pow10(&M, &M, (int)(v->exp - e_t));
	dfp_round(pm, v->sign, &M, e_t, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, cls, co, exp, &fl);
	feraiseexcept(fl);
	*sign = v->sign;
}

/* both operands finite nonzero */
static void add_pairs(const dfp_params_t *pm, int s1, const dfp_bn_t *m1, long long e1,
                      int s2, const dfp_bn_t *m2, long long e2,
                      int *sign, int *cls, dfp_bn_t *m, long long *exp)
{
	int fl;

	if (e1 < e2) {
		const dfp_bn_t *tm = m1; m1 = m2; m2 = tm;
		int ts = s1; s1 = s2; s2 = ts;
		long long te = e1; e1 = e2; e2 = te;
	}
	{
		long long d = e1 - e2;
		int lim = dfp_bn_digits(m2) + pm->p + 2;

		if (s1 == s2) {
			if (d <= lim) {
				dfp_bn_t M;
				dfp_bn_copy(&M, m1);
				dfp_bn_mul_pow10(&M, &M, d);
				dfp_bn_add(&M, &M, m2);
				dfp_round(pm, s1, &M, e2, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, cls, m, exp, &fl);
				*sign = s1;
			} else {
				/* m2 is a tiny tail below m1's p-digit window:
				 * GCC extends m1 to p significant digits at
				 * e1 - (p - d1) and rounds the sum */
				int sh = pm->p - dfp_bn_digits(m1);
				long long ec = e1 - sh;
				int mode = dfp_roundmode();
				int dir = (s1 == s2) ? 1 : -1;
				dfp_bn_t M;

				dfp_bn_copy(&M, m1);
				if (sh > 0)
					dfp_bn_mul_pow10(&M, &M, sh);
				if ((mode == 2 && !s1) || (mode == 1 && s1)) {
					/* magnitude-ceil mode: a positive tiny
					 * tail still bumps the result */
					if (dir > 0) {
						dfp_bn_t one;
						dfp_bn_set_u32(&one, 1);
						dfp_bn_add(&M, &M, &one);
						dir = -1;
					}
				} else if (mode == 3 || (mode == 1 && !s1) ||
				           (mode == 2 && s1)) {
					/* magnitude-floor mode: a negative tiny
					 * tail still lowers the result */
					if (dir < 0) {
						dfp_bn_t one, p10m;
						dfp_bn_set_u32(&one, 1);
						dfp_bn_pow10(&p10m, pm->p - 1);
						if (dfp_bn_cmp(&M, &p10m) == 0) {
							/* M is a power of
							 * 10: the floor
							 * neighbour is
							 * 10^p-1 at ec-1 */
							dfp_bn_pow10(&M, pm->p);
							dfp_bn_sub(&M, &M, &one);
							ec--;
						} else {
							dfp_bn_sub(&M, &M, &one);
						}
						dir = 1;
					}
				}
				dfp_round(pm, s1, &M, ec, m2, 0, dir, cls, m, exp, &fl);
				*sign = s1;
			}
		} else {
			if (d <= lim) {
				dfp_bn_t M;
				dfp_bn_copy(&M, m1);
				dfp_bn_mul_pow10(&M, &M, d);
				if (dfp_bn_cmp(&M, m2) < 0) {
					dfp_bn_t t;
					dfp_bn_sub(&t, m2, &M);
					dfp_round(pm, s2, &t, e2, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, cls, m, exp, &fl);
					*sign = s2;
				} else {
					dfp_bn_sub(&M, &M, m2);
					if (dfp_bn_is_zero(&M))
						*sign = dfp_roundmode() == 1;
					else
						*sign = s1;
					dfp_round(pm, s1, &M, e2, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, cls, m, exp, &fl);
				}
			} else {
				/* |m1*10^e1| strictly dominates; m2 is a tiny
				 * negative tail — same extension as above */
				int sh = pm->p - dfp_bn_digits(m1);
				long long ec = e1 - sh;
				int mode = dfp_roundmode();
				int dir = -1;
				dfp_bn_t M;

				dfp_bn_copy(&M, m1);
				if (sh > 0)
					dfp_bn_mul_pow10(&M, &M, sh);
				if (mode == 3 || (mode == 1 && !s1) ||
				           (mode == 2 && s1)) {
					/* magnitude-floor mode: a negative tiny
					 * tail still lowers the result */
					dfp_bn_t one, p10m;
					dfp_bn_set_u32(&one, 1);
					dfp_bn_pow10(&p10m, pm->p - 1);
					if (dfp_bn_cmp(&M, &p10m) == 0) {
						/* M is a power of 10: the
						 * floor neighbour is
						 * 10^p-1 at ec-1 */
						dfp_bn_pow10(&M, pm->p);
						dfp_bn_sub(&M, &M, &one);
						ec--;
					} else {
						dfp_bn_sub(&M, &M, &one);
					}
					dir = 1;
				}
				dfp_round(pm, s1, &M, ec, m2, 0, dir, cls, m, exp, &fl);
				*sign = s1;
			}
		}
	}
	feraiseexcept(fl);
}

static void add_core(const dfp_params_t *pm, const dfp_val_t *a, const dfp_val_t *b,
                     int *sign, int *cls, dfp_bn_t *m, long long *exp)
{
	if (a->cls == 2 || b->cls == 2) {
		if (a->cls == 2 && b->cls == 2 && a->sign != b->sign) {
			feraiseexcept(FE_INVALID);
			*cls = 3;
			*sign = 0;
			return;
		}
		*cls = 2;
		*sign = (a->cls == 2) ? a->sign : b->sign;
		return;
	}
	if (a->cls == 0 && b->cls == 0) {
		int mode = dfp_roundmode();
		long long lo = DFP_ETINY(pm), hi = (long long)pm->emax - (pm->p - 1);
		*cls = 0;
		*sign = (a->sign == b->sign) ? a->sign : (mode == 1 ? 1 : 0);
		*exp = (a->exp < b->exp) ? a->exp : b->exp;
		if (*exp < lo) *exp = lo;
		if (*exp > hi) *exp = hi;
		dfp_bn_zero(m);
		return;
	}
	if (a->cls == 0) {
		add_zero_nonzero(pm, a, b, sign, cls, m, exp);
		return;
	}
	if (b->cls == 0) {
		add_zero_nonzero(pm, b, a, sign, cls, m, exp);
		return;
	}
	add_pairs(pm, a->sign, &a->m, a->exp, b->sign, &b->m, b->exp, sign, cls, m, exp);
}

static void mul_core(const dfp_params_t *pm, const dfp_val_t *a, const dfp_val_t *b,
                     int *sign, int *cls, dfp_bn_t *m, long long *exp)
{
	int sg = a->sign ^ b->sign;
	int fl;

	if (a->cls == 2 && b->cls == 2) {
		*cls = 2; *sign = sg;
		return;
	}
	if ((a->cls == 2 && b->cls == 0) || (b->cls == 2 && a->cls == 0)) {
		feraiseexcept(FE_INVALID);
		*cls = 3; *sign = 0;
		return;
	}
	if (a->cls == 2 || b->cls == 2) {
		*cls = 2; *sign = sg;
		return;
	}
	if (a->cls == 0 || b->cls == 0) {
		long long lo = DFP_ETINY(pm), hi = (long long)pm->emax - (pm->p - 1);
		long long e = a->exp + b->exp;
		if (e < lo) e = lo;
		if (e > hi) e = hi;
		*cls = 0; *sign = sg; *exp = e;
		dfp_bn_zero(m);
		return;
	}
	{
		dfp_bn_t M;
		dfp_bn_mul(&M, &a->m, &b->m);
		dfp_round(pm, sg, &M, a->exp + b->exp, (const dfp_bn_t *)0, (const dfp_bn_t *)0, 0, cls, m, exp, &fl);
		*sign = sg;
		feraiseexcept(fl);
	}
}

static void fma_core(const dfp_params_t *pm, const dfp_val_t *a, const dfp_val_t *b,
                     const dfp_val_t *c, int *sign, int *cls, dfp_bn_t *m, long long *exp)
{
	dfp_val_t prod;
	int sg = a->sign ^ b->sign;

	if ((a->cls == 2 && b->cls == 0) || (b->cls == 2 && a->cls == 0)) {
		feraiseexcept(FE_INVALID);
		*cls = 3; *sign = 0;
		return;
	}
	if (a->cls == 2 || b->cls == 2) {
		prod.cls = 2;
	} else if (a->cls == 0 || b->cls == 0) {
		long long lo = DFP_ETINY(pm), hi = (long long)pm->emax - (pm->p - 1);
		long long e = a->exp + b->exp;
		if (e < lo) e = lo;
		if (e > hi) e = hi;
		prod.cls = 0;
		prod.exp = e;
		dfp_bn_zero(&prod.m);
	} else {
		prod.cls = 1;
		prod.exp = a->exp + b->exp;
		dfp_bn_mul(&prod.m, &a->m, &b->m);
	}
	prod.sign = sg;
	add_core(pm, &prod, c, sign, cls, m, exp);
}

static void div_core(const dfp_params_t *pm, const dfp_val_t *a, const dfp_val_t *b,
                     int *cls_out, int *sign, dfp_bn_t *m, long long *exp)
{
	int sg = a->sign ^ b->sign;
	int cls = 0, fl = 0;
	long long e = 0;

	if (a->cls == 2 && b->cls == 2) {
		feraiseexcept(FE_INVALID);
		*cls_out = 3; *sign = 0;
		return;
	}
	if (a->cls == 2) {
		*cls_out = 2; *sign = sg;
		return;
	}
	if (b->cls == 2) {
		/* x / Inf = 0 at the smallest exponent (GCC/libbid) */
		e = DFP_ETINY(pm);
		goto zero_out;
	}
	if (a->cls == 0 && b->cls == 0) {
		feraiseexcept(FE_INVALID);
		*cls_out = 3; *sign = 0;
		return;
	}
	if (a->cls == 0) {
		e = (long long)a->exp - b->exp;
		goto zero_out;
	}
	if (b->cls == 0) {
		feraiseexcept(FE_DIVBYZERO);
		*cls_out = 2; *sign = sg;
		return;
	}
	{
		int d1 = dfp_bn_digits(&a->m), d2 = dfp_bn_digits(&b->m);
		int k = pm->p + 3 - d1 + d2;
		dfp_bn_t N, q, r;

		if (k < 0)
			k = 0;
		dfp_bn_copy(&N, &a->m);
		dfp_bn_mul_pow10(&N, &N, k);
		dfp_bn_divmod(&q, &r, &N, &b->m);
		dfp_round(pm, sg, &q, (long long)a->exp - b->exp - k, &r, &b->m, 0,
		          &cls, m, exp, &fl);
		*sign = sg;
		feraiseexcept(fl);
		*cls_out = cls;
		if (cls == 1 && !(fl & FE_INEXACT)) {
			/* exact quotient: strip trailing zeros toward the
			 * ideal exponent e1 - e2 */
			long long ideal = (long long)a->exp - b->exp;
			long long top = (long long)pm->emax - (pm->p - 1);
			while (*exp < ideal && *exp < top) {
				dfp_bn_t t;
				uint32_t rem = dfp_bn_divrem_u32(&t, m, 10u);
				if (rem)
					break;
				dfp_bn_copy(m, &t);
				(*exp)++;
			}
		}
		return;
	}
zero_out:
	if (e < DFP_ETINY(pm)) e = DFP_ETINY(pm);
	if (e > (long long)pm->emax - (pm->p - 1)) e = (long long)pm->emax - (pm->p - 1);
	*exp = e;
	*cls_out = 0;
	*sign = sg;
	dfp_bn_zero(m);
}

/* ---------------- NaN propagation helpers (bit level, per width) --------- */

static int b32_isnan_w(uint32_t w)
{
	return ((w >> 26) & 0x1fu) == 0x1fu;
}

static int b32_issnan_w(uint32_t w)
{
	return b32_isnan_w(w) && ((w >> 25) & 1u);
}

static int b64_isnan_w(uint64_t w)
{
	return ((w >> 58) & 0x1full) == 0x1full;
}

static int b64_issnan_w(uint64_t w)
{
	return b64_isnan_w(w) && ((w >> 57) & 1ull);
}

static int b128_isnan_w(uint64_t hi)
{
	return ((hi >> 58) & 0x1full) == 0x1full;
}

static int b128_issnan_w(uint64_t hi)
{
	return b128_isnan_w(hi) && ((hi >> 57) & 1ull);
}

/* first-NaN-operand propagation; returns the quieted NaN bits, 0 if none */
static uint32_t b32_nanprop(uint32_t a, uint32_t b, int *inv)
{
	if (b32_isnan_w(a)) {
		*inv = b32_issnan_w(a);
		return a & ~(1u << 25);
	}
	if (b32_isnan_w(b)) {
		*inv = b32_issnan_w(b);
		return b & ~(1u << 25);
	}
	*inv = 0;
	return 0;
}

static uint64_t b64_nanprop(uint64_t a, uint64_t b, int *inv)
{
	if (b64_isnan_w(a)) {
		*inv = b64_issnan_w(a);
		return a & ~(1ull << 57);
	}
	if (b64_isnan_w(b)) {
		*inv = b64_issnan_w(b);
		return b & ~(1ull << 57);
	}
	*inv = 0;
	return 0;
}

static void b128_nanprop(uint64_t alo, uint64_t ahi, uint64_t blo, uint64_t bhi,
                         int *inv, uint64_t *qlo, uint64_t *qhi)
{
	if (b128_isnan_w(ahi)) {
		*inv = b128_issnan_w(ahi);
		*qhi = ahi & ~(1ull << 57);
		*qlo = alo;
		return;
	}
	if (b128_isnan_w(bhi)) {
		*inv = b128_issnan_w(bhi);
		*qhi = bhi & ~(1ull << 57);
		*qlo = blo;
		return;
	}
	*inv = 0;
	*qlo = 0;
	*qhi = 0;
}

/* ---------------- bid32 arithmetic ---------------- */

__c23_bid32_t __c23_bid32_add(__c23_bid32_t a, __c23_bid32_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t m;
	long long exp;
	uint32_t nw = b32_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val32(&x, a);
	dec_val32(&y, b);
	add_core(&dfp_p32, &x, &y, &sign, &cls, &m, &exp);
	return enc32(sign, cls, &m, exp);
}

__c23_bid32_t __c23_bid32_sub(__c23_bid32_t a, __c23_bid32_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t m;
	long long exp;
	uint32_t nw = b32_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val32(&x, a);
	dec_val32(&y, b);
	y.sign ^= 1;
	add_core(&dfp_p32, &x, &y, &sign, &cls, &m, &exp);
	return enc32(sign, cls, &m, exp);
}

uint32_t __c23_bid32_mul(uint32_t a, uint32_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint32_t nw = b32_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val32(&x, a);
	dec_val32(&y, b);
	mul_core(&dfp_p32, &x, &y, &sign, &cls, &v, &exp);
	return enc32(sign, cls, &v, exp);
}

uint32_t __c23_bid32_div(uint32_t a, uint32_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint32_t nw = b32_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val32(&x, a);
	dec_val32(&y, b);
	div_core(&dfp_p32, &x, &y, &cls, &sign, &v, &exp);
	return enc32(sign, cls, &v, exp);
}

uint32_t __c23_bid32_fma(uint32_t a, uint32_t b, uint32_t c)
{
	dfp_val_t x, y, z;
	int sign, cls;
	dfp_bn_t v;
	long long exp;

	if (b32_isnan_w(a)) {
		if ((a >> 25) & 1u)
			feraiseexcept(FE_INVALID);
		return a & ~(1u << 25);
	}
	if (b32_isnan_w(b)) {
		if ((b >> 25) & 1u)
			feraiseexcept(FE_INVALID);
		return b & ~(1u << 25);
	}
	if (b32_isnan_w(c)) {
		if ((c >> 25) & 1u)
			feraiseexcept(FE_INVALID);
		return c & ~(1u << 25);
	}
	dec_val32(&x, a);
	dec_val32(&y, b);
	dec_val32(&z, c);
	fma_core(&dfp_p32, &x, &y, &z, &sign, &cls, &v, &exp);
	return enc32(sign, cls, &v, exp);
}

uint32_t __c23_bid32_neg(uint32_t a)
{
	return a ^ 0x80000000u;
}

uint32_t __c23_bid32_abs(uint32_t a)
{
	return a & 0x7fffffffu;
}

uint32_t __c23_bid32_copysign(uint32_t a, uint32_t b)
{
	return (a & 0x7fffffffu) | (b & 0x80000000u);
}

/* ---------------- bid64 arithmetic ---------------- */

uint64_t __c23_bid64_add(uint64_t a, uint64_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t nw = b64_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val64(&x, a);
	dec_val64(&y, b);
	add_core(&dfp_p64, &x, &y, &sign, &cls, &v, &exp);
	return enc64(sign, cls, &v, exp);
}

uint64_t __c23_bid64_sub(uint64_t a, uint64_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t nw = b64_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val64(&x, a);
	dec_val64(&y, b);
	y.sign ^= 1;
	add_core(&dfp_p64, &x, &y, &sign, &cls, &v, &exp);
	return enc64(sign, cls, &v, exp);
}

uint64_t __c23_bid64_mul(uint64_t a, uint64_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t nw = b64_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val64(&x, a);
	dec_val64(&y, b);
	mul_core(&dfp_p64, &x, &y, &sign, &cls, &v, &exp);
	return enc64(sign, cls, &v, exp);
}

uint64_t __c23_bid64_div(uint64_t a, uint64_t b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t nw = b64_nanprop(a, b, &inv);

	if (nw) {
		if (inv)
			feraiseexcept(FE_INVALID);
		return nw;
	}
	dec_val64(&x, a);
	dec_val64(&y, b);
	div_core(&dfp_p64, &x, &y, &cls, &sign, &v, &exp);
	return enc64(sign, cls, &v, exp);
}

uint64_t __c23_bid64_fma(uint64_t a, uint64_t b, uint64_t c)
{
	dfp_val_t x, y, z;
	int sign, cls;
	dfp_bn_t v;
	long long exp;

	if (b64_isnan_w(a)) {
		if ((a >> 57) & 1ull)
			feraiseexcept(FE_INVALID);
		return a & ~(1ull << 57);
	}
	if (b64_isnan_w(b)) {
		if ((b >> 57) & 1ull)
			feraiseexcept(FE_INVALID);
		return b & ~(1ull << 57);
	}
	if (b64_isnan_w(c)) {
		if ((c >> 57) & 1ull)
			feraiseexcept(FE_INVALID);
		return c & ~(1ull << 57);
	}
	dec_val64(&x, a);
	dec_val64(&y, b);
	dec_val64(&z, c);
	fma_core(&dfp_p64, &x, &y, &z, &sign, &cls, &v, &exp);
	return enc64(sign, cls, &v, exp);
}

uint64_t __c23_bid64_neg(uint64_t a)
{
	return a ^ 0x8000000000000000ull;
}

uint64_t __c23_bid64_abs(uint64_t a)
{
	return a & 0x7fffffffffffffffull;
}

uint64_t __c23_bid64_copysign(uint64_t a, uint64_t b)
{
	return (a & 0x7fffffffffffffffull) | (b & 0x8000000000000000ull);
}

/* ---------------- bid128 arithmetic (out-pointer convention) ------------- */

void __c23_bid128_add(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t qlo, qhi;

	b128_nanprop(a->lo, a->hi, b->lo, b->hi, &inv, &qlo, &qhi);
	if (qhi & 0x7c00000000000000ull) {
		if (inv)	/* FIX-P2-MAN103: sNaN operand, as in bid32/bid64 */
			feraiseexcept(FE_INVALID);
		out->lo = qlo;
		out->hi = qhi;
		return;
	}
	dec_val128(&x, a->lo, a->hi);
	dec_val128(&y, b->lo, b->hi);
	add_core(&dfp_p128, &x, &y, &sign, &cls, &v, &exp);
	enc128(sign, cls, &v, exp, &out->lo, &out->hi);
}

void __c23_bid128_sub(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b)
{
	__c23_bid128_t nb = *b;
	uint64_t qlo, qhi;
	int inv = 0;

	b128_nanprop(a->lo, a->hi, nb.lo, nb.hi, &inv, &qlo, &qhi);
	if (qhi & 0x7c00000000000000ull) {
		if (inv)	/* FIX-P2-MAN103: sNaN operand, as in bid32/bid64 */
			feraiseexcept(FE_INVALID);
		out->lo = qlo;
		out->hi = qhi;
		return;
	}
	nb.hi ^= 0x8000000000000000ull;   /* flip sign of the (finite) subtrahend */
	__c23_bid128_add(out, a, &nb);
}

void __c23_bid128_mul(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t qlo, qhi;

	b128_nanprop(a->lo, a->hi, b->lo, b->hi, &inv, &qlo, &qhi);
	if (qhi & 0x7c00000000000000ull) {
		if (inv)	/* FIX-P2-MAN103: sNaN operand, as in bid32/bid64 */
			feraiseexcept(FE_INVALID);
		out->lo = qlo;
		out->hi = qhi;
		return;
	}
	dec_val128(&x, a->lo, a->hi);
	dec_val128(&y, b->lo, b->hi);
	mul_core(&dfp_p128, &x, &y, &sign, &cls, &v, &exp);
	enc128(sign, cls, &v, exp, &out->lo, &out->hi);
}

void __c23_bid128_div(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b)
{
	dfp_val_t x, y;
	int sign, cls, inv = 0;
	dfp_bn_t v;
	long long exp;
	uint64_t qlo, qhi;

	b128_nanprop(a->lo, a->hi, b->lo, b->hi, &inv, &qlo, &qhi);
	if (inv || (qhi & 0x7c00000000000000ull)) {
		if (inv)
			feraiseexcept(FE_INVALID);
		out->hi = qhi | 0x7c00000000000000ull;
		out->lo = qlo;
		return;
	}
	dec_val128(&x, a->lo, a->hi);
	dec_val128(&y, b->lo, b->hi);
	div_core(&dfp_p128, &x, &y, &cls, &sign, &v, &exp);
	enc128(sign, cls, &v, exp, &out->lo, &out->hi);
}

void __c23_bid128_fma(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b,
                      const __c23_bid128_t *c)
{
	dfp_val_t x, y, z;
	int sign, cls;
	dfp_bn_t v;
	long long exp;

	if (b128_isnan_w(a->hi)) {
		out->lo = a->lo;
		out->hi = ((a->hi >> 57) & 1ull) ? (a->hi & ~(1ull << 57)) : a->hi;
		if ((a->hi >> 57) & 1ull)
			feraiseexcept(FE_INVALID);
		return;
	}
	if (b128_isnan_w(b->hi)) {
		out->lo = b->lo;
		out->hi = ((b->hi >> 57) & 1ull) ? (b->hi & ~(1ull << 57)) : b->hi;
		if ((b->hi >> 57) & 1ull)
			feraiseexcept(FE_INVALID);
		return;
	}
	if (b128_isnan_w(c->hi)) {
		out->lo = c->lo;
		out->hi = ((c->hi >> 57) & 1ull) ? (c->hi & ~(1ull << 57)) : c->hi;
		if ((c->hi >> 57) & 1ull)
			feraiseexcept(FE_INVALID);
		return;
	}
	dec_val128(&x, a->lo, a->hi);
	dec_val128(&y, b->lo, b->hi);
	dec_val128(&z, c->lo, c->hi);
	fma_core(&dfp_p128, &x, &y, &z, &sign, &cls, &v, &exp);
	enc128(sign, cls, &v, exp, &out->lo, &out->hi);
}

void __c23_bid128_neg(__c23_bid128_t *out, const __c23_bid128_t *a)
{
	out->lo = a->lo;
	out->hi = a->hi ^ 0x8000000000000000ull;
}

void __c23_bid128_abs(__c23_bid128_t *out, const __c23_bid128_t *a)
{
	out->lo = a->lo;
	out->hi = a->hi & 0x7fffffffffffffffull;
}

void __c23_bid128_copysign(__c23_bid128_t *out, const __c23_bid128_t *a,
                           const __c23_bid128_t *b)
{
	out->lo = a->lo;
	out->hi = (a->hi & 0x7fffffffffffffffull) | (b->hi & 0x8000000000000000ull);
}
