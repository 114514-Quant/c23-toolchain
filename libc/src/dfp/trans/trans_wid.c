/* trans_wid.c — width dispatch for the decimal <math.h> approximation
 * functions (PH3-DFP-TRANS).
 *
 * Per width (_Decimal32/64/128) this layer:
 *   - decodes the BID argument(s) into exact mpd_t values,
 *   - handles every special value (NaN, inf, zero, domain, poles) per
 *     C23 7.12 + Annex F / IEEE 754-2008, raising FE_* flags and setting
 *     errno (EDOM for domain errors, ERANGE for overflow/underflow),
 *   - calls the multi-precision core at the width's precision,
 *   - rounds the result to p digits with the thread-local decimal
 *     rounding mode and applies overflow/underflow rules.
 */
#include <errno.h>
#include <fenv.h>
#include <stddef.h>
#include <string.h>

#include "../dfp_bid.h"
#include "trans_core.h"
#include "trans_wid.h"

/* per-width constants: p digits, exponent range */
typedef struct {
	int p;
	int emax;	/* largest allowed e + (k-1) for a k-digit coefficient */
	int emin;	/* smallest allowed e + (k-1) */
} tspec_t;

static const tspec_t TS[3] = {
	{7, 96, -95},		/* _Decimal32  */
	{16, 384, -383},	/* _Decimal64  */
	{34, 6144, -6143},	/* _Decimal128 */
};

typedef struct {
	__c23_dfp_info_t i;
	mpd_t v;
} dval_t;

typedef struct {
	int kind;	/* 0 = finite/zero (m), 1 = inf (sgn), 2 = NaN */
	int sgn;
	mpd_t m;
	int fe;		/* extra exception flags */
	int inex_op;	/* operation inexact even when the round is exact */
	int en;		/* errno to set: 0, EDOM or ERANGE */
	long ideal;	/* preferred exponent for exact results
			 * (IEEE 754-2008 9.2); 0 = non-homogeneous default */
} res_t;

#define K_FIN 0
#define K_INF 1
#define K_NAN 2

#define DV_NAN(d)   ((d)->i.cls >= 3)
#define DV_SNAN(d)  ((d)->i.cls == 4)
#define DV_INF(d)   ((d)->i.cls == 2)
#define DV_ZERO(d)  ((d)->i.cls == 0)
#define DV_SIGN(d)  ((d)->i.sign)

/* x is an integer (no fractional digits) */
static int dv_is_int(const dval_t *d)
{
	return d->i.cls == 1 && d->v.n > 0 && d->v.exp >= 0;
}

static void res_nan(res_t *R, int fe, int en)
{
	R->kind = K_NAN;
	R->fe = fe;
	R->en = en;
}

static void res_edom(res_t *R)
{
	res_nan(R, FE_INVALID, EDOM);
}

static void res_inf(res_t *R, int sgn, int fe, int en)
{
	R->kind = K_INF;
	R->sgn = sgn;
	R->fe = fe;
	R->en = en;
}

/* pe(x)/n rounded towards -infinity: the preferred exponent of an exact
 * n-th root (IEEE 754-2008 9.2 rootn rule) */
static long ideal_root(long q, long long k)
{
	long d = (long)(q / k);

	if (q < 0 && q % k)
		d--;
	return d;
}

/* floor(y * q) as a long, clamped to +-2^40: the preferred exponent of an
 * exact pow(x, y) / powr(x, y) result (IEEE 754-2008 9.2).  The encoder
 * only distinguishes "reachable" from "not", so anything clamped far
 * outside the exponent range behaves like its boundary. */
static long ideal_yq(const mpd_t *y, long q, int wp)
{
	mpd_t t, qm;
	long long v;
	int i, f;

	if (q == 0)
		return 0;
	mpd_set_si(&qm, q);
	mpd_mul(&t, y, &qm, wp);
	if (mpd_is_zero(&t))
		return 0;
	if (t.exp >= 0) {
		if (t.n + t.exp > 18)	/* |y*q| >= 10^18: clamp */
			v = 1LL << 40;
		else {
			v = 0;
			for (i = 0; i < t.n; i++)
				v = v * 10 + t.d[i];
			for (i = 0; i < t.exp; i++)
				v *= 10;
		}
	} else {
		f = (int)-t.exp;	/* digits below the decimal point */
		if (t.n <= f)
			v = t.sign;	/* |y*q| < 1: floor is -1 or 0 */
		else {
			v = 0;
			for (i = 0; i < t.n - f; i++)
				v = v * 10 + t.d[i];
			if (t.sign)
				v++;	/* nonzero fraction: floor down */
		}
	}
	if (v > (1LL << 40))
		v = 1LL << 40;
	return t.sign ? -(long)v : (long)v;
}

static void res_zero(res_t *R, int sgn)
{
	R->kind = K_FIN;
	R->sgn = sgn;
	mpd_zero(&R->m);
}

/* quiet-NaN arguments propagate; signaling NaNs raise FE_INVALID */
static int arg_nan(const dval_t *d, res_t *R)
{
	if (!DV_NAN(d))
		return 0;
	if (DV_SNAN(d))
		res_nan(R, FE_INVALID, 0);
	else
		res_nan(R, 0, 0);
	return 1;
}

/* ------------------------------------------------------------------ */
/* result encoding                                                     */
/* ------------------------------------------------------------------ */

/* Round R->m to p digits in the thread-local mode, apply overflow and
 * underflow, and encode.  Returns 0 on success. */
