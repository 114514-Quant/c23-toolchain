#ifdef __DEC32_MANT_DIG__
/* dfm_core.c — shared cores for the decimal <math.h> exact operations
 * (PH3-DFP-MATH): width dispatch, decode/pack, NaN propagation, rounding,
 * value comparison, exact addition and the add/mul/div/fma cores.
 *
 * All arithmetic is performed on the decoded value form (sign, cls,
 * coefficient bignum, exponent) of ../dfp_core.h, so every result is exact
 * until the single final rounding, which goes through dfp_round() and
 * therefore follows the thread-local decimal rounding mode
 * (fe_dec_setround) and raises the IEEE exception flags. */
#include <fenv.h>
#include "dfp_math.h"

/* ---- width dispatch / decode / pack -------------------------------------- */

const dfp_params_t *dfm_pm(int bits)
{
	return bits == 32 ? &dfp_p32 : bits == 64 ? &dfp_p64 : &dfp_p128;
}

void dfm_decode(int bits, dfnum_t *v, uint64_t lo, uint64_t hi)
{
	int can;
	v->nlo = lo;
	v->nhi = hi;
	if (bits == 128)
		dfp_decode128(&dfp_p128, lo, hi, &v->sign, &v->m, &v->exp,
		              &v->cls, &can);
	else if (bits == 64)
		dfp_decode64(&dfp_p64, lo, &v->sign, &v->m, &v->exp, &v->cls,
		             &can);
	else
		dfp_decode32(&dfp_p32, (uint32_t)lo, &v->sign, &v->m, &v->exp,
		             &v->cls, &can);
	v->can = can;
}

void dfm_pack(int bits, const dfnum_t *v, uint64_t *plo, uint64_t *phi)
{
	uint64_t s = v->sign ? 0x8000000000000000ull : 0ull;

	*phi = 0;
	if (v->cls >= 3) {           /* NaN: encoding carried in nlo/nhi */
		*plo = v->nlo;
		*phi = v->nhi;
		return;
	}
	if (v->cls == 2) {           /* inf */
		if (bits == 32)
			*plo = (v->sign ? 0x80000000u : 0u) | 0x78000000u;
		else if (bits == 64)
			*plo = s | 0x7800000000000000ull;
		else {
			*plo = 0;
			*phi = s | 0x7800000000000000ull;
		}
		return;
	}
	if (bits == 32)
		*plo = dfp_pack32(&dfp_p32, v->sign, &v->m, v->exp);
	else if (bits == 64)
		*plo = dfp_pack64(&dfp_p64, v->sign, &v->m, v->exp);
	else
		dfp_pack128(&dfp_p128, v->sign, &v->m, v->exp, plo, phi);
}

void dfm_qnan(int bits, dfnum_t *r)
{
	r->sign = 0;
	r->cls = 3;
	r->nhi = 0;
	if (bits == 32)
		r->nlo = dfp_nan32(0, 0, 0);
	else if (bits == 64)
		r->nlo = dfp_nan64(0, 0, 0);
	else
		dfp_nan128(&r->nlo, &r->nhi, 0, 0, 0, 0);
}

/* NaN carrying n's payload, quieted when sNaN (raising FE_INVALID). */
static void nan_from(int bits, const dfnum_t *n, dfnum_t *r)
{
	r->sign = n->sign;
	r->cls = 3;
	if (n->cls == 4) {
		feraiseexcept(FE_INVALID);
		if (bits == 32)
			r->nlo = dfp_nan32(n->sign, 0,
			                   (uint32_t)(n->nlo & 0x00ffffffu));
		else if (bits == 64)
			r->nlo = dfp_nan64(n->sign, 0,
			                   n->nlo & 0x00ffffffffffffffull);
		else
			dfp_nan128(&r->nlo, &r->nhi, n->sign, 0, n->nlo,
			           n->nhi & 0x0001ffffffffffffull);
	} else {
		r->nlo = n->nlo;
		r->nhi = n->nhi;
	}
}

int dfm_nan1(int bits, const dfnum_t *a, dfnum_t *r)
{
	nan_from(bits, a, r);
	return 0;
}

