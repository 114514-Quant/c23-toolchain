/* dfp_common.c — BID decode/pack, width parameters, the generic rounding
 * core and the thread-local decimal rounding mode.  See dfp_bid.h for the
 * encoding layout and dfp_core.h for the value representation.
 */
#include "dfp_core.h"
#include <fenv.h>

const dfp_params_t dfp_p32 = { 7, 8, 101, 96, 23, 21, 0x7fffffu, 1u << 23,
	0x7c000000u, 0x60000000u };
const dfp_params_t dfp_p64 = { 16, 10, 398, 384, 53, 51, 0x1fffffffffffffull,
	1ull << 53, 0x7800000000000000ull, 0x6000000000000000ull };
const dfp_params_t dfp_p128 = { 34, 14, 6176, 6144, 113, 111, 0, 0,
	0x7c00000000000000ull, 0x6000000000000000ull };

/* ---- thread-local decimal rounding mode (TCB offset 2056) -------------- */

void *__c23_tp(void);

#define C23_TCB_DEC_ROUND_OFFSET 2056

static int *dec_round_loc(void)
{
	return (int *)((char *)__c23_tp() + C23_TCB_DEC_ROUND_OFFSET);
}

int dfp_roundmode(void)
{
	return *dec_round_loc();
}

int __c23_fe_dec_getround(void)
{
	return dfp_roundmode();
}

int __c23_fe_dec_setround(int mode)
{
	if (mode < 0 || mode > 4)
		return -1;
	*dec_round_loc() = mode;
	return 0;
}

/* ---- canonical NaN / inf encodings ------------------------------------- */

uint32_t dfp_nan32(int sign, int snan, uint32_t payload)
{
	return (sign ? 0x80000000u : 0u) |
	       (snan ? 0x7e000000u : 0x7c000000u) | (payload & 0x00ffffffu);
}

uint64_t dfp_nan64(int sign, int snan, uint64_t payload)
{
	return (sign ? 0x8000000000000000ull : 0ull) |
	       (snan ? 0x7e00000000000000ull : 0x7c00000000000000ull) |
	       (payload & 0x00ffffffffffffffull);
}

void dfp_nan128(uint64_t *lo, uint64_t *hi, int sign, int snan,
                uint64_t payload_lo, uint64_t payload_hi)
{
	*lo = payload_lo;
	*hi = (sign ? 0x8000000000000000ull : 0ull) |
	      (snan ? 0x7e00000000000000ull : 0x7c00000000000000ull) |
	      (payload_hi & 0x0001ffffffffffffull);
}

/* ---- decode ------------------------------------------------------------ */

void dfp_decode32(const dfp_params_t *pm, uint32_t w, int *sign, dfp_bn_t *m,
                  long long *exp, int *cls, int *canonical)
{
	uint32_t top = (w >> 26) & 0x1fu;
	*sign = (int)(w >> 31);
	if (top >= 0x1eu) {
		*cls = (top == 0x1eu) ? 2 : (((w >> 25) & 1u) ? 4 : 3);
		*canonical = 1;
		dfp_bn_zero(m);
		*exp = 0;
		return;
	}
	if (((w >> 29) & 3u) == 3u) {
		*exp = (long long)((w >> 21) & 0xffu) - pm->bias;
		dfp_bn_set_u32(m, (w & 0x1fffffu) | (1u << 23));
	} else {
		*exp = (long long)((w >> 23) & 0xffu) - pm->bias;
		dfp_bn_set_u32(m, w & 0x7fffffu);
	}
	if (dfp_bn_is_zero(m)) {
		*canonical = 1;
		*cls = 0;
	} else if (dfp_bn_digits(m) > 7) {   /* non-canonical: treated as zero */
		*canonical = 0;
		dfp_bn_zero(m);
		*cls = 0;
	} else {
		*canonical = 1;
		*cls = 1;
	}
}