static int enc_fin(int w, res_t *R, char *dig, size_t cap, long *eout)
{
	const tspec_t *ts = &TS[w];
	long e;
	int k, inex, rm = __c23_fe_dec_getround();

	if (mpd_is_zero(&R->m)) {
		/* exact zeros take the preferred exponent (IEEE 754-2008
		 * 9.2 applyExponent), clamped to the encoding range */
		long lo = ts->emin - (long)ts->p + 1;
		long hi = (long)ts->emax - ts->p + 1;

		e = R->ideal;
		if (e < lo)
			e = lo;
		if (e > hi)
			e = hi;
		*eout = e;
		dig[0] = '0';
		dig[1] = 0;
		return 0;
	}
	inex = mpd_round(dig, cap, &e, &R->m, ts->p, rm);
	k = (int)strlen(dig);
	if (inex || R->inex_op)
		R->fe |= FE_INEXACT;
	/* operation-inexact results use the full-precision cohort member
	 * (IEEE 754-2008 5.2): pad the coefficient back to p digits */
	if (R->inex_op && k < ts->p) {
		int pad = ts->p - k;

		/* append zeros at the low end: the value stays put while the
		 * exponent drops to the minimum-exponent cohort member */
		memset(dig + k, '0', (size_t)pad);
		dig[k + pad] = '\0';
		k = ts->p;
		e -= pad;
		inex = 1;
	}
	/* exact results keep the preferred exponent (IEEE 754-2008 9.2
	 * applyExponent): pad the minimal coefficient with trailing zeros
	 * toward the ideal exponent while it fits in p digits */
	if (!R->inex_op && !inex) {
		while (e > R->ideal && k < ts->p) {
			dig[k] = '0';
			k++;
			e--;
		}
		dig[k] = '\0';
	}
	if (eout)
		*eout = e;
	/* overflow: e + (k-1) > emax.  The nearest modes (0 = half-even,
	 * 4 = half-away) deliver the infinity; the directed modes deliver
	 * the largest finite value when it lies between the overflowed
	 * result and the infinity (IEEE 754-2008 4.4 / C23 F.3): toward
	 * zero always, downward for a positive result, upward for a
	 * negative one. */
	if (e + (k - 1) > ts->emax) {
		R->fe |= FE_OVERFLOW | FE_INEXACT;
		R->en = ERANGE;
		if (rm == 0 || rm == 4 || (rm == 1 && R->m.sign) ||
		    (rm == 2 && !R->m.sign)) {
			R->kind = K_INF;
			R->sgn = R->m.sign;
			return 1;
		}
		memset(dig, '9', (size_t)ts->p);
		dig[ts->p] = '\0';
		e = (long)ts->emax - ts->p + 1;
		if (eout)
			*eout = e;
		return 0;
	}
	/* underflow: e + (k-1) < emin -> round to the subnormal quantum
	 * (etiny = emin - (p-1)); gradual underflow keeps the value */
	if (e + (k - 1) < ts->emin) {
		long etiny = ts->emin - (long)ts->p + 1;
		long tkeep = e - etiny + k;	/* digits kept */
		mpd_t tmp;
		int inex2;

		if (tkeep < 1)
			tkeep = 1;
		mpd_set(&tmp, R->m.sign, dig, e);
		inex2 = mpd_round(dig, cap, &e, &tmp, (int)tkeep, rm);
		if (inex2)
			R->fe |= FE_INEXACT;
		k = (int)strlen(dig);
		if (e < etiny) {
			/* below one quantum: zero or minsub */
			int up = 0;

			if (e == etiny - 1) {
				if (dig[0] >= '6')
					up = 1;
				else if (dig[0] == '5' &&
					 (rm == 2 ? !R->m.sign :
					  rm == 1 ? R->m.sign : rm == 4))
					up = 1;
			}
			if (up) {
				dig[0] = '1';
				dig[1] = 0;
				e = etiny;
				R->fe |= FE_UNDERFLOW | FE_INEXACT;
			} else {
				res_zero(R, R->m.sign);
				R->fe |= FE_UNDERFLOW | FE_INEXACT;
				R->en = ERANGE;
				/* inexact underflow to zero keeps the
				 * smallest quantum (etiny), not the
				 * preferred exponent */
				if (eout)
					*eout = etiny;
				return 1;
			}
		} else if (inex || inex2 || R->inex_op) {
			/* inexact subnormal: express the result at the
			 * smallest quantum (etiny), never a shorter
			 * coefficient (IEEE 754-2008 5.2) */
			while (e > etiny) {
				dig[k] = '0';
				k++;
				e--;
			}
			dig[k] = 0;
			R->fe |= FE_UNDERFLOW;
		}
	}
	if (eout)
		*eout = e;
	return 0;
}

/* R = k * pi / den (divpi: R = k / den, a plain fraction) */
static void res_pi_frac(res_t *R, int w, int sgn, long k, long den, int divpi)
{
	mpd_t t, u;
	int p = TS[w].p;

	R->kind = K_FIN;
	if (divpi) {
		mpd_set_ui(&R->m, (unsigned long long)k);
		mpd_div_ui(&R->m, &R->m, (unsigned)den, p);
	} else {
		mpd_get_pi(&t, p);
		if (k != 1) {
			mpd_set_ui(&u, (unsigned long long)k);
			mpd_mul(&t, &t, &u, p);
		}
		mpd_div_ui(&R->m, &t, (unsigned)den, p);
	}
	R->m.sign = sgn;
}

/* is the value exactly 1 (or exactly -1 when neg)? */
static int dv_is_one(const dval_t *d, int neg)
{
	mpd_t one;

	if (d->i.cls != 1)
		return 0;
	mpd_set_ui(&one, 1);
	if (neg)
		mpd_neg(&one);
	return mpd_cmp(&d->v, &one) == 0;
}

/* |x| vs 1: -1 / 0 / 1 (inf -> 1) */
static int dv_abs_one(const dval_t *d)
{
	mpd_t one;

	if (d->i.cls == 0)
		return -1;
	if (d->i.cls != 1)
		return 1;
	mpd_set_ui(&one, 1);
	return mpd_cmp_abs(&d->v, &one);
}

/* odd integer? (y must be an integer value for a meaningful answer) */
static int dv_odd(const dval_t *d)
{
	const mpd_t *v = &d->v;
	int i;

	if (d->i.cls != 1 || v->n <= 0)
		return 0;
	if (v->exp > 0)
		return 0;	/* |y| is a multiple of 10: even */
	if (v->exp == 0)
		return (v->d[v->n - 1] & 1) != 0;
	/* exp < 0: an integer only when the coefficient carries enough
	 * trailing zeros to cancel the negative exponent */
	i = -v->exp;
	if (v->n <= i)
		return 0;
	for (i = 0; i < -v->exp; i++)
		if (v->d[v->n - 1 - i] != 0)
			return 0;
	return (v->d[v->n - 1 + v->exp] & 1) != 0;
}

/* decode an exact integer value; 0 if not an integer or out of range */
static int dv_int_val(const dval_t *d, long long *out)
{
	const mpd_t *v = &d->v;
	long long val = 0;
	int i, m;

	if (d->i.cls != 1 || v->n <= 0)
		return 0;
	if (v->exp >= 0) {
		if (v->n + v->exp > 18)
			return 0;
		for (i = 0; i < v->n; i++)
			val = val * 10 + v->d[i];
		for (i = 0; i < v->exp; i++)
			val *= 10;
	} else {
		m = -v->exp;
		if (m >= v->n)
			return 0;
		for (i = m; i < v->n; i++)
			if (v->d[i] != 0)
				return 0;
		if (v->n - m > 18)
			return 0;
		for (i = 0; i < v->n; i++)
			val = val * 10 + v->d[i];
		for (i = 0; i < m; i++)
			val /= 10;
	}
	*out = DV_SIGN(d) ? -val : val;
	return 1;
}

