/* trans_wrap.c — public decimal <math.h> approximation functions
 * (PH3-DFP-TRANS, U3/D3c).
 *
 * Each wrapper converts its _DecimalN argument(s) to the BID storage
 * type, calls the width dispatcher in trans_wid.c (which handles every
 * special value, the C23/IEEE 75-4 exception semantics and the final
 * correctly-rounded result), and converts back.  The whole file is
 * decimal-only: under a compiler without decimal floating-point support
 * it compiles to an empty translation unit.
 */
#ifdef __DEC32_MANT_DIG__

#include <math.h>
#include <string.h>

#include "trans_wid.h"

/* _DecimalN <-> BID storage conversion (same size, same encoding) */

static _Decimal32 cv32(__c23_bid32_t b)
{
	_Decimal32 d;

	memcpy(&d, &b, sizeof d);
	return d;
}

static __c23_bid32_t b32(_Decimal32 d)
{
	__c23_bid32_t b;

	memcpy(&b, &d, sizeof b);
	return b;
}

static _Decimal64 cv64(__c23_bid64_t b)
{
	_Decimal64 d;

	memcpy(&d, &b, sizeof d);
	return d;
}

static __c23_bid64_t b64(_Decimal64 d)
{
	__c23_bid64_t b;

	memcpy(&b, &d, sizeof b);
	return b;
}

static _Decimal128 cv128(const __c23_bid128_t *b)
{
	_Decimal128 d;

	memcpy(&d, b, sizeof d);
	return d;
}

static void b128(__c23_bid128_t *out, _Decimal128 d)
{
	memcpy(out, &d, sizeof *out);
}

/* one-argument functions */
#define W1(name, ID) \
	_Decimal32 name##d32(_Decimal32 x) \
	{ \
		return cv32(__c23_trans_run32(ID, b32(x), 0, 0)); \
	} \
	_Decimal64 name##d64(_Decimal64 x) \
	{ \
		return cv64(__c23_trans_run64(ID, b64(x), 0, 0)); \
	} \
	_Decimal128 name##d128(_Decimal128 x) \
	{ \
		__c23_bid128_t a, z = {0, 0}, r; \
		b128(&a, x); \
		__c23_trans_run128(ID, &a, &z, 0, &r); \
		return cv128(&r); \
	}

/* two-argument functions */
#define W2(name, ID) \
	_Decimal32 name##d32(_Decimal32 x, _Decimal32 y) \
	{ \
		return cv32(__c23_trans_run32(ID, b32(x), b32(y), 0)); \
	} \
	_Decimal64 name##d64(_Decimal64 x, _Decimal64 y) \
	{ \
		return cv64(__c23_trans_run64(ID, b64(x), b64(y), 0)); \
	} \
	_Decimal128 name##d128(_Decimal128 x, _Decimal128 y) \
	{ \
		__c23_bid128_t a, b, r; \
		b128(&a, x); \
		b128(&b, y); \
		__c23_trans_run128(ID, &a, &b, 0, &r); \
		return cv128(&r); \
	}

/* integer-argument functions */
#define WN(name, ID) \
	_Decimal32 name##d32(_Decimal32 x, long long n) \
	{ \
		return (_Decimal32)cv32(__c23_trans_run32(ID, b32(x), 0, n)); \
	} \
	_Decimal64 name##d64(_Decimal64 x, long long n) \
	{ \
		return cv64(__c23_trans_run64(ID, b64(x), 0, n)); \
	} \
	_Decimal128 name##d128(_Decimal128 x, long long n) \
	{ \
		__c23_bid128_t a, z = {0, 0}, r; \
		b128(&a, x); \
		__c23_trans_run128(ID, &a, &z, n, &r); \
		return cv128(&r); \
	}

W1(acos, F_ACOS)
W1(asin, F_ASIN)
W1(atan, F_ATAN)
W1(cos, F_COS)
W1(sin, F_SIN)
W1(tan, F_TAN)

W1(acospi, F_ACOSPI)
W1(asinpi, F_ASINPI)
W1(atanpi, F_ATANPI)
W1(cospi, F_COSPI)
W1(sinpi, F_SINPI)
W1(tanpi, F_TANPI)

W1(acosh, F_ACOSH)
W1(asinh, F_ASINH)
W1(atanh, F_ATANH)
W1(cosh, F_COSH)
W1(sinh, F_SINH)
W1(tanh, F_TANH)

W1(exp, F_EXP)
W1(exp10, F_EXP10)
W1(exp10m1, F_EXP10M1)
W1(exp2, F_EXP2)
W1(exp2m1, F_EXP2M1)
W1(expm1, F_EXPM1)

W1(log, F_LOG)
W1(log10, F_LOG10)
W1(log10p1, F_LOG10P1)
W1(log1p, F_LOG1P)
W1(logp1, F_LOGP1)
W1(log2, F_LOG2)
W1(log2p1, F_LOG2P1)

W1(cbrt, F_CBRT)
W1(rsqrt, F_RSQRT)
W1(erf, F_ERF)
W1(erfc, F_ERFC)
W1(lgamma, F_LGAMMA)
W1(tgamma, F_TGAMMA)

W2(atan2, F_ATAN2)
W2(atan2pi, F_ATAN2PI)
W2(hypot, F_HYPOT)
W2(pow, F_POW)
W2(powr, F_POWR)

WN(pown, F_POWN)
WN(rootn, F_ROOTN)
WN(compoundn, F_COMPOUNDN)

#endif /* __DEC32_MANT_DIG__ */