int dfm_nan2(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r)
{
	if (a->cls >= 3) {
		nan_from(bits, a, r);
		return 1;
	}
	if (b->cls >= 3) {
		nan_from(bits, b, r);
		return 1;
	}
	return 0;
}

/* NaN result for a two-operand op that may narrow (sbits -> dbits): the
 * first NaN operand wins; an sNaN raises FE_INVALID; a narrowed NaN loses
 * its payload (the result width may not hold it). */
void dfm_nan2out(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                    dfnum_t *r)
{
	const dfnum_t *n = a->cls >= 3 ? a : b;

	if (sbits != dbits) {
		if (n->cls == 4)
			feraiseexcept(FE_INVALID);
		dfm_qnan(dbits, r);
	} else {
		nan_from(sbits, n, r);
	}
}

/* ---- rounding helpers ------------------------------------------------------ */

static void finish_round(int bits, int sign, const dfp_bn_t *C, long long E,
                         const dfp_bn_t *tn, const dfp_bn_t *td, int tdir,
                         dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(bits);
	int cls, flags;
	long long exp;

	dfp_round(pm, sign, C, E, tn, td, tdir, &cls, &r->m, &exp, &flags);
	if (flags)
		feraiseexcept(flags);
	r->sign = sign;
	r->cls = cls;
	r->exp = exp;
	r->can = 1;
}

void dfm_round(int bits, int sign, const dfp_bn_t *C, long long E, dfnum_t *r)
{
	finish_round(bits, sign, C, E, 0, 0, 0, r);
}

void dfm_round_tail(int bits, int sign, const dfp_bn_t *C, long long E,
                    const dfp_bn_t *tn, const dfp_bn_t *td, dfnum_t *r)
{
	finish_round(bits, sign, C, E, tn, td, 0, r);
}

/* Round the exact value sign * C * 10^E exactly, preferring exponent
 * `ideal` (IEEE applyExponent): pad the coefficient with zeros toward the
 * ideal exponent while it stays exactly representable, otherwise strip
 * trailing zeros toward it.  *C is modified. */
void dfm_exact(int bits, int sign, dfp_bn_t *C, long long exp, long long ideal,
               dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(bits);
	long long lo = DFP_ETINY(pm), hi = pm->emax - (pm->p - 1);

	if (ideal > hi) ideal = hi;
	if (ideal < lo) ideal = lo;
	if (dfp_bn_is_zero(C)) {
		dfp_bn_zero(&r->m);
		r->sign = sign;
		r->cls = 0;
		r->exp = ideal;
		r->can = 1;
		return;
	}
	/* pad toward the ideal exponent while exactly representable */
	while (ideal < exp && dfp_bn_digits(C) < pm->p) {
		dfp_bn_mul_pow10(C, C, 1);
		exp--;
	}
	/* strip trailing zeros toward the ideal exponent (test on a copy so a
	 * non-zero remainder leaves C untouched) */
	while (ideal > exp) {
		dfp_bn_t t;
		dfp_bn_copy(&t, C);
		if (dfp_bn_divrem_u32(&t, &t, 10u) != 0)
			break;
		dfp_bn_copy(C, &t);
		exp++;
	}
	finish_round(bits, sign, C, exp, 0, 0, 0, r);
}

/* ---- comparisons (zeros handled; NaN/inf never reach here) ----------------- */

int dfm_magcmp(const dfnum_t *a, const dfnum_t *b)
{
	/* infinities outrank every finite magnitude (their decoded
	 * coefficient is zero, so the finite path below would misorder) */
	if (a->cls == 2 || b->cls == 2) {
		if (a->cls == 2 && b->cls == 2)
			return 0;
		return a->cls == 2 ? 1 : -1;
	}
	{
	long long adj;
	int da, db;
	dfp_bn_t t;

	da = dfp_bn_digits(&a->m);
	db = dfp_bn_digits(&b->m);
	if (dfp_bn_is_zero(&a->m) && dfp_bn_is_zero(&b->m))
		return 0;
	if (dfp_bn_is_zero(&a->m))
		return -1;
	if (dfp_bn_is_zero(&b->m))
		return 1;
	adj = (a->exp + da) - (b->exp + db);
	if (adj)
		return adj > 0 ? 1 : -1;
	/* same adjusted exponent: align the digit counts and compare */
	if (da >= db) {
		dfp_bn_mul_pow10(&t, &b->m, da - db);
		return dfp_bn_cmp(&a->m, &t);
	}
	dfp_bn_mul_pow10(&t, &a->m, db - da);
	return -dfp_bn_cmp(&b->m, &t);
	}
}

