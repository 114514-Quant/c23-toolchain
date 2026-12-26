#ifdef __DEC32_MANT_DIG__
/* Classification macros support, sign handling and quiet comparisons
 * for the decimal floating-point math routines. */

#include "dfp_math.h"

/* ---- signbit (raw sign bit, works for every encoding) ------------------ */

int __c23_signbitd32(_Decimal32 x)
{
	uint64_t lo, hi;

	dfm_get32(x, &lo, &hi);
	return (int)(lo >> 31);
}

int __c23_signbitd64(_Decimal64 x)
{
	uint64_t lo, hi;

	dfm_get64(x, &lo, &hi);
	return (int)(lo >> 63);
}

int __c23_signbitd128(_Decimal128 x)
{
	uint64_t lo, hi;

	dfm_get128(x, &lo, &hi);
	return (int)(hi >> 63);
}

/* ---- fpclassify ---- */

static int classify(int bits, const dfnum_t *v)
{
	const dfp_params_t *pm = dfm_pm(bits);

	if (v->cls >= 3)
		return FP_NAN;
	if (v->cls == 2)
		return FP_INFINITE;
	if (v->cls == 0)
		return FP_ZERO;
	if (v->exp + (long long)dfp_bn_digits(&v->m) - 1 < DFP_EMIN(pm))
		return FP_SUBNORMAL;
	return FP_NORMAL;
}

int __dfm_fpclassify(int bits, uint64_t lo, uint64_t hi)
{
	dfnum_t v;

	dfm_decode(bits, &v, lo, hi);
	return classify(bits, &v);
}

int __c23_fpclassifyd32(_Decimal32 x)
{
	uint64_t lo, hi;

	dfm_get32(x, &lo, &hi);
	return __dfm_fpclassify(32, lo, hi);
}

int __c23_fpclassifyd64(_Decimal64 x)
{
	uint64_t lo, hi;

	dfm_get64(x, &lo, &hi);
	return __dfm_fpclassify(64, lo, hi);
}

int __c23_fpclassifyd128(_Decimal128 x)
{
	uint64_t lo, hi;

	dfm_get128(x, &lo, &hi);
	return __dfm_fpclassify(128, lo, hi);
}

/* ---- issignaling / iscanonical / isunordered / iseqsig ----------------- */

int __dfm_issignaling(int bits, uint64_t lo, uint64_t hi)
{
	dfnum_t v;

	dfm_decode(bits, &v, lo, hi);
	return v.cls == 4;
}

int __dfm_iscanonical(int bits, uint64_t lo, uint64_t hi)
{
	dfnum_t v;

	dfm_decode(bits, &v, lo, hi);
	return v.can;
}

int __dfm_isunordered(int bits, uint64_t alo, uint64_t ahi,
                      uint64_t blo, uint64_t bhi)
{
	dfnum_t a, b;

	dfm_decode(bits, &a, alo, ahi);
	dfm_decode(bits, &b, blo, bhi);
	return a.cls >= 3 || b.cls >= 3;
}

int __dfm_iseqsig(int bits, uint64_t alo, uint64_t ahi,
                  uint64_t blo, uint64_t bhi)
{
	dfnum_t a, b;

	dfm_decode(bits, &a, alo, ahi);
	dfm_decode(bits, &b, blo, bhi);
	if (a.cls >= 3 || b.cls >= 3) {
		feraiseexcept(FE_INVALID);
		return 0;
	}
	return dfm_valcmp(&a, &b) == 0;
}

/* ---- fabs / copysign as raw bit operations ----------------------------- */

void __dfm_fabs(int bits, uint64_t lo, uint64_t hi,
                uint64_t *plo, uint64_t *phi)
{
	if (bits == 128) {
		*phi = hi & 0x7fffffffffffffffULL;
		*plo = lo;
	} else {
		*plo = lo & 0x7fffffffffffffffULL;
	}
}

void __dfm_copysign(int bits, uint64_t xlo, uint64_t xhi,
                    uint64_t ylo, uint64_t yhi, uint64_t *plo, uint64_t *phi)
{
	int s;

	if (bits == 128) {
		s = (int)(yhi >> 63);
		*plo = xlo;
		*phi = xhi & 0x7fffffffffffffffULL;
		if (s)
			*phi |= 0x8000000000000000ULL;
	} else {
		s = (int)((ylo >> 63) & 1u);
		*plo = xlo & 0x7fffffffffffffffULL;
		if (s)
			*plo |= 0x8000000000000000ULL;
	}
}
#endif