/* k = log_b(1+x) when 1+x is an exact power of b (b = 2 or 10), else the
 * NO_EXACT_LOG sentinel. */
#define NO_EXACT_LOG (-0x7fffffffL - 1)

/* log_b(x) when x is an exact power of b (b = 2 or 10), else the sentinel.
 * x's digits are trailing-zero-stripped, so 10^K holds iff they are a
 * single 1, and 2^K iff K == 0 with digits 2^K or K < 0 with digits
 * exactly 5^(-K).  x is clobbered. */
static long mpd_exact_log_pow(mpd_t *x, int is2)
{
	mpd_t five, p;
	long k;
	int i, m;

	if (!is2) {
		/* 10^K iff the stripped digits are a single 1 */
		return (x->n == 1 && x->d[0] == 1) ? x->exp : NO_EXACT_LOG;
	}
	if (x->exp > 0)
		return NO_EXACT_LOG;	/* 2^K is never a multiple of 10 */
	if (x->exp == 0) {
		/* digits must be 2^K: halve until 1 */
		k = 0;
		while (!(x->n == 1 && x->d[0] == 1)) {
			mpd_t h;

			if ((x->d[x->n - 1] & 1) != 0 || ++k > 200)
				return NO_EXACT_LOG;
			mpd_div_ui(&h, x, 2, 64);
			*x = h;
		}
		return k;
	}
	/* x->exp < 0: digits must be exactly 5^(-x->exp) */
	m = (int)(-x->exp);
	if (m > 48)
		return NO_EXACT_LOG;
	mpd_set_ui(&five, 5);
	mpd_set_ui(&p, 1);
	for (i = 0; i < m; i++)
		mpd_mul(&p, &p, &five, 64);	/* exact: <= 34 digits */
	if (x->n == p.n && memcmp(x->d, p.d, (size_t)x->n) == 0)
		return x->exp;
	return NO_EXACT_LOG;
}

/* log_b(1+x) when 1+x is an exact power of b (b = 2 or 10), else the
 * sentinel.  1+x is computed exactly at prec 64 whenever its digit span
 * is small; a representable x with 1+x an exact power of 2 or 10 always
 * has a span of at most 35, so no exact case is missed. */
static long exact_log_base(const mpd_t *x, int is2)
{
	mpd_t u, one;
	long lo, hi;

	lo = x->exp < 0 ? x->exp : 0;
	hi = x->exp + x->n - 1;
	if (hi < 0)
		hi = 0;
	if (hi - lo + 1 > 48)
		return NO_EXACT_LOG;
	if (mpd_is_zero(x))
		return NO_EXACT_LOG;	/* 1+x == 1: log == 0, not a power */
	mpd_set_ui(&one, 1);
	mpd_add(&u, &one, x, 64);
	if (mpd_is_zero(&u) || mpd_is_neg(&u))
		return NO_EXACT_LOG;	/* x == -1: handled as a pole earlier */
	return mpd_exact_log_pow(&u, is2);
}

/* 2^n exactly by repeated squaring (n may be negative: 5^|n| * 10^n);
 * wp must exceed the digit count of every intermediate product */
static void mpd_pow2_exact(mpd_t *r, long long n, int wp)
{
	mpd_t b;
	long long m = n;

	if (m < 0)
		m = -m;
	mpd_set_ui(&b, n < 0 ? 5u : 2u);
	mpd_set_ui(r, 1);
	while (m) {
		if (m & 1)
			mpd_mul(r, r, &b, wp);
		m >>= 1;
		if (m)
			mpd_mul(&b, &b, &b, wp);
	}
	if (n < 0)
		r->exp = n;	/* 2^-m = 5^m * 10^-m */
}

static void engine_rest(int id, int w, const dval_t *x, const dval_t *y,
			long long n, res_t *R);
static void engine_rest2(int id, int w, const dval_t *x, const dval_t *y,
			 long long n, res_t *R);
static void engine_rest3(int id, int w, const dval_t *x, const dval_t *y,
			 long long n, res_t *R);
static void engine_rest4(int id, int w, const dval_t *x, const dval_t *y,
			 long long n, res_t *R);

/* ------------------------------------------------------------------ */
/* the engine: special values + core call                              */
/* ------------------------------------------------------------------ */
static void engine(int id, int w, const dval_t *x, const dval_t *y,
		   long long n, res_t *R)
{
	int p = TS[w].p;
	int wp = p + MPD_GUARD;
	mpd_t t, u;

	(void)n;

	switch (id) {
	/* ---- circular trig ---- */
	case F_SIN:
	case F_COS:
	case F_TAN:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			if (id == F_COS)
				mpd_set_ui(&R->m, 1);
			else
				res_zero(R, DV_SIGN(x));
			return;
		}
		if (DV_INF(x)) {
			res_edom(R);
			return;
		}
		if (id == F_SIN)
			mpd_sin(&R->m, &x->v, p);
		else if (id == F_COS)
			mpd_cos(&R->m, &x->v, p);
		else
			mpd_tan(&R->m, &x->v, p);
		R->inex_op = 1;	/* trig of a nonzero arg is op-inexact */
		return;

	case F_SINPI:
	case F_COSPI:
	case F_TANPI:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			res_edom(R);
			return;
		}
		if (DV_ZERO(x)) {
			if (id == F_COSPI) {
				if (mpd_cospi(&R->m, &x->v, p))
					R->inex_op = 1;
			} else {
				res_zero(R, DV_SIGN(x));
			}
			return;
		}
		if (id == F_TANPI) {
			int pole = 0;

			mpd_tanpi(&R->m, &x->v, p, &pole);
			if (pole)
				res_inf(R, R->m.sign, FE_DIVBYZERO, ERANGE);
			return;
		}
		if (id == F_SINPI)
			mpd_sinpi(&R->m, &x->v, p);
		else
			if (mpd_cospi(&R->m, &x->v, p))
				R->inex_op = 1;
		return;

	/* ---- inverse circular ---- */
	case F_ASIN:
	case F_ASINPI:
	case F_ACOS:
	case F_ACOSPI:
		if (arg_nan(x, R))
			return;
		if (id == F_ACOSPI && dv_is_one(x, 1)) {
			/* acospi(-1) = pi/pi = 1: exact, preferred exponent */
			mpd_set_ui(&R->m, 1);
			R->kind = K_FIN;
			return;
		}
		if (DV_INF(x) || dv_abs_one(x) > 0) {
			res_edom(R);
			return;
		}
		if (DV_ZERO(x)) {
			if (id == F_ASIN || id == F_ASINPI) {
				res_zero(R, DV_SIGN(x));
			} else if (id == F_ACOSPI) {
				mpd_set_ui(&u, 1);
				mpd_div_ui(&R->m, &u, 2, p);
				R->kind = K_FIN;
			} else {
				mpd_get_pi(&t, p);
				mpd_div_ui(&R->m, &t, 2, p);
				R->kind = K_FIN;
			}
			return;
		}
		if (id == F_ASIN || id == F_ASINPI)
			mpd_asin(&R->m, &x->v, p);
		else
			mpd_acos(&R->m, &x->v, p);
		if (id == F_ASIN || id == F_ACOS)
			R->inex_op = 1;
		if (id == F_ASINPI || id == F_ACOSPI) {
			mpd_get_pi(&t, p);
			mpd_div(&R->m, &R->m, &t, p);
		}
		return;
	default:
		engine_rest(id, w, x, y, n, R);
		return;
	}
}