int dfm_valcmp(const dfnum_t *a, const dfnum_t *b)
{
	/* infinities compare beyond every finite value (their decoded
	 * coefficient is zero, so the finite path below would misorder) */
	if (a->cls == 2 || b->cls == 2) {
		if (a->cls == 2 && b->cls == 2)
			return a->sign == b->sign ? 0 : (a->sign ? -1 : 1);
		return a->cls == 2 ? (a->sign ? -1 : 1) : (b->sign ? 1 : -1);
	}
	int az = dfp_bn_is_zero(&a->m);
	int bz = dfp_bn_is_zero(&b->m);

	if (az && bz)
		return 0;
	if (az)
		return b->sign ? 1 : -1;
	if (bz)
		return a->sign ? -1 : 1;
	if (a->sign != b->sign)
		return a->sign ? -1 : 1;
	if (a->sign)
		return -dfm_magcmp(a, b);
	return dfm_magcmp(a, b);
}

/* ---- addition core --------------------------------------------------------- */

/* s1*C1*10^E1 + s2*C2*10^E2 with C1, C2 >= 0, rounded once at rbits with
 * the preferred-exponent rule (ideal = min(E1, E2)).  When the aligned
 * operands would span more than 2p - 1 decades the smaller one stays
 * strictly below the kept digits and only contributes stickiness, which
 * keeps every intermediate bignum small. */
void dfm_addcore(int rbits, int s1, const dfp_bn_t *C1, long long E1,
                    int s2, const dfp_bn_t *C2, long long E2, dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(rbits);
	dfp_bn_t t1, t2;
	long long e0 = E1 < E2 ? E1 : E2;
	int gap;

	if (dfp_bn_is_zero(C1) && dfp_bn_is_zero(C2)) {
		dfp_bn_zero(&t1);
		dfm_exact(rbits, s1 == s2 ? s1 : (dfp_roundmode() == 1),
			  &t1, e0, e0, r);
		return;
	}
	if (dfp_bn_is_zero(C1)) {
		dfp_bn_copy(&t1, C2);
		dfm_exact(rbits, s2, &t1, E2, e0, r);
		return;
	}
	if (dfp_bn_is_zero(C2)) {
		dfp_bn_copy(&t1, C1);
		dfm_exact(rbits, s1, &t1, E1, e0, r);
		return;
	}
	if (E1 < E2) {
		const dfp_bn_t *sc = C1;
		long long se = E1;
		int ss = s1;

		C1 = C2; C2 = sc;
		E1 = E2; E2 = se;
		s1 = s2; s2 = ss;
	}
	gap = (int)(E1 - E2);
	dfp_bn_copy(&t1, C1);
	dfp_bn_mul_pow10(&t1, &t1, gap);
	dfp_bn_copy(&t2, C2);
	if (s1 == s2) {
		dfp_bn_add(&t1, &t1, &t2);
		dfm_exact(rbits, s1, &t1, E2, E2, r);
	} else {
		int c = dfp_bn_cmp(&t1, &t2);

		if (c == 0) {
			dfp_bn_zero(&t1);
			dfm_exact(rbits, dfp_roundmode() == 1, &t1, E2, E2,
				  r);
		} else if (c > 0) {
			dfp_bn_sub(&t1, &t1, &t2);
			dfm_exact(rbits, s1, &t1, E2, E2, r);
		} else {
			dfp_bn_sub(&t1, &t2, &t1);
			dfm_exact(rbits, s2, &t1, E2, E2, r);
		}
	}
}

/* ---- multiplication -------------------------------------------------------- */

