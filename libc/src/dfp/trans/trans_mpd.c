/* trans_mpd.c — multi-precision decimal core for PH3-DFP-TRANS.
 *
 * Schoolbook arithmetic on digit arrays; every operation rounds its result
 * to prec + MPD_GUARD digits (round-half-even) so series and Newton
 * iterations keep `prec` correct digits.  See trans_mpd.h for the
 * representation.  Only ISO C: no VLAs, no compound literals.
 */
#include "trans_mpd.h"

/* ---- small array helpers (digits, most significant first) --------------- */

static int arr_cmp(const unsigned char *a, int na, const unsigned char *b, int nb)
{
	int i;

	if (na != nb)
		return na < nb ? -1 : 1;
	for (i = 0; i < na; i++) {
		if (a[i] != b[i])
			return a[i] < b[i] ? -1 : 1;
	}
	return 0;
}

/* r = a + b; returns final carry (one digit shifted out at the top) */
static int arr_add(unsigned char *r, const unsigned char *a, int na,
		   const unsigned char *b, int nb)
{
	int n = (na > nb) ? na : nb;
	int i, carry = 0;

	for (i = 0; i < n; i++) {
		int s = carry;
		if (i < na)
			s += a[na - 1 - i];
		if (i < nb)
			s += b[nb - 1 - i];
		carry = (s >= 10);
		r[n - 1 - i] = (unsigned char)(carry ? s - 10 : s);
	}
	return carry;
}

/* r = a - b; requires a >= b (as magnitudes) */
static void arr_sub(unsigned char *r, const unsigned char *a, int na,
		    const unsigned char *b, int nb)
{
	int i, borrow = 0;

	for (i = 0; i < na; i++) {
		int d = a[na - 1 - i] - borrow - (i < nb ? b[nb - 1 - i] : 0);
		borrow = (d < 0);
		r[na - 1 - i] = (unsigned char)(borrow ? d + 10 : d);
	}
}

/* ---- basics -------------------------------------------------------------- */

void mpd_zero(mpd_t *x)
{
	x->n = 0;
	x->sign = 0;
	x->exp = 0;
}

void mpd_cpy(mpd_t *r, const mpd_t *a)
{
	*r = *a;
}

static void mpd_norm(mpd_t *x)
{
	int i, lead, trail;

	if (x->n == 0) {
		x->sign = 0;
		x->exp = 0;
		return;
	}
	lead = 0;
	while (lead < x->n && x->d[lead] == 0)
		lead++;
	if (lead == x->n) {
		x->n = 0;
		x->sign = 0;
		x->exp = 0;
		return;
	}
	if (lead) {
		for (i = 0; i < x->n; i++)
			x->d[i] = x->d[lead + i];
		x->n -= lead;
		x->exp += lead;
	}
	trail = 0;
	while (trail < x->n && x->d[x->n - 1 - trail] == 0)
		trail++;
	x->n -= trail;
	x->exp += trail;
	if (x->n == 0) {
		x->sign = 0;
		x->exp = 0;
	}
}

void mpd_set(mpd_t *r, int sign, const char *digits, long exp)
{
	int n = 0, i;

	while (digits[n])
		n++;
	for (i = 0; i < n; i++)
		r->d[i] = (unsigned char)(digits[i] - '0');
	r->n = n;
	r->sign = sign;
	r->exp = exp;
	mpd_norm(r);
}

void mpd_set_ui(mpd_t *r, unsigned long long v)
{
	int n = 0, i;

	if (v == 0) {
		mpd_zero(r);
		return;
	}
	while (v) {
		r->d[n++] = (unsigned char)(v % 10);
		v /= 10;
	}
	for (i = 0; i < n / 2; i++) {
		unsigned char c = r->d[i];
		r->d[i] = r->d[n - 1 - i];
		r->d[n - 1 - i] = c;
	}
	r->n = n;
	r->sign = 0;
	r->exp = 0;
}

void mpd_set_si(mpd_t *r, long long v)
{
	unsigned long long u;

	if (v < 0)
		u = -(unsigned long long)v;
	else
		u = (unsigned long long)v;
	mpd_set_ui(r, u);
	if (v < 0 && r->n)
		r->sign = 1;
}

int mpd_is_zero(const mpd_t *a)
{
	return a->n == 0;
}

int mpd_is_neg(const mpd_t *a)
{
	return a->sign != 0;
}

