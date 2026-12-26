#ifdef __DEC32_MANT_DIG__
/* dfm_math2.c — sqrt, fmod, remainder, the minmax family and fdim cores
 * for the decimal <math.h> exact operations (PH3-DFP-MATH).
 *
 * sqrt is computed with an exact integer algorithm: scale the coefficient
 * so the integer square root has at least p + 2 digits, then round once
 * through dfp_round() (the tail is an exact rational, so every rounding
 * mode gives the correctly rounded result). */
#include <fenv.h>
#include "dfp_math.h"

/* ---- integer square root: floor(sqrt(N)) via Newton's method ------------- */

static void isqrt(dfp_bn_t *q, const dfp_bn_t *N)
{
	dfp_bn_t x, y, t;
	int bl = dfp_bn_bitlen(N);
	int st;

	if (bl <= 1) {
		dfp_bn_copy(q, N);
		return;
	}
	dfp_bn_set_u32(&x, 1);
	dfp_bn_shl(&x, &x, bl / 2 + 1);    /* x >= sqrt(N) */
	for (;;) {
		dfp_bn_divmod(&y, &t, N, &x);  /* y = N / x */
		dfp_bn_add(&y, &y, &x);
		dfp_bn_shr(&y, &y, 1, &st);    /* (N/x + x) / 2, floor */
		if (dfp_bn_cmp(&y, &x) >= 0)
			break;
		x = y;
	}
	dfp_bn_copy(q, &x);
}

void dfm_sqrt(int sbits, const dfnum_t *a, int dbits, dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(dbits);
	dfp_bn_t N, Q, sq, R, P, remq, p10, num, den;
	long long exp, k2, et, e, ideal;
	int d, qsh, inex;

	if (a->cls >= 3) {
		dfm_nan1(sbits, a, r);
		if (sbits != dbits)
			dfm_qnan(dbits, r);
		return;
	}
	if (a->cls == 0) {                 /* sqrt(-0) = -0, sqrt(+0) = +0 */
		/* preferred quantum floor(Q(x)/2) (IEEE 754-2008 9.2) */
		ideal = a->exp / 2;
		if (a->exp < 0 && (a->exp & 1))
			ideal--;
		dfp_bn_zero(&r->m);
		dfm_exact(dbits, a->sign, &r->m, 0, ideal, r);
		return;
	}
	if (a->sign) {                     /* sqrt(< 0) invalid */
		feraiseexcept(FE_INVALID);
		dfm_qnan(dbits, r);
		return;
	}
	if (a->cls == 2) {                 /* sqrt(+inf) = +inf */
		r->cls = 2;
		r->sign = 0;
		r->can = 1;
		return;
	}
	exp = a->exp;
	d = dfp_bn_digits(&a->m);
	k2 = exp - 2 * ((exp + d - 1) / 2);
	while (k2 < 2 * pm->p + 4 - d)
		k2 += 2;
	et = (exp - k2) / 2;
	dfp_bn_pow10(&N, (int)k2);
	dfp_bn_mul(&Q, &a->m, &N);         /* Q = C * 10^k2 (padded radicand) */
	dfp_bn_copy(&R, &Q);               /* save radicand for the remainder */
	isqrt(&Q, &Q);
	dfp_bn_mul(&sq, &Q, &Q);
	dfp_bn_sub(&R, &R, &sq);           /* R = radicand - Q^2 >= 0 */
	qsh = dfp_bn_digits(&Q) - pm->p;
	dfp_bn_pow10(&p10, (int)qsh);
	dfp_bn_divmod(&P, &remq, &Q, &p10);
	e = et + qsh;
	/* preferred quantum exponent floor(Q(x)/2) for exact results */
	ideal = exp / 2;
	if (exp < 0 && (exp & 1))
		ideal--;
	inex = !dfp_bn_is_zero(&R) || !dfp_bn_is_zero(&remq);
	if (!dfp_bn_is_zero(&R)) {
		/* tail = (2*remq + 1) / (2*10^q): strictly above remq/10^q
		 * (the fractional part of sqrt(N) is nonzero) but below
		 * (2*remq + 2) / (2*10^q), so every rounding decision and
		 * the inexact flag match the exact value. */
		bn_mul_u32(&num, &remq, 2u);
		bn_add_u32(&num, 1u);
		bn_mul_u32(&den, &p10, 2u);
		dfm_round_tail(dbits, 0, &P, e, &num, &den, r);
	} else if (!dfp_bn_is_zero(&remq)) {
		dfm_round_tail(dbits, 0, &P, e, &remq, &p10, r);
	} else {
		dfm_exact(dbits, 0, &P, e, ideal, r);
	}
	if (inex) {
		feraiseexcept(FE_INEXACT);
		if (r->cls == 0 ||
		    r->exp + dfp_bn_digits(&r->m) - 1 < DFP_EMIN(pm))
			feraiseexcept(FE_UNDERFLOW);
	}
}

