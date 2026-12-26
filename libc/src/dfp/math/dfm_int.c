#ifdef __DEC32_MANT_DIG__
/* Integer-rounding, fromfp and neighbor-step cores for the decimal
 * floating-point math routines. */

#include "dfp_math.h"
#include <limits.h>

/* Divide the coefficient c by 10^k: *q = c div 10^k, *rem = c mod 10^k.
 * When k exceeds the digit count no division is performed (*q == 0,
 * *rem == c) and no exact tie is possible, so *D is left zeroed and the
 * caller must not use it for tie tests. */
static void divpow10(const dfp_bn_t *c, int k, dfp_bn_t *q, dfp_bn_t *rem,
                     dfp_bn_t *D)
{
	dfp_bn_zero(D);
	if (k > dfp_bn_digits(c)) {
		dfp_bn_zero(q);
		bn_copy(rem, c);
		return;
	}
	dfp_bn_pow10(D, k);
	dfp_bn_divmod(q, rem, c, D);
}

/* Round the finite decoded value *a to an integer.  op: 0 ceil, 1 floor,
 * 2 trunc, 3 round-half-away, 4 round-half-even, 5 rint (current mode,
 * raises inexact), 6 nearbyint (current mode, never signals). */
static void roundint(int bits, const dfnum_t *a, dfnum_t *r, int op)
{
	dfp_bn_t q, rem, D, t, one;
	int s = a->sign, inex, inc, mode;

	if (a->cls >= 3) {
		dfm_nan1(bits, a, r);
		return;
	}
	if (a->cls == 0) {
		/* zero result keeps the sign; preferred quantum is
		 * max(Q(x), 0) (IEEE roundToIntegral preferred exponent) */
		dfnum_t z;

		dfp_bn_zero(&z.m);
		z.sign = a->sign;
		z.cls = 0;
		z.can = 1;
		z.nlo = z.nhi = 0;
		dfm_exact(bits, a->sign, &z.m, 0,
			  a->exp > 0 ? a->exp : 0, r);
		return;
	}
	if (a->cls == 2) {
		*r = *a;
		return;
	}
	if (a->exp >= 0) {
		*r = *a;
		return;
	}
	divpow10(&a->m, (int)(-a->exp), &q, &rem, &D);
	inex = !dfp_bn_is_zero(&rem);
	mode = dfp_roundmode();
	switch (op) {
	case 0:                             /* ceil */
		inc = inex && s == 0;
		break;
	case 1:                             /* floor */
		inc = inex && s == 1;
		break;
	case 2:                             /* trunc */
		inc = 0;
		break;
	case 3:                             /* round half away from zero */
		goto halfaway;
	case 4:                             /* round half even */
		goto ties;
	default:                            /* 5/6: current rounding mode */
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
			goto halfaway;
		default:
		ties:
			if (dfp_bn_is_zero(&D)) {
				inc = 0;        /* |x| < 0.5, no tie possible */
			} else {
				dfp_bn_add(&t, &rem, &rem);
				inc = dfp_bn_cmp(&t, &D) > 0 ||
				      (dfp_bn_cmp(&t, &D) == 0 &&
				       (q.d[0] & 1) != 0);
			}
			break;
		halfaway:
			/* round half away from zero: carry when the
			 * discarded part reaches half a unit */
			if (dfp_bn_is_zero(&D))
				inc = 0;
			else {
				dfp_bn_add(&t, &rem, &rem);
				inc = dfp_bn_cmp(&t, &D) >= 0;
			}
			break;
		}
		break;
	}
	if (inex && op == 5)
		feraiseexcept(FE_INEXACT);
	if (inc)
		dfp_bn_add_u32(&q, 1u);
	if (dfp_bn_is_zero(&q)) {
		dfm_exact(bits, s, &q, 0, 0, r);
		return;
	}
	dfm_round(bits, s, &q, 0, r);
}

void dfm_roundint(int bits, const dfnum_t *a, dfnum_t *r, int op)
{
	roundint(bits, a, r, op);
}

/* Round to long long per rounding mode `mode` (a FE_DEC_* value).
 * Saturates on overflow with FE_INVALID. */