void dfp_decode64(const dfp_params_t *pm, uint64_t w, int *sign, dfp_bn_t *m,
                  long long *exp, int *cls, int *canonical)
{
	uint64_t top = (w >> 58) & 0x1full;
	*sign = (int)(w >> 63);
	if (top >= 0x1eull) {
		*cls = (top == 0x1eull) ? 2 : (int)((w >> 57) & 1ull) ? 4 : 3;
		*canonical = 1;
		dfp_bn_zero(m);
		*exp = 0;
		return;
	}
	if (((w >> 61) & 3ull) == 3ull) {
		*exp = (long long)((w >> 51) & 0x3ffull) - pm->bias;
		dfp_bn_set_u64(m, (w & 0x7ffffffffffffull) | (1ull << 53));
	} else {
		*exp = (long long)((w >> 53) & 0x3ffull) - pm->bias;
		dfp_bn_set_u64(m, w & 0x1fffffffffffffull);
	}
	if (dfp_bn_is_zero(m)) {
		*canonical = 1;
		*cls = 0;
	} else if (dfp_bn_digits(m) > 16) {
		*canonical = 0;
		dfp_bn_zero(m);
		*cls = 0;
	} else {
		*canonical = 1;
		*cls = 1;
	}
}

void dfp_decode128(const dfp_params_t *pm, uint64_t lo, uint64_t hi, int *sign, dfp_bn_t *m,
                   long long *exp, int *cls, int *canonical)
{
	uint64_t top = (hi >> 58) & 0x1full;
	*sign = (int)(hi >> 63);
	if (top >= 0x1eull) {
		*cls = (top == 0x1eull) ? 2 : (int)((hi >> 57) & 1ull) ? 4 : 3;
		*canonical = 1;
		dfp_bn_zero(m);
		*exp = 0;
		return;
	}
	if (((hi >> 61) & 3ull) == 3ull) {
		dfp_bn_t t, p;
		/* large: coeff = 2^113 + ((hi & (2^47-1)) << 64 | lo) */
		*exp = (long long)((hi >> 47) & 0x3fffull) - pm->bias;
		dfp_bn_set_u64(m, lo);
		dfp_bn_set_u64(&t, hi & 0x7fffffffffffull);
		dfp_bn_shl(&t, &t, 64);
		dfp_bn_add(m, m, &t);
		dfp_bn_set_u32(&p, 1);
		dfp_bn_shl(&p, &p, 113);
		dfp_bn_add(m, m, &p);
	} else {
		dfp_bn_t t;
		/* small: coeff = ((hi & (2^49-1)) << 64) | lo */
		*exp = (long long)((hi >> 49) & 0x3fffull) - pm->bias;
		dfp_bn_set_u64(m, lo);
		dfp_bn_set_u64(&t, hi & 0x1ffffffffffffull);
		dfp_bn_shl(&t, &t, 64);
		dfp_bn_add(m, m, &t);
	}
	if (dfp_bn_is_zero(m)) {
		*canonical = 1;
		*cls = 0;
	} else if (dfp_bn_digits(m) > 34) {
		*canonical = 0;
		dfp_bn_zero(m);
		*cls = 0;
	} else {
		*canonical = 1;
		*cls = 1;
	}
}

/* ---- pack -------------------------------------------------------------- */

unsigned int dfp_pack32(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp)
{
	uint32_t w = sign ? 0x80000000u : 0u;
	uint32_t mv = (uint32_t)dfp_bn_get_u64(m);
	long long e = exp;

	if (dfp_bn_is_zero(m)) {
		if (e > 90) e = 90;          /* emax-(p-1) */
		if (e < -101) e = -101;      /* -bias */
		return w | ((uint32_t)(e + 101) << 23);
	}
	while (e + 101 >= 192 && mv <= 999999u) { mv *= 10u; e--; }
	{
		uint32_t E = (uint32_t)(e + 101);
		if (mv < (1u << 23))
			w |= (E << 23) | mv;
		else
			w |= 0x60000000u | (E << 21) | (mv - (1u << 23));
	}
	return w;
}

uint64_t dfp_pack64(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp)
{
	uint64_t w = sign ? 0x8000000000000000ull : 0ull;
	uint64_t mv = dfp_bn_get_u64(m);
	long long e = exp;

	if (dfp_bn_is_zero(m)) {
		if (e > 369) e = 369;
		if (e < -398) e = -398;
		return w | ((uint64_t)(e + 398) << 53);
	}
	while (e + 398 >= 768 && mv <= 999999999999999ull) { mv *= 10ull; e--; }
	{
		uint64_t E = (uint64_t)(e + 398);
		if (mv < (1ull << 53))
			w |= (E << 53) | mv;
		else
			w |= (3ull << 61) | (E << 51) | (mv - (1ull << 53));
	}
	return w;
}