/* ---- addition / subtraction ----------------------------------------------- */

void dfm_addsub(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                dfnum_t *r, int sub)
{
	int s2 = b->sign ^ sub;

	if (a->cls >= 3 || b->cls >= 3) {
		dfm_nan2out(sbits, a, b, dbits, r);
		return;
	}
	if (a->cls == 2 && b->cls == 2) {
		if (a->sign == s2) {            /* inf + -inf or inf - inf */
			dfm_qnan(dbits, r);
			feraiseexcept(FE_INVALID);
		} else {
			r->cls = 2;
			r->sign = a->sign;
			r->can = 1;
		}
		return;
	}
	if (a->cls == 2) {
		r->cls = 2;
		r->sign = a->sign;
		r->can = 1;
		return;
	}
	if (b->cls == 2) {
		r->cls = 2;
		r->sign = s2;
		r->can = 1;
		return;
	}
	dfm_addcore(dbits, a->sign, &a->m, a->exp, s2, &b->m, b->exp, r);
}

/* ---- exact remainders ------------------------------------------------------ */

/* rem = (ma * 10^ea) mod (mb * 10^eb), keeping every intermediate bignum
 * small: the two operands are aligned at e0 = min(ea, eb) and when that
 * would need more than a few hundred digits the modulus is reduced in
 * 512-digit chunks.  *par receives the parity of floor(MX/MY) (only the
 * parity survives the chunking, which is all round-half-even needs). */
static void align_mod(const dfp_bn_t *ma, long long ea, const dfp_bn_t *mb,
                      long long eb, dfp_bn_t *rem, dfp_bn_t *M, int *par)
{
	dfp_bn_t q;
	long long A;
	int k;

	if (ea >= eb) {
		bn_copy(M, mb);
		bn_divmod(&q, rem, ma, mb);
		*par = (int)(q.d[0] & 1);
		A = ea - eb;
		while (A > 0) {
			k = A > 512 ? 512 : (int)A;
			bn_mul_pow10(rem, rem, k);
			bn_divmod(&q, rem, rem, mb);
			/* MX/MY = q0*10^A + floor(r0*10^A/mb): only the last
			 * chunk quotient contributes to the parity (every
			 * earlier term carries a factor of 10). */
			*par = (int)(q.d[0] & 1);
			A -= k;
		}
	} else {
		A = eb - ea;
		if (dfp_bn_digits(ma) < dfp_bn_digits(mb) + A) {
			/* |x| < |y|: quotient 0, remainder x -- M is still
			 * the modulus, the caller may round up to it */
			bn_copy(rem, ma);
			bn_mul_pow10(M, mb, (int)A);
			*par = 0;
			return;
		}
		bn_mul_pow10(M, mb, (int)A);
		bn_zero(&q);
		bn_divmod(&q, rem, ma, M);
		*par = (int)(q.d[0] & 1);
	}
}

void dfm_fmod(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r)
{
	dfp_bn_t rem, M;
	long long e0;
	int par;

	if (dfm_nan2(bits, a, b, r))
		return;
	if (a->cls == 2) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	if (b->cls == 2) {
		*r = *a;                        /* fmod(x, +-inf) = x */
		return;
	}
	if (bn_is_zero(&b->m)) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	if (bn_is_zero(&a->m)) {
		/* zero result keeps the preferred exponent min(Q(x),Q(y)) */
		e0 = a->exp < b->exp ? a->exp : b->exp;
		dfm_exact(bits, a->sign, &a->m, e0, e0, r);
		return;
	}
	e0 = a->exp < b->exp ? a->exp : b->exp;
	align_mod(&a->m, a->exp, &b->m, b->exp, &rem, &M, &par);
	dfm_exact(bits, a->sign, &rem, e0, e0, r);
}

void dfm_remainder(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r)
{
	dfp_bn_t rem, M, t;
	long long e0;
	int par, inc, sign;

	if (a->cls >= 3 || b->cls >= 3) {
		dfm_nan2(bits, a, b, r);
		return;
	}
	if (a->cls == 2) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	if (b->cls == 2) {
		*r = *a;                        /* remainder(x, +-inf) = x */
		return;
	}
	if (bn_is_zero(&b->m)) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(bits, r);
		return;
	}
	if (a->cls == 0 || bn_is_zero(&a->m)) {
		/* zero result keeps the preferred exponent min(Q(x),Q(y)) */
		e0 = a->exp < b->exp ? a->exp : b->exp;
		dfm_exact(bits, a->sign, &a->m, e0, e0, r);
		return;
	}
	e0 = a->exp < b->exp ? a->exp : b->exp;
	align_mod(&a->m, a->exp, &b->m, b->exp, &rem, &M, &par);
	/* round-half-even of MX/MY: inc when 2*rem > M, or on an exact tie
	 * with an odd quotient */
	bn_add(&t, &rem, &rem);
	inc = bn_cmp(&t, &M) > 0 ||
	      (bn_cmp(&t, &M) == 0 && par);
	sign = a->sign;
	if (inc) {
		bn_sub(&rem, &M, &rem);         /* rem = M - rem > 0 */
		sign = !sign;
	}
	if (bn_is_zero(&rem)) {
		dfp_bn_zero(&rem);
		dfm_exact(bits, sign, &rem, e0, e0, r);
		return;
	}
	dfm_exact(bits, sign, &rem, e0, e0, r);
}