static void engine_rest(int id, int w, const dval_t *x, const dval_t *y,
			long long n, res_t *R)
{
	int p = TS[w].p;
	int wp = p + MPD_GUARD;
	mpd_t t, u;

	(void)n;

	switch (id) {
	case F_ATAN:
	case F_ATANPI:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			res_zero(R, DV_SIGN(x));
			return;
		}
		if (DV_INF(x)) {
			if (id == F_ATANPI) {
				mpd_set_ui(&u, 1);
				mpd_div_ui(&R->m, &u, 2, p);
			} else {
				mpd_get_pi(&t, p);
				mpd_div_ui(&R->m, &t, 2, p);
			}
			R->kind = K_FIN;
			R->m.sign = DV_SIGN(x);
			return;
		}
		mpd_atan(&R->m, &x->v, p);
		if (id == F_ATAN)
			R->inex_op = 1;
		if (id == F_ATANPI) {
			mpd_get_pi(&t, p);
			mpd_div(&R->m, &R->m, &t, p);
		}
		return;

	case F_ATAN2:
	case F_ATAN2PI:
	{
		const dval_t *sw;
		int sy;

		/* the engine receives C's atan2(y, x) arguments in call
		 * order (first argument in x), so swap them here */
		sw = x;
		x = y;
		y = sw;
		sy = DV_SIGN(y);

		if (arg_nan(y, R) || arg_nan(x, R))
			return;
		if (DV_ZERO(y)) {
			/* x > 0 (incl +0, +inf): +-0; else +-pi */
			if (!DV_SIGN(x)) {
				res_zero(R, sy);
			} else {
				res_pi_frac(R, w, sy, 1, 1, id == F_ATAN2PI);
			}
			return;
		}
		if (DV_INF(y)) {
			if (DV_INF(x) && !DV_SIGN(x))
				res_pi_frac(R, w, sy, 1, 4, id == F_ATAN2PI);
			else if (DV_INF(x))
				res_pi_frac(R, w, sy, 3, 4, id == F_ATAN2PI);
			else
				res_pi_frac(R, w, sy, 1, 2, id == F_ATAN2PI);
			return;
		}
		if (DV_ZERO(x)) {
			res_pi_frac(R, w, sy, 1, 2, id == F_ATAN2PI);
			return;
		}
		if (DV_INF(x)) {
			if (!DV_SIGN(x))
				res_zero(R, sy);
			else
				res_pi_frac(R, w, sy, 1, 1, id == F_ATAN2PI);
			return;
		}
		if (id == F_ATAN2PI && mpd_cmp_abs(&y->v, &x->v) == 0) {
			res_pi_frac(R, w, sy, DV_SIGN(x) ? 3 : 1, 4, 1);
			return;
		}
		mpd_atan2(&R->m, &y->v, &x->v, p);
		if (id == F_ATAN2)
			R->inex_op = 1;
		if (id == F_ATAN2PI) {
			mpd_get_pi(&t, p);
			mpd_div(&R->m, &R->m, &t, p);
		}
		return;
	default:
		engine_rest2(id, w, x, y, n, R);
		return;
	}
	}
}


/* pole: +-inf with divide-by-zero + ERANGE */
static void res_pole(res_t *R, int sgn)
{
	res_inf(R, sgn, FE_DIVBYZERO, ERANGE);
}

static void res_qnan(res_t *R)
{
	res_nan(R, 0, 0);
}

static void res_one(res_t *R)
{
	R->kind = K_FIN;
	R->sgn = 0;
	mpd_set_ui(&R->m, 1);
}

static void res_two(res_t *R)
{
	R->kind = K_FIN;
	R->sgn = 0;
	mpd_set_ui(&R->m, 2);
}

static void engine_rest2(int id, int w, const dval_t *x, const dval_t *y,
			 long long n, res_t *R)
{
	int p = TS[w].p;
	int wp = p + MPD_GUARD;
	mpd_t t, u, one;

	mpd_set_ui(&one, 1);
	(void)n;

	switch (id) {
	/* ---- hyperbolic ---- */
	case F_SINH:
	case F_COSH:
	case F_TANH:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			if (id == F_COSH)
				mpd_set_ui(&R->m, 1);
			else
				res_zero(R, DV_SIGN(x));
			return;
		}
		if (DV_INF(x)) {
			if (id == F_TANH) {
				mpd_set_ui(&R->m, 1);
				R->m.sign = DV_SIGN(x);
			} else if (id == F_COSH) {
				res_inf(R, 0, 0, 0);
				return;
			} else {
				res_inf(R, DV_SIGN(x), 0, 0);
				return;
			}
			R->kind = K_FIN;
			return;
		}
		if (id == F_SINH)
			mpd_sinh(&R->m, &x->v, p);
		else if (id == F_COSH)
			mpd_cosh(&R->m, &x->v, p);
		else
			mpd_tanh(&R->m, &x->v, p);
		R->inex_op = 1;
		return;

	case F_ASINH:
	case F_ACOSH:
	case F_ATANH:
		if (arg_nan(x, R))
			return;
		if (id == F_ASINH) {
			if (DV_INF(x)) {
				res_inf(R, DV_SIGN(x), 0, 0);
				return;
			}
			if (DV_ZERO(x)) {
				res_zero(R, DV_SIGN(x));
				return;
			}
			mpd_asinh(&R->m, &x->v, p);
			R->inex_op = 1;	/* asinh of x != 0 is op-inexact */
			return;
		}
		if (id == F_ACOSH) {
			if (DV_INF(x)) {
				if (!DV_SIGN(x))
					res_inf(R, 0, 0, 0);
				else
					res_edom(R);
				return;
			}
			if (mpd_cmp(&x->v, &one) < 0) {
				res_edom(R);
				return;
			}
			mpd_acosh(&R->m, &x->v, p);
			R->inex_op = 1;	/* acosh of x > 1 is op-inexact */
			return;
		}
		/* atanh */
		if (DV_INF(x)) {
			res_edom(R);
			return;
		}
		if (mpd_cmp_abs(&x->v, &one) > 0) {
			res_edom(R);
			return;
		}
		if (mpd_cmp_abs(&x->v, &one) == 0) {
			res_pole(R, DV_SIGN(x));
			return;
		}
		if (DV_ZERO(x)) {
			res_zero(R, DV_SIGN(x));
			return;
		}
		mpd_atanh(&R->m, &x->v, p);
		R->inex_op = 1;	/* atanh of x != 0 is op-inexact */
	default:
		engine_rest3(id, w, x, y, n, R);
		return;
	}
}