void dfm_mul(int sbits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r,
             int dbits)
{
	const dfp_params_t *pm = dfm_pm(dbits);
	dfp_bn_t M;
	int s = a->sign ^ b->sign;

	if (a->cls >= 3 || b->cls >= 3) {
		dfm_nan2out(sbits, a, b, dbits, r);
		return;
	}
	if (a->cls == 2 || b->cls == 2) {
		if ((a->cls == 2 && dfp_bn_is_zero(&b->m)) ||
		    (b->cls == 2 && dfp_bn_is_zero(&a->m))) {
			feraiseexcept(FE_INVALID);
			dfm_qnan(dbits, r);
			return;
		}
		r->cls = 2;
		r->sign = s;
		r->can = 1;
		r->exp = 0;
		r->nlo = r->nhi = 0;
		return;
	}
	if (dfp_bn_is_zero(&a->m) || dfp_bn_is_zero(&b->m)) {
		dfp_bn_zero(&r->m);
		r->cls = 0;
		r->sign = s;
		r->exp = a->exp + b->exp;
		if (r->exp > pm->emax - (pm->p - 1))
			r->exp = pm->emax - (pm->p - 1);
		if (r->exp < DFP_ETINY(pm))
			r->exp = DFP_ETINY(pm);
		r->can = 1;
		r->nlo = r->nhi = 0;
		return;
	}
	dfp_bn_mul(&M, &a->m, &b->m);
	dfm_round(dbits, s, &M, a->exp + b->exp, r);
}

/* ---- division -------------------------------------------------------------- */

void dfm_div(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
             dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(dbits);
	dfp_bn_t num, q, rem;
	int s = a->sign ^ b->sign;
	int da, dbd, k;
	long long e;

	if (a->cls >= 3 || b->cls >= 3) {
		dfm_nan2out(sbits, a, b, dbits, r);
		return;
	}
	if (a->cls == 2 && b->cls == 2) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(dbits, r);
		return;
	}
	if (a->cls == 2) {
		r->cls = 2;
		r->sign = s;
		r->can = 1;
		r->exp = 0;
		r->nlo = r->nhi = 0;
		return;
	}
	if (b->cls == 2) {
		dfp_bn_zero(&r->m);
		r->cls = 0;
		r->sign = s;
		r->can = 1;
		r->exp = 0;
		r->nlo = r->nhi = 0;
		return;
	}
	if (dfp_bn_is_zero(&b->m)) {
		if (dfp_bn_is_zero(&a->m)) {
			feraiseexcept(FE_INVALID);
			dfm_qnan(dbits, r);
			return;
		}
		feraiseexcept(FE_DIVBYZERO);
		r->cls = 2;
		r->sign = s;
		r->can = 1;
		r->nlo = r->nhi = 0;
		return;
	}
	if (dfp_bn_is_zero(&a->m)) {
		dfp_bn_zero(&r->m);
		r->cls = 0;
		r->sign = s;
		r->exp = a->exp - b->exp;
		if (r->exp > pm->emax - (pm->p - 1))
			r->exp = pm->emax - (pm->p - 1);
		if (r->exp < DFP_ETINY(pm))
			r->exp = DFP_ETINY(pm);
		r->can = 1;
		r->nlo = r->nhi = 0;
		return;
	}
	{
		int da = dfp_bn_digits(&a->m);
		int dbd = dfp_bn_digits(&b->m);
		int k = pm->p + 3 - (da - dbd);
		long long e;

		if (k < 0)
			k = 0;
		dfp_bn_pow10(&num, k);
		dfp_bn_mul(&q, &a->m, &num);            /* q = a.m * 10^k */
		dfp_bn_divmod(&num, &rem, &q, &b->m);   /* num = q / b.m */
		e = a->exp - b->exp - k;
		if (dfp_bn_is_zero(&rem))
			dfm_exact(dbits, s, &num, e, a->exp - b->exp, r);
		else
			dfm_round_tail(dbits, s, &num, e, &rem, &b->m, r);
	}
}

/* ---- fused multiply-add ------------------------------------------------------ */