/* ---- fdim ------------------------------------------------------------------ */

void dfm_fdim(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r)
{
	if (a->cls >= 3 || b->cls >= 3) {
		dfm_nan2(bits, a, b, r);
		return;
	}
	r->sign = 0;
	r->cls = 0;
	r->can = 1;
	r->nlo = r->nhi = 0;
	r->exp = 0;
	dfp_bn_zero(&r->m);
	if (a->cls == 2 && b->cls == 2) {
		/* x > y only for +inf - (-inf); every other pair of
		 * infinities compares x <= y and yields +0 */
		if (a->sign == 0 && b->sign != 0)
			r->cls = 2;
		return;
	}
	if (a->cls == 2) {
		r->cls = 2;
		return;
	}
	if (b->cls == 2)
		return;
	if (dfm_valcmp(a, b) <= 0)
		return;
	dfm_addsub(bits, a, b, bits, r, 1);
}

/* ---- maxima / minima ------------------------------------------------------- */

/* Copy operand v into r (a finite decoded value). */
static void pick(int bits, const dfnum_t *v, dfnum_t *r)
{
	(void)bits;
	*r = *v;
}

void dfm_minmax(int bits, const dfnum_t *a, const dfnum_t *b, int sel,
                dfnum_t *r)
{
	int num = sel >= DFM_FMAXIMUM_NUM;      /* NaNs ignored, no FE_INVALID */
	int c;

	if (num) {
		if (a->cls >= 3 && b->cls >= 3) {
			dfm_qnan(bits, r);
			return;
		}
		if (a->cls >= 3) {
			pick(bits, b, r);
			return;
		}
		if (b->cls >= 3) {
			pick(bits, a, r);
			return;
		}
	} else {
		if (a->cls >= 3 && b->cls >= 3) {
			dfm_nan1(bits, a, r);
			return;
		}
		if (a->cls >= 3) {
			if (a->cls == 4)
				feraiseexcept(FE_INVALID);
			pick(bits, b, r);
			return;
		}
		if (b->cls >= 3) {
			if (b->cls == 4)
				feraiseexcept(FE_INVALID);
			pick(bits, a, r);
			return;
		}
	}
	/* both zero: even selectors prefer +0, odd ones -0 (infinities have
	 * a zero decoded coefficient but must fall through to the value
	 * comparison below) */
	if (a->cls == 0 && b->cls == 0) {
		dfp_bn_zero(&r->m);
		r->cls = 0;
		r->can = 1;
		r->exp = a->exp;
		r->sign = a->sign;
		if (a->sign != b->sign &&
		    (sel == DFM_FMAXIMUM_MAG || sel == DFM_FMINIMUM_MAG ||
		     sel == DFM_FMAXIMUM_MAG_NUM ||
		     sel == DFM_FMINIMUM_MAG_NUM))
			r->sign = (sel & 1);    /* mag: prefer +0 / -0 */
		return;
	}
	if (sel == DFM_FMAXIMUM_MAG || sel == DFM_FMINIMUM_MAG ||
	    sel == DFM_FMAXIMUM_MAG_NUM || sel == DFM_FMINIMUM_MAG_NUM) {
		c = dfm_magcmp(a, b);
		if (c == 0) {
			/* equal magnitude: prefer the positive operand
			 * (fmaximum_mag) resp. the negative one
			 * (fminimum_mag), first operand on full ties */
			if (a->sign != b->sign)
				pick(bits, (sel & 1) ? (a->sign ? a : b)
				                    : (a->sign ? b : a), r);
			else
				pick(bits, a, r);
			return;
		}
		if ((c > 0) != (sel & 1))
			pick(bits, a, r);
		else
			pick(bits, b, r);
		return;
	}
	c = dfm_valcmp(a, b);
	if (c == 0) {
		pick(bits, a, r);
		return;
	}
	if ((c > 0) != (sel & 1))
		pick(bits, a, r);
	else
		pick(bits, b, r);
}
#endif