static void engine_rest3(int id, int w, const dval_t *x, const dval_t *y,
			 long long n, res_t *R)
{
	int p = TS[w].p;
	int wp = p + MPD_GUARD;
	mpd_t t, u, one;

	mpd_set_ui(&one, 1);

	switch (id) {
	case F_EXP:
	case F_EXP10:
	case F_EXP2:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			if (!DV_SIGN(x))
				res_inf(R, 0, 0, 0);
			else
				res_zero(R, 0);
			return;
		}
		if (DV_ZERO(x)) {
			/* b^0 = 1 exactly (preferred exponent) */
			mpd_set_ui(&R->m, 1);
			return;
		}
		if (id == F_EXP) {
			mpd_exp(&R->m, &x->v, p);
			R->inex_op = 1;
		} else {
			long long nv;

			/* integer arguments: 10^n and 2^n are exact finite
			 * decimals, so compute them exactly instead of
			 * going through exp(n*ln b) */
			if (dv_int_val(x, &nv) && nv >= -340 && nv <= 340) {
				if (id == F_EXP10) {
					mpd_set_ui(&R->m, 1);
					R->m.exp = nv;
				} else {
					mpd_pow2_exact(&R->m, nv, 400);
				}
				return;
			}
			if (id == F_EXP10)
				mpd_get_ln10(&t, wp);
			else
				mpd_get_ln2(&t, wp);
			mpd_mul(&u, &x->v, &t, wp);
			mpd_exp(&R->m, &u, p);
			R->inex_op = 1;
		}
		return;

	case F_EXPM1:
	case F_EXP10M1:
	case F_EXP2M1:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			if (!DV_SIGN(x))
				res_inf(R, 0, 0, 0);
			else {
				mpd_set_ui(&R->m, 1);
				mpd_neg(&R->m);
			}
			return;
		}
		if (DV_ZERO(x)) {
			res_zero(R, DV_SIGN(x));
			return;
		}
		if (id == F_EXPM1) {
			mpd_expm1(&R->m, &x->v, p);
			R->inex_op = 1;
		} else {
			long long nv;

			/* integer arguments: b^n - 1 is an exact finite
			 * decimal for b = 2 and b = 10 */
			if (dv_int_val(x, &nv) && nv >= -340 && nv <= 340) {
				if (id == F_EXP10M1) {
					mpd_set_ui(&t, 1);
					t.exp = nv;	/* 10^n */
				} else {
					mpd_pow2_exact(&t, nv, 400);
				}
				mpd_sub(&R->m, &t, &one, 400);
				return;
			}
			if (id == F_EXP10M1)
				mpd_get_ln10(&t, wp);
			else
				mpd_get_ln2(&t, wp);
			mpd_mul(&u, &x->v, &t, wp);
			mpd_expm1(&R->m, &u, p);
			R->inex_op = 1;
		}
		return;

	case F_LOG:
	case F_LOG10:
	case F_LOG2:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			/* log(+-0) = -inf, divide-by-zero (Annex F) */
			res_pole(R, 1);
			return;
		}
		if (DV_INF(x) && DV_SIGN(x)) {
			res_edom(R);
			return;
		}
		if (DV_SIGN(x)) {
			res_edom(R);
			return;
		}
		if (DV_INF(x)) {
			res_inf(R, 0, 0, 0);
			return;
		}
		if (mpd_cmp(&x->v, &one) == 0) {
			mpd_zero(&R->m);
			return;
		}
		if (id == F_LOG10 || id == F_LOG2) {
			/* x an exact power of 10 / 2: exact log, preferred
			 * exponent (the ln decomposition normalizes 0.5 to
			 * m = 1.25 and would come out inexact) */
			mpd_t t;
			long lv;

			mpd_cpy(&t, &x->v);
			lv = mpd_exact_log_pow(&t, id == F_LOG2);
			if (lv != NO_EXACT_LOG) {
				mpd_set_si(&R->m, lv);
				R->kind = K_FIN;
				return;
			}
		}
		if (id == F_LOG)
			mpd_ln(&R->m, &x->v, p);
		else if (id == F_LOG10)
			mpd_log10(&R->m, &x->v, p);
		else
			mpd_log2(&R->m, &x->v, p);
		if (id == F_LOG)
			R->inex_op = 1;	/* ln of x != 1 is op-inexact */
		return;

	case F_LOG1P:
	case F_LOGP1:
	case F_LOG10P1:
	case F_LOG2P1:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			res_zero(R, DV_SIGN(x));
			return;
		}
		if (DV_INF(x)) {
			if (!DV_SIGN(x))
				res_inf(R, 0, 0, 0);
			else
				res_edom(R);
			return;
		}
		if (DV_SIGN(x)) {
			/* x < 0: only x == -1 is a pole, x < -1 a domain error */
			if (dv_is_one(x, 1)) {
				res_pole(R, 1);
				return;
			}
			if (mpd_cmp_abs(&x->v, &one) > 0) {
				res_edom(R);
				return;
			}
		}
		if (id == F_LOG10P1 || id == F_LOG2P1) {
			/* log_b(1+x) with 1+x an exact power of b: exact
			 * result, keep the preferred exponent */
			long k = exact_log_base(&x->v, id == F_LOG2P1);

			if (k != NO_EXACT_LOG) {
				mpd_set_si(&R->m, k);
				R->kind = K_FIN;
				return;
			}
		}
		/* ln(1+x) via the atanh series for |x| <= 1/2: keeps tiny and
		 * negative x exact where 1 + x would round to 1 */
		mpd_ln1p(&t, &x->v, p);
		if (id == F_LOG10P1) {
			mpd_get_ln10(&u, p);
			mpd_div(&R->m, &t, &u, p);
		} else if (id == F_LOG2P1) {
			mpd_get_ln2(&u, p);
			mpd_div(&R->m, &t, &u, p);
		} else {
			mpd_cpy(&R->m, &t);
			R->inex_op = 1;	/* ln1p of x != 0 is op-inexact */
		}
	default:
		engine_rest4(id, w, x, y, n, R);
		return;
	}
}
/* If |t| is exactly the k-th power of a decimal with at most prec digits,
 * replace the approximation *r with that exact root (minimal coefficient):
 * an exactly representable root is an exact result and keeps the preferred
 * exponent (IEEE 754-2008 5.2). */