long long dfm_toll(int bits, const dfnum_t *a, int mode)
{
	dfp_bn_t q, rem, D, t, lim, one;
	int s, inex, inc;

	if (a->cls >= 3) {
		feraiseexcept(FE_INVALID);
		return LLONG_MIN;
	}
	if (a->cls == 2) {
		feraiseexcept(FE_INVALID);
		return LLONG_MIN;
	}
	if (a->cls == 0)
		return 0;
	s = a->sign;
	inex = 0;
	inc = 0;
	if (a->exp >= 0) {
		bn_copy(&q, &a->m);
		if (a->exp > 0)
			dfp_bn_mul_pow10(&q, &q, (int)a->exp);
	} else {
		divpow10(&a->m, (int)(-a->exp), &q, &rem, &D);
		inex = !dfp_bn_is_zero(&rem);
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
			if (dfp_bn_is_zero(&D))
				inc = 0;
			else {
				dfp_bn_add(&t, &rem, &rem);
				inc = dfp_bn_cmp(&t, &D) >= 0;
			}
			break;
		default:                        /* ties even */
			if (dfp_bn_is_zero(&D))
				inc = 0;
			else {
				dfp_bn_add(&t, &rem, &rem);
				inc = dfp_bn_cmp(&t, &D) > 0 ||
				      (dfp_bn_cmp(&t, &D) == 0 &&
				       (q.d[0] & 1) != 0);
			}
			break;
		}
		if (inc)
			dfp_bn_add_u32(&q, 1u);
	}
	if (dfp_bn_is_zero(&q))
		return 0;
	/* range check against 2^63 - 1 (positive) resp. 2^63 (negative) */
	dfp_bn_set_u32(&one, 1u);
	dfp_bn_set_u64(&lim, 1ull);
	dfp_bn_shl(&lim, &lim, 63);         /* 2^63 */
	if (s == 0) {
		dfp_bn_sub(&lim, &lim, &one);     /* LLONG_MAX */
		if (dfp_bn_cmp(&q, &lim) > 0) {
			feraiseexcept(FE_INVALID);
			return LLONG_MAX;
		}
		return (long long)dfp_bn_get_u64(&q);
	}
	if (dfp_bn_cmp(&q, &lim) > 0) {           /* |x| > 2^63 */
		feraiseexcept(FE_INVALID);
		return LLONG_MIN;
	}
	if (dfp_bn_cmp(&q, &lim) == 0)
		return LLONG_MIN;                 /* exactly -2^63 */
	return -(long long)dfp_bn_get_u64(&q);
}

/* Round to an integer of at most `width` bits for fromfp/ufromfp. */
void dfm_fromfp(int bits, const dfnum_t *a, int dir, unsigned width,
                int unsig, int inexact, dfnum_t *r)
{
	dfp_bn_t q, rem, D, t, lim, one;
	int s, inex, inc;

	if (a->cls >= 3 || a->cls == 2) {
		feraiseexcept(FE_INVALID);
		dfp_bn_zero(&t);
		dfm_exact(bits, 0, &t, 0, 0, r);
		return;
	}
	s = a->sign;
	if (a->cls == 0) {
		dfp_bn_zero(&t);
		dfm_exact(bits, s, &t, 0, 0, r);
		return;
	}
	inex = 0;
	inc = 0;
	if (a->exp >= 0) {
		bn_copy(&q, &a->m);
		if (a->exp > 0)
			dfp_bn_mul_pow10(&q, &q, (int)a->exp);
	} else {
		divpow10(&a->m, (int)(-a->exp), &q, &rem, &D);
		inex = !dfp_bn_is_zero(&rem);
		switch (dir) {
		case FP_INT_DOWNWARD:
			inc = inex && s == 1;
			break;
		case FP_INT_UPWARD:
			inc = inex && s == 0;
			break;
		case FP_INT_TONEAREST:
			if (dfp_bn_is_zero(&D))
				inc = 0;
			else {
				dfp_bn_add(&t, &rem, &rem);
				inc = dfp_bn_cmp(&t, &D) > 0 ||
				      (dfp_bn_cmp(&t, &D) == 0 &&
				       (q.d[0] & 1) != 0);
			}
			break;
		case FP_INT_TONEARESTFROMZERO:
			if (dfp_bn_is_zero(&D))
				inc = 0;
			else {
				dfp_bn_add(&t, &rem, &rem);
				inc = dfp_bn_cmp(&t, &D) >= 0;
			}
			break;
		default:                        /* FP_INT_TOWARDZERO */
			inc = 0;
			break;
		}
		if (inc)
			dfp_bn_add_u32(&q, 1u);
	}
	if (inexact && inex)
		feraiseexcept(FE_INEXACT);
	/* range check */
	dfp_bn_set_u32(&one, 1u);
	if (unsig) {
		dfp_bn_set_u64(&lim, width >= 64 ? UINT64_MAX
		                                 : (1ull << width) - 1);
		if (!dfp_bn_is_zero(&q) &&
		    (s != 0 || dfp_bn_cmp(&q, &lim) > 0)) {
			feraiseexcept(FE_INVALID);
			dfp_bn_zero(&t);
			dfm_exact(bits, 0, &t, 0, 0, r);
			return;
		}
	} else {
		dfp_bn_set_u64(&lim, 1ull);
		dfp_bn_shl(&lim, &lim, width - 1);   /* 2^(width-1) */
		if (s == 0) {
			dfp_bn_sub(&lim, &lim, &one);
			if (!dfp_bn_is_zero(&q) &&
			    dfp_bn_cmp(&q, &lim) > 0)
				goto outrange;
		} else {
			if (!dfp_bn_is_zero(&q) &&
			    dfp_bn_cmp(&q, &lim) > 0)
				goto outrange;
		}
	}
	if (dfp_bn_is_zero(&q)) {
		dfp_bn_zero(&t);
		dfm_exact(bits, s, &t, 0, 0, r);
		return;
	}
	dfm_round(bits, s, &q, 0, r);
	return;
outrange:
	feraiseexcept(FE_INVALID);
	dfp_bn_zero(&t);
	dfm_exact(bits, 0, &t, 0, 0, r);
}