void dfp_pack128(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp,
                 uint64_t *lo, uint64_t *hi)
{
	uint64_t h = sign ? 0x8000000000000000ull : 0ull;
	long long e = exp;
	dfp_bn_t t;

	if (dfp_bn_is_zero(m)) {
		if (e > 6111) e = 6111;
		if (e < -6176) e = -6176;
		*hi = h | ((uint64_t)(e + 6176) << 49);
		*lo = 0;
		return;
	}
	dfp_bn_copy(&t, m);
	while (e + 6176 >= 12288 && dfp_bn_digits(&t) < 34) {
		dfp_bn_mul_u32(&t, &t, 10u);
		e--;
	}
	{
		uint64_t E = (uint64_t)(e + 6176);
		uint64_t lo_v = (t.n > 0 ? (uint64_t)t.d[0] : 0) |
		                (t.n > 1 ? (uint64_t)t.d[1] << 32 : 0);
		uint64_t top = (t.n > 2 ? (uint64_t)t.d[2] : 0) |
		               (t.n > 3 ? (uint64_t)t.d[3] << 32 : 0);
		if (dfp_bn_bitlen(&t) > 113) {
			dfp_bn_t p2;
			dfp_bn_set_u32(&p2, 1);
			dfp_bn_shl(&p2, &p2, 113);
			dfp_bn_sub(&t, &t, &p2);
			top = (t.n > 2 ? (uint64_t)t.d[2] : 0) |
			      (t.n > 3 ? (uint64_t)t.d[3] << 32 : 0);
			*hi = h | (3ull << 61) | (E << 47) | (top & 0x7fffffffffffull);
		} else {
			*hi = h | (E << 49) | (top & ((uint64_t)1 << 49) - 1);
		}
		*lo = lo_v;
	}
}

/* ---- the generic rounding core ------------------------------------------ */

/* compare 2*R against P (both bignums); returns -1/0/1 */
static int cmp_2r_p(const dfp_bn_t *R, const dfp_bn_t *P)
{
	dfp_bn_t t;
	dfp_bn_copy(&t, R);
	dfp_bn_add(&t, &t, &t);
	return dfp_bn_cmp(&t, P);
}