static void rootn_snap(mpd_t *r, const mpd_t *t, long long k, int prec)
{
	mpd_t cand, u;
	char dig[MPD_CAP + 8];
	long e;

	if (k < 2 || k > 65536 || mpd_is_zero(t))
		return;
	if (prec * k > 2000)
		return;
	mpd_round(dig, sizeof dig, &e, r, prec, 0);
	mpd_set(&cand, 0, dig, e);
	mpd_pown(&u, &cand, k, prec * k);
	if (mpd_cmp_abs(&u, t) == 0)
		mpd_cpy(r, &cand);
}

static void engine_rest4(int id, int w, const dval_t *x, const dval_t *y,
			 long long n, res_t *R)
{
	int p = TS[w].p;
	int wp = p + MPD_GUARD;
	mpd_t t, u, one;

	mpd_set_ui(&one, 1);

	switch (id) {
	case F_CBRT:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			res_inf(R, DV_SIGN(x), 0, 0);
			return;
		}
		if (DV_ZERO(x)) {
			/* cbrt(+-0) = +-0 (Annex F) */
			res_zero(R, DV_SIGN(x));
			R->ideal = ideal_root((long)x->i.exp, 3);
			return;
		}
		R->ideal = ideal_root((long)x->i.exp, 3);
		if (DV_SIGN(x)) {
			/* rootn is defined for positive x only: use |x| */
			mpd_t ax;

			mpd_cpy(&ax, &x->v);
			mpd_neg(&ax);
			mpd_rootn(&R->m, &ax, 3, p);
			rootn_snap(&R->m, &ax, 3, p);
			mpd_neg(&R->m);
		} else {
			mpd_rootn(&R->m, &x->v, 3, p);
			rootn_snap(&R->m, &x->v, 3, p);
		}
		return;

	case F_RSQRT:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			res_pole(R, 0);
			return;
		}
		if (DV_INF(x)) {
			if (DV_SIGN(x)) {
				res_edom(R);
				return;
			}
			res_zero(R, 0);
			return;
		}
		if (DV_SIGN(x)) {
			/* rsqrt of a negative finite value is NaN (invalid) */
			res_edom(R);
			return;
		}
		mpd_sqrt(&t, &x->v, wp);
		mpd_div(&R->m, &one, &t, p);
		return;

	case F_HYPOT:
		if (DV_INF(x) || DV_INF(y)) {
			res_inf(R, 0, 0, 0);
			return;
		}
		if (arg_nan(x, R) || arg_nan(y, R))
			return;
		if (DV_ZERO(x) && DV_ZERO(y)) {
			res_zero(R, 0);
			return;
		}
		{
			mpd_t *ts, *us, q, s2;
			const mpd_t *bb;
			int e2, cap = MPD_CAP - MPD_GUARD - 2;

			mpd_mul(&t, &x->v, &x->v, wp);
			mpd_mul(&u, &y->v, &y->v, wp);
			ts = &t;
			us = &u;
			bb = &y->v;
			if (mpd_cmp_abs(&x->v, &y->v) > 0) {
				bb = &x->v;
				ts = &u;
				us = &t;
			}
			/* *ts = smaller square, *us = larger square */
			if (ts->n > 0 && us->n > 0 &&
			    mpd_dexp(ts) < mpd_dexp(us) - wp) {
				e2 = p + (int)(mpd_dexp(us) - mpd_dexp(ts))
				     + MPD_GUARD + 4;
				if (e2 > cap) {
					/* beyond the coefficient budget the
					 * ratio is far below the half-ulp
					 * of |b|: the result rounds to |b|,
					 * but the operation is inexact */
					mpd_cpy(&R->m, bb);
					R->m.sign = 0;
					R->inex_op = 1;
					R->ideal = (x->i.exp < y->i.exp) ?
						   x->i.exp : y->i.exp;
					return;
				}
				/* hypot = |b| * sqrt(1 + a^2/b^2) with the
				 * ratio computed at extended precision so
				 * the 1 + q add keeps q */
				mpd_div(&q, ts, us, e2);
				mpd_set_ui(&s2, 1);
				mpd_add(&s2, &s2, &q, e2);
				mpd_sqrt(&q, &s2, e2);
				mpd_mul(&R->m, bb, &q, e2);
				R->m.sign = 0;
				R->ideal = (x->i.exp < y->i.exp) ?
					   x->i.exp : y->i.exp;
				return;
			}
			mpd_add(&t, &t, &u, wp);
			mpd_sqrt(&R->m, &t, p);
			return;
		}

	case F_POW:
		/* pow(x, +-0) == 1 and pow(+1, y) == 1 even for NaN/inf */
		if (DV_ZERO(y)) {
			res_one(R);
			return;
		}
		if (dv_is_one(x, 0)) {
			res_one(R);
			/* exact 1 keeps the preferred exponent
			 * floor(y*Q(x)) (IEEE 754-2008 9.2) */
			if (y->i.cls == 1)
				R->ideal = ideal_yq(&y->v, (long)x->i.exp, p);
			return;
		}
		if (arg_nan(x, R) || arg_nan(y, R))
			return;
		if (DV_ZERO(x)) {
			int s = DV_SIGN(x) && dv_odd(y);

			if (DV_SIGN(y))
				res_pole(R, s);
			else
				res_zero(R, s);
			return;
		}
		if (DV_INF(x)) {
			int s = DV_SIGN(x) ? dv_odd(y) : 0;

			if (DV_SIGN(y)) {
				res_zero(R, s);
				return;
			}
			res_inf(R, s, 0, 0);
			return;
		}
		if (DV_INF(y)) {
			int gt = mpd_cmp_abs(&x->v, &one) > 0;

			if (gt != DV_SIGN(y))
				res_inf(R, 0, 0, 0);
			else
				res_zero(R, 0);
			return;
		}
		{
			long long k;

			/* exact integer exponent: square-and-multiply is
			   correctly rounded where exp(y*ln(x)) is not */
			if (dv_int_val(y, &k) && k >= -65536 && k <= 65536) {
				t = x->v;
				if (DV_SIGN(x))
					mpd_neg(&t);
				mpd_pown(&R->m, &t, k, p);
				if (DV_SIGN(x) && (k & 1))
					mpd_neg(&R->m);
				/* exact powers keep the preferred exponent
				 * floor(y*Q(x)) (IEEE 754-2008 9.2) */
				R->ideal = x->i.exp * k;
				return;
			}
		}
		if (DV_SIGN(x)) {
			if (!dv_is_int(y)) {
				res_edom(R);
				return;
			}
			if (mpd_cmp_abs(&x->v, &one) == 0) {
				/* |x| == 1: the result is exactly +-1 for
				 * any integer exponent, however large */
				res_one(R);
				if (dv_odd(y))
					mpd_neg(&R->m);
				if (y->i.cls == 1)
					R->ideal = ideal_yq(&y->v,
							    (long)x->i.exp, p);
				return;
			}
			t = x->v;
			mpd_neg(&t);
			mpd_pow(&R->m, &t, &y->v, p);
			if (dv_odd(y))
				mpd_neg(&R->m);
			R->inex_op = 1;
			return;
		}
		mpd_pow(&R->m, &x->v, &y->v, p);
		R->inex_op = 1;
		return;

	case F_POWR:
		if (arg_nan(x, R) || arg_nan(y, R))
			return;
		if (DV_ZERO(x)) {
			if (DV_ZERO(y)) {
				res_qnan(R);
				return;
			}
			if (DV_SIGN(y)) {
				res_pole(R, 0);
				return;
			}
			res_zero(R, 0);
			return;
		}
		if (dv_is_one(x, 0)) {
			if (DV_INF(y)) {
				res_qnan(R);
				return;
			}
			res_one(R);
			/* exact 1 keeps the preferred exponent
			 * floor(y*Q(x)) (IEEE 754-2008 9.2) */
			if (y->i.cls == 1)
				R->ideal = ideal_yq(&y->v, (long)x->i.exp, p);
			return;
		}
		if (DV_SIGN(x)) {
			res_edom(R);
			return;
		}
		if (DV_INF(x)) {
			if (DV_ZERO(y)) {
				res_qnan(R);
				return;
			}
			if (DV_SIGN(y)) {
				res_zero(R, 0);
				return;
			}
			res_inf(R, 0, 0, 0);
			return;
		}
		if (DV_ZERO(y)) {
			/* powr(x, +-0) == 1 for finite nonzero x */
			res_one(R);
			return;
		}
		if (DV_INF(y)) {
			int gt = mpd_cmp(&x->v, &one) > 0;

			if (gt != DV_SIGN(y))
				res_inf(R, 0, 0, 0);
			else
				res_zero(R, 0);
			return;
		}
		{
			long long k;

			/* integer exponent: route through pown so exact
			 * powers keep the preferred exponent */
			if (dv_int_val(y, &k) && k >= -65536 && k <= 65536) {
				mpd_pown(&R->m, &x->v, k, p);
				R->ideal = x->i.exp * k;
				return;
			}
		}
		mpd_pow(&R->m, &x->v, &y->v, p);
		R->inex_op = 1;
		return;

	case F_POWN:
		if (n == 0) {
			res_one(R);
			return;
		}
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			int s = DV_SIGN(x) && (n & 1);

			if (n < 0)
				res_pole(R, s);
			else
				res_zero(R, s);
			return;
		}
		if (DV_INF(x)) {
			int s = DV_SIGN(x) && (n & 1);

			if (n > 0)
				res_inf(R, s, 0, 0);
			else
				res_zero(R, s);
			return;
		}
		if (dv_is_one(x, 0)) {
			res_one(R);
			R->ideal = x->i.exp * n;
			return;
		}
		if (dv_is_one(x, 1)) {
			res_one(R);
			R->ideal = x->i.exp * n;
			if (n & 1)
				mpd_neg(&R->m);
			return;
		}
		t = x->v;
		if (DV_SIGN(x))
			mpd_neg(&t);
		mpd_pown(&R->m, &t, n, p);
		R->ideal = x->i.exp * n;
		if (DV_SIGN(x) && (n & 1))
			mpd_neg(&R->m);
		return;

	case F_ROOTN:
		if (n == 0) {
			res_edom(R);
			return;
		}
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			int s = DV_SIGN(x) && (n & 1);

			if (n < 0)
				res_pole(R, s);
			else {
				res_zero(R, s);
				R->ideal = ideal_root((long)x->i.exp, n);
			}
			return;
		}
		if (DV_INF(x)) {
			int s = (n & 1) ? DV_SIGN(x) : 0;

			if (n > 0)
				res_inf(R, s, 0, 0);
			else
				res_zero(R, s);
			return;
		}
		if (DV_SIGN(x) && !(n & 1)) {
			res_edom(R);
			return;
		}
		t = x->v;
		if (DV_SIGN(x))
			mpd_neg(&t);
		if (n > 0) {
			R->ideal = ideal_root((long)x->i.exp, n);
			mpd_rootn(&R->m, &t, n, p);
			rootn_snap(&R->m, &t, n, p);
		} else {
			/* rootn(x, n) = 1 / rootn(x, -n): take the
			 * positive root (snapped exact when exact) and
			 * reciprocate, so exact roots keep the short
			 * cohort and stay exact like the n > 0 path */
			mpd_rootn(&u, &t, -n, p);
			rootn_snap(&u, &t, -n, p);
			mpd_div(&R->m, &one, &u, p);
		}
		if (DV_SIGN(x) && (n & 1))
			mpd_neg(&R->m);
		return;

	case F_COMPOUNDN:
		if (DV_INF(x) && DV_SIGN(x)) {
			/* x = -inf < -1: a domain error for every n,
			 * including n == 0 (C23 7.12.7.2, F.10.4.2) */
			res_edom(R);
			return;
		}
		if (n == 0) {
			res_one(R);
			return;
		}
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			res_one(R);
			return;
		}
		if (dv_is_one(x, 1)) {
			if (n > 0)
				res_zero(R, 0);
			else
				res_pole(R, 0);
			return;
		}
		if (DV_INF(x)) {
			if (n > 0)
				res_inf(R, 0, 0, 0);
			else
				res_zero(R, 0);
			return;
		}
		mpd_add(&t, &one, &x->v, wp);
		if (t.sign && t.n > 0) {
			/* (1+x) < 0 is the only domain error; x == -1 is
			 * handled above as a pole */
			res_edom(R);
			return;
		}
		R->ideal = t.exp * n;
		mpd_pown(&R->m, &t, n, p);
		return;

	case F_ERF:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			res_one(R);
			if (DV_SIGN(x))
				mpd_neg(&R->m);
			return;
		}
		if (DV_ZERO(x)) {
			res_zero(R, DV_SIGN(x));
			return;
		}
		mpd_erf(&R->m, &x->v, p);
		R->inex_op = 1;	/* erf of x != 0 is op-inexact */
		return;

	case F_ERFC:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			if (DV_SIGN(x)) {
				res_two(R);
				return;
			}
			res_zero(R, 0);
			return;
		}
		if (DV_ZERO(x)) {
			res_one(R);
			return;
		}
		mpd_erfc(&R->m, &x->v, p);
		R->inex_op = 1;	/* erfc of z != 0 is op-inexact */
		return;

	case F_TGAMMA:
		if (arg_nan(x, R))
			return;
		if (DV_ZERO(x)) {
			res_pole(R, DV_SIGN(x));
			return;
		}
		if (DV_INF(x)) {
			if (DV_SIGN(x)) {
				res_edom(R);
				return;
			}
			res_inf(R, 0, 0, 0);
			return;
		}
		if (DV_SIGN(x) && dv_is_int(x)) {
			res_edom(R);
			return;
		}
		{
			long long nv;

			/* positive integer: Gamma(n) = (n-1)! exactly */
			if (dv_int_val(x, &nv) && nv > 2 && nv <= 300) {
				mpd_t f;
				int i;

				mpd_set_ui(&R->m, 1);
				for (i = 2; i < nv; i++) {
					mpd_set_ui(&f, (unsigned)i);
					mpd_mul(&R->m, &R->m, &f, 700);
				}
				return;
			}
		}
		mpd_tgamma_core(&R->m, &x->v, p);
		return;

	case F_LGAMMA:
		if (arg_nan(x, R))
			return;
		if (DV_INF(x)) {
			/* lgamma(+-inf) = +inf: not a pole */
			res_inf(R, 0, 0, 0);
			return;
		}
		if (DV_ZERO(x) || (DV_SIGN(x) && dv_is_int(x))) {
			res_pole(R, 0);
			return;
		}
		mpd_lgamma_core(&R->m, &x->v, p);
		return;
	}
}