void dfm_fma(int sbits, const dfnum_t *a, const dfnum_t *b, const dfnum_t *c,
             int dbits, dfnum_t *r)
{
	const dfp_params_t *pm = dfm_pm(dbits);
	dfnum_t p;
	int s = a->sign ^ b->sign;

	if (a->cls >= 3 || b->cls >= 3 || c->cls >= 3) {
		const dfnum_t *n = a->cls >= 3 ? a
		                 : b->cls >= 3 ? b : c;

		if (n->cls == 4)
			feraiseexcept(FE_INVALID);
		if (sbits != dbits)
			dfm_qnan(dbits, r);
		else
			nan_from(sbits, n, r);
		return;
	}
	if ((a->cls == 2 && dfp_bn_is_zero(&b->m)) ||
	    (b->cls == 2 && dfp_bn_is_zero(&a->m))) {
		feraiseexcept(FE_INVALID);
		dfm_qnan(dbits, r);
		return;
	}
	if (a->cls == 2 || b->cls == 2) {
		/* inf * y + z */
		if (c->cls == 2 && c->sign != s) {
			feraiseexcept(FE_INVALID);
			dfm_qnan(dbits, r);
			return;
		}
		r->cls = 2;
		r->sign = s;
		r->can = 1;
		r->exp = 0;
		r->nlo = r->nhi = 0;
		return;
	}
	if (c->cls == 2) {
		r->cls = 2;
		r->sign = c->sign;
		r->can = 1;
		r->nlo = r->nhi = 0;
		return;
	}
	/* exact product (zero when either operand is zero) */
	p.sign = s;
	p.cls = 0;
	p.can = 1;
	p.nlo = p.nhi = 0;
	if (dfp_bn_is_zero(&a->m) || dfp_bn_is_zero(&b->m)) {
		dfp_bn_zero(&p.m);
		p.exp = a->exp + b->exp;   /* zero product keeps Q(x)+Q(y) */
	} else {
		dfp_bn_mul(&p.m, &a->m, &b->m);
		p.exp = a->exp + b->exp;
	}
	if (dfp_bn_is_zero(&p.m)) {
		if (c->cls == 0) {
			/* zero + zero: sign per IEEE sum-of-zeros rule */
			dfnum_t t;
			int zs = p.sign == c->sign
			         ? p.sign
			         : (dfp_roundmode() == 1);

			dfp_bn_zero(&t.m);
			t.nlo = t.nhi = 0;
			t.cls = 0;
			t.can = 1;
			dfm_exact(dbits, zs, &t.m,
			          (p.exp < c->exp ? p.exp : c->exp),
			          (p.exp < c->exp ? p.exp : c->exp), r);
		} else {
			/* 0 * x + c == c; preferred exponent is
			 * min(Q(x)+Q(y), Q(z)) (IEEE 754-2008 6.2) */
			dfnum_t t = *c;
			int ie = p.exp < c->exp ? p.exp : c->exp;

			dfm_exact(dbits, t.sign, &t.m, t.exp, ie, r);
		}
		return;
	}
	if (dfp_bn_is_zero(&c->m)) {
		/* x*y + 0: preferred exponent min(Q(x)+Q(y), Q(z)) */
		long long ie = p.exp < c->exp ? p.exp : c->exp;

		dfm_exact(dbits, p.sign, &p.m, p.exp, ie, r);
		return;
	}
	dfm_addcore(dbits, p.sign, &p.m, p.exp, c->sign, &c->m, c->exp, r);
}

/* Zero / infinity decoded-value constructors shared by the math cores. */
void dfm_zero(int bits, int sign, dfnum_t *r)
{
	(void)bits;
	r->sign = sign;
	r->cls = 0;
	r->can = 1;
	r->exp = 0;
	r->nlo = r->nhi = 0;
	dfp_bn_zero(&r->m);
}

void dfm_inf(int bits, int sign, dfnum_t *r)
{
	(void)bits;
	r->sign = sign;
	r->cls = 2;
	r->can = 1;
	r->exp = 0;
	r->nlo = r->nhi = 0;
	dfp_bn_zero(&r->m);
}
#endif
