#ifdef __DEC32_MANT_DIG__
/* Exponent manipulation and quantum functions for the decimal
 * floating-point math routines (frexp/ldexp/scalbn/scalbln/ilogb/llogb/
 * logb/modf/quantize/samequantum/quantum/llquantexp). */

#include "dfp_math.h"
#include <limits.h>

/* ---- ldexp: x * 10^n --------------------------------------------------- */

void dfm_ldexp(int bits, const dfnum_t *a, long long n, dfnum_t *r)
{
	dfp_bn_t c;

	if (a->cls >= 3) {
		dfm_nan1(bits, a, r);
		return;
	}
	if (a->cls == 2) {
		*r = *a;
		return;
	}
	if (a->cls == 0) {
		/* zero: the exponent still shifts by n, clamped to the
		 * format range (IEEE preferred exponent for scaleb) */
		dfnum_t z;

		dfp_bn_zero(&z.m);
		z.sign = a->sign;
		z.cls = 0;
		z.can = 1;
		z.nlo = z.nhi = 0;
		dfm_exact(bits, a->sign, &z.m, 0, a->exp + n, r);
		return;
	}
	c = a->m;
	dfm_exact(bits, a->sign, &c, a->exp + n, a->exp + n, r);
}

/* ---- frexp: x = f * 10^*e with f in [0.1, 1) --------------------------- */

void dfm_frexp(int bits, const dfnum_t *a, int *e, dfnum_t *r)
{
	dfp_bn_t c;
	long long d, adj;

	if (a->cls >= 3) {
		*e = 0;
		dfm_nan1(bits, a, r);
		return;
	}
	if (a->cls >= 2) {
		*r = *a;
		*e = 0;
		return;
	}
	if (a->cls == 0) {
		/* zero: C23 7.12.11.2 — return zero and store zero in *e,
		 * preserving the zero's own exponent encoding */
		*r = *a;
		*e = 0;
		return;
	}
	d = (long long)dfp_bn_digits(&a->m);
	adj = a->exp + d;                   /* x = m * 10^(adj - d), m in [0.1, 1) */
	*e = (int)adj;
	c = a->m;
	dfm_exact(bits, a->sign, &c, -d, -d, r);
}

/* ---- logb / ilogb / llogb ---------------------------------------------- */

static long long adjexp(const dfnum_t *a)
{
	return a->exp + (long long)dfp_bn_digits(&a->m) - 1;
}

void dfm_logb(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfnum_t t;
	long long e;

	if (a->cls >= 3) {
		dfm_nan1(bits, a, r);
		return;
	}
	if (a->cls == 2) {
		dfm_inf(bits, 0, r);          /* logb(inf) = +inf */
		return;
	}
	if (a->cls == 0) {
		dfm_inf(bits, 1, r);          /* logb(0) = -inf */
		feraiseexcept(FE_DIVBYZERO);
		return;
	}
	e = adjexp(a);
	t.sign = e < 0;
	t.cls = 1;
	t.can = 1;
	t.nlo = t.nhi = 0;
	dfp_bn_set_u64(&t.m, t.sign ? (uint64_t)-e : (uint64_t)e);
	dfm_exact(bits, t.sign, &t.m, 0, 0, r);
}

int dfm_ilogb(int bits, const dfnum_t *a)
{
	(void)bits;
	if (a->cls >= 3) {
		feraiseexcept(FE_INVALID);
		return FP_ILOGBNAN;
	}
	if (a->cls == 0) {
		feraiseexcept(FE_INVALID);
		return FP_ILOGB0;
	}
	if (a->cls == 2)
		return INT_MAX;
	return (int)adjexp(a);
}

long dfm_llogb(int bits, const dfnum_t *a)
{
	(void)bits;
	if (a->cls >= 3 || a->cls == 0) {
		feraiseexcept(FE_INVALID);
		return LONG_MIN;
	}
	if (a->cls == 2)
		return LONG_MAX;
	return (long)adjexp(a);
}

/* ---- modf: *ip = integral part, return = fractional part --------------- */

void dfm_modf(int bits, const dfnum_t *a, dfnum_t *ip, dfnum_t *r)
{
	dfnum_t t;
	dfp_bn_t q, rem, D;

	if (a->cls >= 3) {
		dfm_nan1(bits, a, ip);
		*r = *ip;
		return;
	}
	if (a->exp >= 0 || a->cls == 0 || a->cls == 2) {
		*ip = *a;                       /* integral value, +-0 or +-inf */
		dfm_zero(bits, a->sign, r);
		return;
	}
	dfp_bn_zero(&D);
	dfp_bn_zero(&q);
	dfp_bn_zero(&rem);
	dfp_bn_pow10(&D, (int)(-a->exp));
	dfp_bn_divmod(&q, &rem, &a->m, &D);
	t.sign = a->sign;
	t.cls = 1;
	t.can = 1;
	t.nlo = t.nhi = 0;
	t.m = q;
	dfm_exact(bits, t.sign, &t.m, 0, 0, ip);
	if (dfp_bn_is_zero(&rem)) {
		dfm_zero(bits, a->sign, r);
	} else {
		t.m = rem;
		dfm_exact(bits, a->sign, &t.m, a->exp, a->exp, r);
	}
}