/* ------------------------------------------------------------------ */
/* public entry points: BID in, BID out                                */
/* ------------------------------------------------------------------ */

/* build the exact mpd value from the decoded info */
static void dv_load(dval_t *d)
{
	if (d->i.cls == 1)
		mpd_set(&d->v, d->i.sign, d->i.digits, d->i.exp);
	else
		mpd_zero(&d->v);
}

static void run_flags(const res_t *R)
{
	if (R->fe)
		feraiseexcept(R->fe);
	if (R->en)
		errno = R->en;
}

/* encode a finite res_t: rounding, overflow, underflow */
static unsigned int fin32(res_t *R)
{
	char dig[40];
	long e;

	enc_fin(0, R, dig, sizeof dig, &e);
	run_flags(R);
	if (R->kind == K_INF)
		return R->sgn ? 0xf8000000u : 0x78000000u;
	if (mpd_is_zero(&R->m))
		/* zero with its preferred exponent (IEEE 754-2008 9.2) */
		return (R->sgn ? 0x80000000u : 0u) |
		       ((unsigned int)(e + 101) << 23);
	return __c23_bid32_encode(R->m.sign, 1, dig, e);
}

static unsigned long long fin64(res_t *R)
{
	char dig[40];
	long e;

	enc_fin(1, R, dig, sizeof dig, &e);
	run_flags(R);
	if (R->kind == K_INF)
		return R->sgn ? 0xf800000000000000ull : 0x7800000000000000ull;
	if (mpd_is_zero(&R->m))
		/* zero with its preferred exponent (IEEE 754-2008 9.2) */
		return (R->sgn ? 0x8000000000000000ull : 0ull) |
		       ((unsigned long long)(e + 398) << 53);
	return __c23_bid64_encode(R->m.sign, 1, dig, e);
}