int mpd_cmp_abs(const mpd_t *a, const mpd_t *b)
{
	int da, db, i, nn;

	if (a->n == 0 && b->n == 0)
		return 0;
	if (a->n == 0)
		return -1;
	if (b->n == 0)
		return 1;
	da = a->exp + a->n - 1;
	db = b->exp + b->n - 1;
	if (da != db)
		return da < db ? -1 : 1;
	/* same dexp: leading digits align; pad the shorter with zeros */
	nn = a->n > b->n ? a->n : b->n;
	for (i = 0; i < nn; i++) {
		int x = i < a->n ? a->d[i] : 0;
		int y = i < b->n ? b->d[i] : 0;
		if (x != y)
			return x < y ? -1 : 1;
	}
	return 0;
}

int mpd_cmp(const mpd_t *a, const mpd_t *b)
{
	int c;

	if (a->n == 0 && b->n == 0)
		return 0;
	if (a->n == 0)
		return b->sign ? 1 : -1;
	if (b->n == 0)
		return a->sign ? -1 : 1;
	if (a->sign != b->sign)
		return a->sign ? -1 : 1;
	c = mpd_cmp_abs(a, b);
	return a->sign ? -c : c;
}

void mpd_neg(mpd_t *x)
{
	if (x->n)
		x->sign ^= 1;
}

long mpd_dexp(const mpd_t *a)
{
	if (a->n == 0)
		return 0;
	return a->exp + a->n - 1;
}

/* ------------------------------------------------------------------------ */
/* Round digit array a (n digits, most significant first) to keep digits,
 * half-even.  sticky: a nonzero digit was already dropped below position
 * keep by the caller.  Returns the resulting digit count (keep, or 1 on
 * carry-out with a[0] == 1) and adds the scale change to *exp.            */
static int round_he(unsigned char *a, int n, int keep, int sticky, long *exp)
{
	int i, up = 0, low;

	if (n <= keep)
		return n;
	low = sticky;
	for (i = keep + 1; !low && i < n; i++)
		low |= (a[i] != 0);
	if (a[keep] > 5)
		up = 1;
	else if (a[keep] == 5) {
		if (low)
			up = 1;
		else if (keep > 0 && (a[keep - 1] & 1))
			up = 1;
	}
	if (!up) {
		*exp += n - keep;
		return keep;
	}
	for (i = keep - 1; i >= 0; i--) {
		if (a[i] == 9) {
			a[i] = 0;
		} else {
			a[i]++;
			*exp += n - keep;
			return keep;
		}
	}
	a[0] = 1;
	*exp += n;
	return 1;
}

/* ---- addition / subtraction (both operands nonzero) ---------------------- */

static void mpd_addsub(mpd_t *r, const mpd_t *a, const mpd_t *b, int sub, int prec)
{
	int keep = prec + MPD_GUARD + 2;
	unsigned char ta[MPD_CAP + 2], tb[MPD_CAP + 2], sum[MPD_CAP + 4];
	int sn, sgn, i, sticky = 0;
	long hi, e, p;

	/* Both operands are placed into a keep-wide window anchored at the
	 * most significant position, so the right-alignment of arr_add and
	 * arr_cmp is exact no matter how far the exponents differ; digits
	 * below the window only contribute sticky. */
	hi = a->exp + a->n - 1;
	if (b->exp + (long)b->n - 1 > hi)
		hi = b->exp + b->n - 1;
	e = hi - keep + 1;

	for (i = 0; i < keep; i++)
		ta[i] = 0;
	for (i = 0; i < a->n; i++) {
		p = a->exp + (long)a->n - 1 - i;
		if (p < e) {
			for (; i < a->n; i++)
				if (a->d[i] != 0)
					sticky = 1;
			break;
		}
		ta[hi - p] = a->d[i];
	}
	for (i = 0; i < keep; i++)
		tb[i] = 0;
	for (i = 0; i < b->n; i++) {
		p = b->exp + (long)b->n - 1 - i;
		if (p < e) {
			for (; i < b->n; i++)
				if (b->d[i] != 0)
					sticky = 1;
			break;
		}
		tb[hi - p] = b->d[i];
	}

	if ((a->sign ^ b->sign ^ sub) == 0) {
		int carry = arr_add(sum, ta, keep, tb, keep);

		sn = keep;
		if (carry) {
			for (i = sn; i > 0; i--)
				sum[i] = sum[i - 1];
			sum[0] = 1;
			sn++;
		}
		sgn = a->sign;
	} else {
		int c = arr_cmp(ta, keep, tb, keep);

		if (c >= 0) {
			arr_sub(sum, ta, keep, tb, keep);
			sn = keep;
			sgn = a->sign;
		} else {
			arr_sub(sum, tb, keep, ta, keep);
			sn = keep;
			sgn = b->sign ^ sub;
		}
	}

	/* strip leading zeros (catastrophic cancellation; value unchanged) */
	while (sn > 0 && sum[0] == 0) {
		for (i = 1; i < sn; i++)
			sum[i - 1] = sum[i];
		sn--;
	}
	while (sn > 0 && sum[sn - 1] == 0) {
		sn--;
		e++;
	}
	if (sn == 0) {
		mpd_zero(r);
		return;
	}
	{
		long re = e;
		int rn = round_he(sum, sn, prec + MPD_GUARD, sticky, &re);
		r->n = rn;
		r->sign = sgn;
		r->exp = re;
		for (i = 0; i < rn; i++)
			r->d[i] = sum[i];
		mpd_norm(r);
	}
}