/* ---- quantize: round x to the quantum (exponent) of y ------------------ */

_Bool dfm_samequantum(int bits, const dfnum_t *a, const dfnum_t *b)
{
	(void)bits;
	if (a->cls >= 3 && b->cls >= 3)
		return 1;               /* both NaN: same quantum (C23) */
	if (a->cls >= 3 || b->cls >= 3)
		return 0;
	if (a->cls == 2 && b->cls == 2)
		return 1;
	if (a->cls == 2 || b->cls == 2)
		return 0;
	return a->exp == b->exp;
}

long long dfm_llquantexp(int bits, const dfnum_t *a)
{
	(void)bits;
	if (a->cls >= 3 || a->cls == 2) {
		feraiseexcept(FE_INVALID);
		return LLONG_MIN;
	}
	return (long long)a->exp;
}

void dfm_quantum(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfnum_t t;

	if (a->cls >= 3) {
		dfm_nan1(bits, a, r);
		return;
	}
	if (a->cls == 2) {
		dfm_inf(bits, 0, r);          /* DEC_INFINITY, sign dropped */
		return;
	}
	/* 10^exp(x) (also for zeros, whose decoded exponent is kept) */
	if (a->exp >= 0) {
		dfp_bn_pow10(&t.m, (int)a->exp);
		dfm_exact(bits, 0, &t.m, 0, 0, r);
	} else {
		dfp_bn_set_u32(&t.m, 1u);
		dfm_exact(bits, 0, &t.m, a->exp, a->exp, r);
	}
}

void dfm_quantize(int bits, const dfnum_t *x, const dfnum_t *y, dfnum_t *r)
{
	dfnum_t t;
	dfp_bn_t D, q, rem, t2;
	long long ey;
	int s, inex, inc, mode;

	if (x->cls >= 3 || y->cls >= 3) {
		dfm_nan2out(bits, x, y, bits, r);
		return;
	}
	if (x->cls == 2 && y->cls == 2) {
		*r = *x;                /* quantize(inf, inf) = inf (IEEE) */
		return;
	}
	if (x->cls == 2 || y->cls == 2) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	ey = y->exp;
	if (ey < DFP_ETINY(dfm_pm(bits)) || ey > dfm_pm(bits)->emax) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	s = x->sign;
	inex = 0;
	inc = 0;
	if (x->exp >= ey) {
		/* exact scale-up toward ey (or already there) */
		long long up = x->exp - ey;

		if ((long long)dfp_bn_digits(&x->m) + up > dfm_pm(bits)->p) {
			feraiseexcept(FE_INVALID);
			dfm_qnan(bits, r);
			return;
		}
		dfp_bn_copy(&t.m, &x->m);
		dfp_bn_mul_pow10(&t.m, &t.m, (int)up);
	} else {
		/* scale down: divide by 10^(ey - e), round per the mode */
		dfp_bn_zero(&D);
		dfp_bn_zero(&q);
		dfp_bn_zero(&rem);
		dfp_bn_pow10(&D, (int)(ey - x->exp));
		dfp_bn_divmod(&q, &rem, &x->m, &D);
		inex = !dfp_bn_is_zero(&rem);
		mode = dfp_roundmode();
		switch (mode) {
		case FE_DEC_DOWNWARD:
			inc = inex && s == 1;
			break;
		case FE_DEC_UPWARD:
			inc = inex && s == 0;
			break;
		case FE_DEC_TOWARDZERO:
			inc = 0;
			break;
		case FE_DEC_TONEARESTFROMZERO:
			/* half away from zero: carry only when the discarded
			 * part reaches half a unit */
			if (inex) {
				dfp_bn_add(&t2, &rem, &rem);
				inc = dfp_bn_cmp(&t2, &D) >= 0;
			}
			break;
		default:                        /* ties to even */
			if (inex) {
				dfp_bn_add(&t2, &rem, &rem);
				inc = dfp_bn_cmp(&t2, &D) > 0 ||
				      (dfp_bn_cmp(&t2, &D) == 0 &&
				       (q.d[0] & 1) != 0);
			} else {
				inc = 0;
			}
			break;
		}
		if (inc)
			dfp_bn_add_u32(&q, 1u);
		t.m = q;
	}
	if (inex)
		feraiseexcept(FE_INEXACT);  /* scale-down discarded digits */
	if (ey + (long long)dfp_bn_digits(&t.m) - 1 > dfm_pm(bits)->emax) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	dfm_exact(bits, s, &t.m, ey, ey, r);
}