static void fin128(res_t *R, __c23_bid128_t *r)
{
	char dig[40];
	long e;

	enc_fin(2, R, dig, sizeof dig, &e);
	run_flags(R);
	if (R->kind == K_INF) {
		r->lo = 0;
		r->hi = R->sgn ? 0xf800000000000000ull : 0x7800000000000000ull;
	} else if (mpd_is_zero(&R->m)) {
		r->lo = 0;
		/* zero with its preferred exponent (IEEE 754-2008 9.2) */
		r->hi = (R->sgn ? 0x8000000000000000ull : 0ull) |
			((unsigned long long)(e + 6176) << 49);
	} else {
		__c23_bid128_encode(r, R->m.sign, 1, dig, e);
	}
}

__c23_bid32_t __c23_trans_run32(int id, __c23_bid32_t x,
				__c23_bid32_t y, long long n)
{
	res_t R;
	dval_t X, Y;

	__c23_bid32_decode(&X.i, x);
	dv_load(&X);
	__c23_bid32_decode(&Y.i, y);
	dv_load(&Y);

	R.kind = K_FIN;
	R.sgn = 0;
	R.fe = 0;
	R.inex_op = 0;
	R.ideal = 0;
	R.en = 0;
	mpd_zero(&R.m);
	engine(id, 0, &X, &Y, n, &R);

	run_flags(&R);
	if (R.kind == K_NAN)
		return 0x7c000000u;
	if (R.kind == K_INF)
		return R.sgn ? 0xf8000000u : 0x78000000u;
	return fin32(&R);
}

__c23_bid64_t __c23_trans_run64(int id, __c23_bid64_t x,
				__c23_bid64_t y, long long n)
{
	res_t R;
	dval_t X, Y;

	__c23_bid64_decode(&X.i, x);
	dv_load(&X);
	__c23_bid64_decode(&Y.i, y);
	dv_load(&Y);

	R.kind = K_FIN;
	R.sgn = 0;
	R.fe = 0;
	R.inex_op = 0;
	R.ideal = 0;
	R.en = 0;
	mpd_zero(&R.m);
	engine(id, 1, &X, &Y, n, &R);

	run_flags(&R);
	if (R.kind == K_NAN)
		return 0x7c00000000000000ull;
	if (R.kind == K_INF)
		return R.sgn ? 0xf800000000000000ull : 0x7800000000000000ull;
	return fin64(&R);
}

void __c23_trans_run128(int id, const __c23_bid128_t *x,
			const __c23_bid128_t *y, long long n,
			__c23_bid128_t *r)
{
	res_t R;
	dval_t X, Y;

	__c23_bid128_decode(&X.i, x);
	dv_load(&X);
	__c23_bid128_decode(&Y.i, y);
	dv_load(&Y);

	R.kind = K_FIN;
	R.sgn = 0;
	R.en = 0;
	R.fe = 0;
	R.inex_op = 0;
	R.ideal = 0;
	mpd_zero(&R.m);
	engine(id, 2, &X, &Y, n, &R);

	run_flags(&R);
	if (R.kind == K_NAN) {
		__c23_bid128_encode(r, 0, 3, "0", 0);
		return;
	}
	if (R.kind == K_INF) {
		r->lo = 0;
		r->hi = R.sgn ? 0xf800000000000000ull : 0x7800000000000000ull;
		return;
	}
	fin128(&R, r);
}