void mpd_add(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec)
{
	if (a->n == 0) {
		mpd_cpy(r, b);
		return;
	}
	if (b->n == 0) {
		mpd_cpy(r, a);
		return;
	}
	mpd_addsub(r, a, b, 0, prec);
}

void mpd_sub(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec)
{
	if (b->n == 0) {
		mpd_cpy(r, a);
		return;
	}
	if (a->n == 0) {
		mpd_cpy(r, b);
		mpd_neg(r);
		return;
	}
	mpd_addsub(r, a, b, 1, prec);
}

/* ---- multiplication -------------------------------------------------------- */

void mpd_mul(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec)
{
	unsigned char prod[2 * MPD_CAP + 8];
	int pn, i, k, li, rn;
	long re;
	int sgn;

	if (a->n == 0 || b->n == 0) {
		mpd_zero(r);
		return;
	}
	sgn = a->sign ^ b->sign;
	pn = a->n + b->n;
	for (i = 0; i < pn; i++)
		prod[i] = 0;
	for (i = 0; i < a->n; i++) {
		int av = a->d[a->n - 1 - i];
		int carry = 0;

		if (av == 0)
			continue;
		for (k = 0; k < b->n; k++) {
			int idx = pn - 1 - i - k;
			int s = prod[idx] + av * b->d[b->n - 1 - k] + carry;
			prod[idx] = (unsigned char)(s % 10);
			carry = s / 10;
		}
		for (k = b->n; carry; k++) {
			int idx = pn - 1 - i - k;
			int s = prod[idx] + carry;
			prod[idx] = (unsigned char)(s % 10);
			carry = s / 10;
		}
	}
	/* strip leading zeros (at most one for normalized inputs, but loop) */
	li = 0;
	while (li < pn && prod[li] == 0)
		li++;
	rn = pn - li;
	re = a->exp + b->exp;
	if (rn > prec + MPD_GUARD)
		rn = round_he(prod + li, rn, prec + MPD_GUARD, 0, &re);
	r->n = rn;
	r->sign = sgn;
	r->exp = re;
	for (i = 0; i < rn; i++)
		r->d[i] = prod[li + i];
	mpd_norm(r);
}

/* ---- division ----------------------------------------------------------- */