void dfp_round(const dfp_params_t *pm, int sign, const dfp_bn_t *C, long long E,
               const dfp_bn_t *tail_num, const dfp_bn_t *tail_den, int tail_dir,
               int *cls, dfp_bn_t *m, long long *exp, int *flags)
{
	int mode = dfp_roundmode();
	int digs, inexact, have_tail;
	long long e_t, adj, xadj;
	dfp_bn_t q, P;              /* P = 10^k when the kept part was divided */
	int divided = 0;

	dfp_bn_zero(&P);            /* P is only written on the divided path */
	*flags = 0;
	if (dfp_bn_is_zero(C)) {
		*cls = 0;
		dfp_bn_zero(m);
		e_t = E;
		if (e_t > pm->emax - (pm->p - 1)) e_t = pm->emax - (pm->p - 1);
		if (e_t < -pm->bias) e_t = -pm->bias;
		*exp = e_t;
		return;
	}

	digs = dfp_bn_digits(C);
	adj = E + digs - 1;
	xadj = adj;                 /* exact (pre-rounding) adjusted exponent */
	e_t = E;
	if (adj - (pm->p - 1) > e_t) e_t = adj - (pm->p - 1);
	if (-pm->bias > e_t) e_t = -pm->bias;
	/* FIX-P2-MAN107: when the whole coefficient lies more than two digits below the
	 * kept quantum (e.g. strtod64("1e-32768")), C * 10^(E - e_t) is a nonzero value
	 * below a hundredth of an ulp, so every rounding mode decides exactly as it would
	 * at a distance of digs + 2 digits.  Clamp the distance: 10^(e_t - E) would not fit
	 * in a dfp_bn_t (DFP_BN_MAX limbs).  adj/xadj keep the true exponent (tininess). */
	if (e_t - E > (long long)digs + 2)
		E = e_t - ((long long)digs + 2);

	if (E >= e_t) {
		dfp_bn_mul_pow10(&q, C, (int)(E - e_t));
	} else {
		dfp_bn_t d10;
		dfp_bn_pow10(&d10, (int)(e_t - E));
		dfp_bn_divmod(&q, &P, C, &d10);
		divided = 1;
	}

	have_tail = (tail_num != 0 && !dfp_bn_is_zero(tail_num));
	inexact = (divided && !dfp_bn_is_zero(&P)) || have_tail;

	if (inexact) {
		int cmp_half;   /* -1 below, 0 exactly halfway, 1 above */
		if (tail_num == 0 || dfp_bn_is_zero(tail_num)) {
			/* f = R / 10^k */
			if (!divided) {
				cmp_half = -1;   /* f == 0 can't happen (inexact) */
			} else {
				dfp_bn_t p10;
				dfp_bn_pow10(&p10, (int)(e_t - E));
				cmp_half = cmp_2r_p(&P, &p10);
			}
		} else if (tail_den == 0) {
			/* tiny tail with direction: breaks exact ties */
			if (!divided) {
				cmp_half = -1;   /* |tail| < 0.001 ulp: never at/above half */
			} else {
				dfp_bn_t p10;
				dfp_bn_pow10(&p10, (int)(e_t - E));
				cmp_half = cmp_2r_p(&P, &p10);
				if (cmp_half == 0)
					cmp_half = tail_dir > 0 ? 1 : -1;
			}
		} else {
			/* f = R/10^k + num/den, tail in pre-scale ulp units:
			 * 2f vs 1  <=>  2R*den + 2num vs 10^k*den */
			dfp_bn_t p10, lhs, rhs;
			dfp_bn_pow10(&p10, (int)(e_t - E));
			dfp_bn_mul(&lhs, &P, tail_den);          /* R*den */
			dfp_bn_mul_u32(&lhs, &lhs, 2u);
			dfp_bn_mul(&rhs, &p10, tail_den);        /* 10^k * den */
			dfp_bn_add(&lhs, &lhs, tail_num);        /* + num */
			dfp_bn_add(&lhs, &lhs, tail_num);        /* + num again */
			cmp_half = dfp_bn_cmp(&lhs, &rhs);
		}

		{
			int inc = 0;
			/* is the exact value strictly above the kept digits? */
			int above = (tail_den != 0
			             ? (tail_num != 0 && !dfp_bn_is_zero(tail_num))
			             : (tail_num != 0 && tail_dir > 0)) ||
			            (divided && !dfp_bn_is_zero(&P));
			switch (mode) {
			case 0:  /* tiesToEven */
				inc = cmp_half > 0 ||
				      (cmp_half == 0 && (q.d[0] & 1u));
				break;
			case 4:  /* tiesAway */
				inc = cmp_half >= 0;
				break;
			case 1:  /* toward -inf: negative magnitudes grow */
				inc = sign && above;
				break;
			case 2:  /* toward +inf: positive magnitudes grow */
				inc = !sign && above;
				break;
			default: /* toward zero */
				inc = 0;
				break;
			}
			if (inc) {
				dfp_bn_t one, p10p;
				dfp_bn_set_u32(&one, 1);
				dfp_bn_add(&q, &q, &one);
				dfp_bn_pow10(&p10p, pm->p);
				if (dfp_bn_cmp(&q, &p10p) == 0) {
					dfp_bn_pow10(&q, pm->p - 1);
					e_t++;
				}
			}
		}
	}

	if (dfp_bn_is_zero(&q)) {
		*cls = 0;
		dfp_bn_zero(m);
		*exp = e_t;
		*flags = inexact ? (FE_INEXACT | FE_UNDERFLOW) : 0;
		return;
	}

	adj = e_t + dfp_bn_digits(&q) - 1;
	if (adj > pm->emax) {
		/* overflow: IEEE 754-2008 4.3.3 — Inf for nearest modes and for
		 * directional modes whose direction is away from the max finite */
		*flags = FE_INEXACT | FE_OVERFLOW;
		if (mode == 0 || mode == 4 ||
		    (mode == 1 && sign) || (mode == 2 && !sign)) {
			*cls = 2;
			dfp_bn_zero(m);
			*exp = 0;
		} else {
			dfp_bn_t one;
			*cls = 1;
			dfp_bn_pow10(m, pm->p);       /* 10^p - 1 = max finite coeff */
			dfp_bn_set_u32(&one, 1);
			dfp_bn_sub(m, m, &one);
			*exp = pm->emax - (pm->p - 1);
		}
		return;
	}

	*cls = 1;
	dfp_bn_copy(m, &q);
	*exp = e_t;
	if (inexact) {
		*flags = FE_INEXACT;
		/* underflow: inexact AND tiny — tininess is checked on the
		 * exact result (before rounding) as well as on the rounded
		 * one (IEEE 754-2008 4.3.2 / GDA) */
		if (adj < DFP_EMIN(pm) || xadj < DFP_EMIN(pm))
			*flags |= FE_UNDERFLOW;
	}
}