/* ---- public entry points ----------------------------------------------- */

/* frexpdN(x, e): x = f * 10^*e, f in [0.1, 1). */
#define DFM_FREXP(bits)                                                   \
	_Decimal##bits frexpd##bits(_Decimal##bits x, int *e)             \
	{                                                                 \
		uint64_t lo_, hi_, plo_, phi_;                            \
		dfnum_t a_, r_;                                           \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		dfm_frexp(bits, &a_, e, &r_);                             \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}
DFM_FREXP(32)
DFM_FREXP(64)
DFM_FREXP(128)

/* ldexpdN / scalbndN / scalblndN: x * 10^n. */
#define DFM_LDEXP(bits, fname, ntype)                                     \
	_Decimal##bits fname##d##bits(_Decimal##bits x, ntype n)          \
	{                                                                 \
		uint64_t lo_, hi_, plo_, phi_;                            \
		dfnum_t a_, r_;                                           \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		dfm_ldexp(bits, &a_, (long long)n, &r_);                  \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}
DFM_LDEXP(32, ldexp, int)
DFM_LDEXP(32, scalbn, int)
DFM_LDEXP(32, scalbln, long)
DFM_LDEXP(64, ldexp, int)
DFM_LDEXP(64, scalbn, int)
DFM_LDEXP(64, scalbln, long)
DFM_LDEXP(128, ldexp, int)
DFM_LDEXP(128, scalbn, int)
DFM_LDEXP(128, scalbln, long)

/* logbdN / quantumdN. */
DFM_UNARY(32, logb, dfm_logb)
DFM_UNARY(64, logb, dfm_logb)
DFM_UNARY(128, logb, dfm_logb)
DFM_UNARY(32, quantum, dfm_quantum)
DFM_UNARY(64, quantum, dfm_quantum)
DFM_UNARY(128, quantum, dfm_quantum)

/* ilogbdN / llogbdN. */
#define DFM_ILOGB(bits, fname, type)                                      \
	type fname##d##bits(_Decimal##bits x)                             \
	{                                                                 \
		uint64_t lo_, hi_;                                        \
		dfnum_t a_;                                               \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		return (type)dfm_##fname(bits, &a_);                      \
	}
DFM_ILOGB(32, ilogb, int)
DFM_ILOGB(64, ilogb, int)
DFM_ILOGB(128, ilogb, int)
DFM_ILOGB(32, llogb, long)
DFM_ILOGB(64, llogb, long)
DFM_ILOGB(128, llogb, long)

/* modfdN(x, *ip). */
#define DFM_MODF(bits)                                                    \
	_Decimal##bits modfd##bits(_Decimal##bits x, _Decimal##bits *ip)  \
	{                                                                 \
		uint64_t lo_, hi_, ilo_, ihi_, plo_, phi_;                \
		dfnum_t a_, r_, i_;                                       \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		dfm_modf(bits, &a_, &i_, &r_);                            \
		DFM_ENC(bits, i_, &ilo_, &ihi_);                          \
		DFM_SET(bits, *ip, ilo_, ihi_);                           \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}
DFM_MODF(32)
DFM_MODF(64)
DFM_MODF(128)

/* quantizedN(x, y). */
DFM_BINARY(32, quantize, dfm_quantize)
DFM_BINARY(64, quantize, dfm_quantize)
DFM_BINARY(128, quantize, dfm_quantize)

/* samequantumdN(x, y). */
#define DFM_SAMEQ(bits)                                                   \
	_Bool samequantumd##bits(_Decimal##bits x, _Decimal##bits y)      \
	{                                                                 \
		uint64_t xlo_, xhi_, ylo_, yhi_;                          \
		dfnum_t a_, b_;                                           \
		DFM_GET(bits, x, &xlo_, &xhi_);                           \
		DFM_GET(bits, y, &ylo_, &yhi_);                           \
		DFM_DEC(bits, a_, xlo_, xhi_);                            \
		DFM_DEC(bits, b_, ylo_, yhi_);                            \
		return dfm_samequantum(bits, &a_, &b_);                   \
	}
DFM_SAMEQ(32)
DFM_SAMEQ(64)
DFM_SAMEQ(128)

/* llquantexpdN(x). */
#define DFM_LLQ(bits)                                                     \
	long long llquantexpd##bits(_Decimal##bits x)                     \
	{                                                                 \
		uint64_t lo_, hi_;                                        \
		dfnum_t a_;                                               \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		return dfm_llquantexp(bits, &a_);                         \
	}
DFM_LLQ(32)
DFM_LLQ(64)
DFM_LLQ(128)
#endif