void mpd_div(mpd_t *r, const mpd_t *a, const mpd_t *b, int prec)
{
	unsigned char q[2 * MPD_CAP + 8];
	unsigned char rem[MPD_CAP + 4];
	unsigned char pr[MPD_CAP + 6];
	int nfrac = prec + MPD_GUARD + 2
	    + (b->n > a->n ? b->n - a->n : 0);
	int qn, i, j, rn, lz, total, d, bn, fin;
	long qe;
	int sgn;

	if (a->n == 0) {
		mpd_zero(r);
		return;
	}
	sgn = a->sign ^ b->sign;
	bn = b->n;
	total = a->n + nfrac;
	rn = 0;
	qn = 0;
	for (i = 0; i < total; i++) {
		/* rem = rem*10 + next digit of A (0 past the end) */
		rem[rn++] = (unsigned char)((i < a->n) ? a->d[i] : 0);
		/* quotient digit: largest d with b*d <= rem (rem < 10*b holds) */
		if (rn == 0) {
			d = 0;
		} else {
			d = 9;
			while (d > 0) {
				int j, carry = 0, c, pn2;
				for (j = 0; j < bn; j++) {
					int s = b->d[bn - 1 - j] * d + carry;
					pr[bn - 1 - j] = (unsigned char)(s % 10);
					carry = s / 10;
				}
				pn2 = bn;
				if (carry) {
					for (j = bn; j > 0; j--)
						pr[j] = pr[j - 1];
					pr[0] = (unsigned char)carry;
					pn2 = bn + 1;
				}
				c = arr_cmp(pr, pn2, rem, rn);
				if (c <= 0)
					break;
				d--;
			}
		}
		if (d > 0) {
			int j, carry = 0, pn2, lz2;
			for (j = 0; j < bn; j++) {
				int s = b->d[bn - 1 - j] * d + carry;
				pr[bn - 1 - j] = (unsigned char)(s % 10);
				carry = s / 10;
			}
			pn2 = bn;
			if (carry) {
				for (j = bn; j > 0; j--)
					pr[j] = pr[j - 1];
				pr[0] = (unsigned char)carry;
				pn2 = bn + 1;
			}
			arr_sub(rem, rem, rn, pr, pn2);
			lz2 = 0;
			while (lz2 < rn && rem[lz2] == 0)
				lz2++;
			if (lz2) {
				for (j = 0; j < rn - lz2; j++)
					rem[j] = rem[lz2 + j];
				rn -= lz2;
			}
		} else if (rn > 0 && rem[0] == 0) {
			for (j = 1; j < rn; j++)
				rem[j - 1] = rem[j];
			rn--;
		}
		q[qn++] = (unsigned char)d;
	}
	lz = 0;
	while (lz < qn && q[lz] == 0)
		lz++;
	{
		int dn = qn - lz;
		qe = a->exp - b->exp - nfrac;
		if (dn > prec + MPD_GUARD)
			fin = round_he(q + lz, dn, prec + MPD_GUARD, rn != 0, &qe);
		else
			fin = dn;
		r->n = fin;
		r->sign = sgn;
		r->exp = qe;
		for (i = 0; i < fin; i++)
			r->d[i] = q[lz + i];
	}
	mpd_norm(r);
}

/* ---- division / multiplication by small integers -------------------------- */

void mpd_div_ui(mpd_t *r, const mpd_t *a, unsigned v, int prec)
{
	unsigned char q[2 * MPD_CAP + 8];
	unsigned long long rem = 0;
	int nfrac = prec + MPD_GUARD + 2;
	int total = a->n + nfrac;
	int qn = 0, i, lz, fin;
	long qe;

	if (a->n == 0) {
		mpd_zero(r);
		return;
	}
	for (i = 0; i < total; i++) {
		unsigned long long cur = rem * 10 + ((i < a->n) ? a->d[i] : 0);
		q[qn++] = (unsigned char)(cur / v);
		rem = cur % v;
	}
	lz = 0;
	while (lz < qn && q[lz] == 0)
		lz++;
	{
		int dn = qn - lz;
		qe = a->exp - nfrac;
		if (dn > prec + MPD_GUARD)
			fin = round_he(q + lz, dn, prec + MPD_GUARD, rem != 0, &qe);
		else
			fin = dn;
		r->n = fin;
		r->sign = a->sign;
		r->exp = qe;
		for (i = 0; i < fin; i++)
			r->d[i] = q[lz + i];
	}
	mpd_norm(r);
}

void mpd_mul_ui(mpd_t *r, const mpd_t *a, unsigned v, int prec)
{
	mpd_t t;

	mpd_set_ui(&t, v);
	mpd_mul(r, a, &t, prec);
}

/* 2^k by square-and-multiply; every multiply rounds to prec + MPD_GUARD */
void mpd_mul_2k(mpd_t *r, const mpd_t *a, long k, int prec)
{
	mpd_t p, t;

	if (k == 0) {
		mpd_cpy(r, a);
		return;
	}
	if (k > 0) {
		mpd_cpy(&t, a);
		mpd_set_ui(&p, 2);
		while (k) {
			if (k & 1)
				mpd_mul(&t, &t, &p, prec);
			k >>= 1;
			if (k)
				mpd_mul(&p, &p, &p, prec);
		}
		mpd_cpy(r, &t);
	} else {
		mpd_set_ui(&t, 1);
		mpd_set_ui(&p, 2);
		k = -k;
		while (k) {
			if (k & 1)
				mpd_mul(&t, &t, &p, prec);
			k >>= 1;
			if (k)
				mpd_mul(&p, &p, &p, prec);
		}
		mpd_div(r, a, &t, prec);
	}
}