/* One ulp step in direction `dir` (+1 toward +inf, -1 toward -inf). */
void dfm_nextstep(int bits, const dfnum_t *a, int dir, dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(bits);
	dfp_bn_t n, t, one;
	int s = a->sign, magup, d, k, ek;

	if (a->cls >= 3) {
		dfm_nan1(bits, a, r);
		return;
	}
	dfp_bn_set_u32(&one, 1u);
	if (a->cls == 2) {
		if ((dir > 0) == (s == 0)) {
			*r = *a;                /* nextup(+inf), nextdown(-inf) */
		} else {
			/* toward zero: +-largest finite */
			dfp_bn_mul_pow10(&t, &one, pm->p);   /* 10^p */
			dfp_bn_sub(&t, &t, &one);            /* 10^p - 1 */
			dfm_exact(bits, s, &t, pm->emax - (pm->p - 1),
			          pm->emax - (pm->p - 1), r);
		}
		return;
	}
	if (a->cls == 0) {
		/* +-0 steps to the smallest subnormal in dir */
		dfm_exact(bits, dir > 0 ? 0 : 1, &one, DFP_ETINY(pm),
		          DFP_ETINY(pm), r);
		return;
	}
	magup = (dir > 0) == (s == 0);
	d = dfp_bn_digits(&a->m);
	k = (int)(a->exp - (pm->p - d));
	if (k < DFP_ETINY(pm))
		k = DFP_ETINY(pm);
	ek = (int)(a->exp - k);
	dfp_bn_mul_pow10(&n, &a->m, ek);
	if (magup) {
		dfp_bn_add_u32(&n, 1u);
		if (dfp_bn_digits(&n) > pm->p) {
			/* carry: 10^p * 10^k = 10^(k+p) */
			if (k + pm->p > pm->emax) {
				feraiseexcept(FE_OVERFLOW | FE_INEXACT);
				dfm_inf(bits, s, r);
				return;
			}
			dfp_bn_set_u32(&n, 1u);
			/* the carried 10^(k+p) renders as 10^(p-1) at
			 * k+1 (p digits, exponent toward etiny) */
			dfm_exact(bits, s, &n, k + pm->p, k + 1, r);
			return;
		}
	} else {
		int dn = dfp_bn_digits(&n);

		dfp_bn_sub(&n, &n, &one);
		if (dfp_bn_is_zero(&n)) {
			/* crossed zero: the zero keeps the minimum
			 * exponent context of the operand */
			dfm_exact(bits, s, &n, k, k, r);
			return;
		}
		if (dfp_bn_digits(&n) < dn && k > DFP_ETINY(pm)) {
			/* borrow past the top: the padded coefficient was
			 * a power of ten, so the true neighbor keeps one
			 * more digit at one smaller exponent */
			dfp_bn_mul_u32(&n, &n, 10u);
			dfp_bn_add_u32(&n, 9u);
			k--;
		}
	}
	dfm_exact(bits, s, &n, k, k, r);
}
#endif