/* ---- square root (Newton) -------------------------------------------------- */

void mpd_sqrt(mpd_t *r, const mpd_t *a, int prec)
{
	int wp = prec + MPD_GUARD;
	mpd_t y, t;
	long e;
	int iters;

	if (a->n == 0) {
		mpd_zero(r);
		return;
	}
	/* initial guess: 2 * 10^(E/2) for x ~ d * 10^E, d in [1,10) */
	e = mpd_dexp(a);
	mpd_set(&y, 0, "2", e / 2);
	for (iters = 0; iters < 24; iters++) {
		mpd_cpy(&t, &y);
		mpd_div(&y, a, &y, wp);
		mpd_add(&y, &y, &t, wp);
		mpd_div_ui(&y, &y, 2, wp);
		if (mpd_cmp(&y, &t) == 0)
			break;
	}
	mpd_cpy(r, &y);
}

/* ---- constants ------------------------------------------------------------- */

/* atan(1/q) = sum_{k>=0} (-1)^k / ((2k+1) q^(2k+1)), q >= 5 */
static void mpd_atan_inv(mpd_t *r, int q, int prec)
{
	mpd_t t, t2, term, s;
	int k, sgn = 0;
	long stop;

	mpd_set_ui(&t, 1);
	mpd_div_ui(&t, &t, (unsigned)q, prec);
	mpd_cpy(&s, &t);
	stop = mpd_dexp(&s) - prec - MPD_GUARD - 4;
	mpd_mul(&t2, &t, &t, prec);
	for (k = 1;; k++) {
		mpd_mul(&t, &t, &t2, prec);
		mpd_div_ui(&term, &t, (unsigned)(2 * k + 1), prec);
		if (sgn)
			mpd_add(&s, &s, &term, prec);
		else
			mpd_sub(&s, &s, &term, prec);
		sgn ^= 1;
		if (mpd_dexp(&t) < stop)
			break;
	}
	mpd_cpy(r, &s);
}

/* atanh(1/q) = sum_{k>=0} 1 / ((2k+1) q^(2k+1)), q >= 3 */
static void mpd_atanh_inv(mpd_t *r, int q, int prec)
{
	mpd_t t, t2, term, s;
	int k;
	long stop;

	mpd_set_ui(&t, 1);
	mpd_div_ui(&t, &t, (unsigned)q, prec);
	mpd_cpy(&s, &t);
	stop = mpd_dexp(&s) - prec - MPD_GUARD - 4;
	mpd_mul(&t2, &t, &t, prec);
	for (k = 1;; k++) {
		mpd_mul(&t, &t, &t2, prec);
		mpd_div_ui(&term, &t, (unsigned)(2 * k + 1), prec);
		mpd_add(&s, &s, &term, prec);
		if (mpd_dexp(&t) < stop)
			break;
	}
	mpd_cpy(r, &s);
}

void mpd_const_pi(mpd_t *r, int prec)
{
	int wp = prec + MPD_GUARD;
	mpd_t a, b, t;

	mpd_atan_inv(&a, 5, wp);
	mpd_set_ui(&t, 4);
	mpd_mul(&a, &a, &t, wp);	/* 4*atan(1/5) */
	mpd_atan_inv(&b, 239, wp);
	mpd_sub(&a, &a, &b, wp);	/* 4*atan(1/5) - atan(1/239) = pi/4 */
	mpd_set_ui(&t, 4);
	mpd_mul(r, &a, &t, wp);
}

void mpd_const_ln2(mpd_t *r, int prec)
{
	int wp = prec + MPD_GUARD;
	mpd_t s, t;

	mpd_atanh_inv(&s, 3, wp);	/* ln 2 = 2 atanh(1/3) */
	mpd_set_ui(&t, 2);
	mpd_mul(r, &s, &t, wp);
}

void mpd_const_ln10(mpd_t *r, int prec)
{
	int wp = prec + MPD_GUARD;
	mpd_t a, b, t;

	mpd_const_ln2(&a, wp);
	mpd_set_ui(&t, 3);
	mpd_mul(&a, &a, &t, wp);	/* 3 ln 2 */
	mpd_atanh_inv(&b, 9, wp);	/* ln 10 = 3 ln 2 + 2 atanh(1/9) */
	mpd_set_ui(&t, 2);
	mpd_mul(&b, &b, &t, wp);
	mpd_add(r, &a, &b, wp);
}

/* ---- final rounding with the thread's decimal rounding mode -------------- */

int mpd_round(char *dig, int cap, long *e, const mpd_t *a, int prec, int m)
{
	unsigned char t[MPD_CAP + 2];
	int dn, i, up = 0, inex = 0;
	long de;
	mpd_t na;

	if (a->n == 0) {
		dig[0] = '0';
		dig[1] = '\0';
		*e = 0;
		return 0;
	}
	/* normalize the coefficient first: a padded value (trailing zeros
	 * from the working-precision series) must round like the minimal
	 * form, so exact results keep their natural digit count */
	na = *a;
	mpd_norm(&na);
	a = &na;
	if (a->n <= prec) {
		for (i = 0; i < a->n; i++)
			t[i] = a->d[i];
		dn = a->n;
		de = a->exp;
	} else {
		int rest = 0, d5 = a->d[prec];

		for (i = prec + 1; i < a->n; i++)
			rest |= (a->d[i] != 0);
		inex = 1;
		for (i = 0; i < prec; i++)
			t[i] = a->d[i];
		dn = prec;
		de = a->exp + a->n - prec;
		switch (m) {
		case 1:				/* toward -inf */
			up = a->sign;
			break;
		case 2:				/* toward +inf */
			up = !a->sign;
			break;
		case 3:				/* toward zero */
			up = 0;
			break;
		case 4:				/* ties away from zero */
			up = (d5 >= 5);
			break;
		default:			/* 0: half-even */
			up = (d5 > 5) || (d5 == 5 && (rest || (prec > 0 && (a->d[prec - 1] & 1))));
			break;
		}
	}
	if (up) {
		int carry = 1;

		for (i = dn - 1; i >= 0 && carry; i--) {
			int s = t[i] + 1;
			t[i] = (unsigned char)(s % 10);
			carry = s / 10;
		}
		if (carry) {
			/* value became 10^dn * 10^de = 10^(dn-1) * 10^(de+1):
			 * keep exactly dn digits, bump the exponent (IEEE
			 * 754-2008 5.2: an inexact result uses the minimum-
			 * exponent cohort member, never a shorter one) */
			t[0] = 1;
			for (i = 1; i < dn; i++)
				t[i] = 0;
			de++;
		}
	}
	/* preferred exponent for exact results only: strip trailing zeros
	 * (an inexact result must keep all prec digits) */
	if (!inex)
		while (dn > 1 && t[dn - 1] == 0) {
			dn--;
			de++;
		}
	if (dn > cap - 1)
		dn = cap - 1;	/* cannot happen for prec <= cap */
	for (i = 0; i < dn; i++)
		dig[i] = (char)('0' + t[i]);
	dig[dn] = '\0';
	*e = de;
	return inex;
}

/* ---- cached constants ------------------------------------------------------
 * The series above cost O(prec) multiplications, so the constants are
 * computed once per precision and reused (rounded down when a smaller
 * working precision asks for them). */
static mpd_t c_pi, c_ln2, c_ln10;
static int c_pi_ok, c_ln2_ok, c_ln10_ok;
static int c_pi_p, c_ln2_p, c_ln10_p;

static void cache_fetch(mpd_t *out, mpd_t *c, int *ok, int *cp, int prec,
			void (*fn)(mpd_t *, int))
{
	int keep = prec + MPD_GUARD;
	long e;

	if (!*ok || *cp < prec) {
		fn(c, prec);
		*cp = prec;
		*ok = 1;
	}
	if (*cp > keep) {
		/* round the cached value down to prec + MPD_GUARD digits */
		*out = *c;
		e = out->exp;
		out->n = round_he(out->d, out->n, keep, 0, &e);
		out->exp = e;
		mpd_norm(out);
	} else {
		*out = *c;
	}
}

void mpd_get_pi(mpd_t *r, int prec)
{
	cache_fetch(r, &c_pi, &c_pi_ok, &c_pi_p, prec, mpd_const_pi);
}

void mpd_get_ln2(mpd_t *r, int prec)
{
	cache_fetch(r, &c_ln2, &c_ln2_ok, &c_ln2_p, prec, mpd_const_ln2);
}

void mpd_get_ln10(mpd_t *r, int prec)
{
	cache_fetch(r, &c_ln10, &c_ln10_ok, &c_ln10_p, prec, mpd_const_ln10);
}
