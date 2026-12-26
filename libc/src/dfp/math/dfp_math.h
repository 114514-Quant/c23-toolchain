/* Internal shared header for the decimal <math.h> implementations
 * (libc/src/dfp/math/*).  Not installed; the whole directory is compiled
 * only when the compiler provides decimal floating types.
 *
 * The exact operations are implemented on the decoded value form
 * (sign, coefficient bignum, exponent) shared with the runtime in
 * ../dfp_core.h, so every result is exact until the final rounding,
 * which goes through dfp_round() and therefore follows the thread-local
 * decimal rounding mode (fe_dec_setround). */
#ifndef _C23_DFP_MATH_H
#define _C23_DFP_MATH_H

#ifdef __DEC32_MANT_DIG__

#include <stdint.h>
#include <string.h>
#include <fenv.h>
#include <math.h>

#include "../dfp_core.h"
#include "dfm_bn.h"

/* A decoded decimal value.  cls: 0 zero, 1 finite, 2 inf, 3 qnan, 4 snan.
 * For cls >= 3, nlo/nhi hold the NaN encoding to emit (already quieted
 * when the core quiets an sNaN). */
typedef struct {
	int sign;
	int cls;
	int can;
	uint64_t nlo, nhi;
	dfp_bn_t m;
	long long exp;
} dfnum_t;

/* minmax family op selectors (dfm_minmax.c) */
#define DFM_FMAX 0
#define DFM_FMIN 1
#define DFM_FMAXIMUM 2
#define DFM_FMINIMUM 3
#define DFM_FMAXIMUM_MAG 4
#define DFM_FMINIMUM_MAG 5
#define DFM_FMAXIMUM_NUM 6
#define DFM_FMINIMUM_NUM 7
#define DFM_FMAXIMUM_MAG_NUM 8
#define DFM_FMINIMUM_MAG_NUM 9

/* Width dispatch. */
const dfp_params_t *dfm_pm(int bits);
void dfm_decode(int bits, dfnum_t *v, uint64_t lo, uint64_t hi);
void dfm_pack(int bits, const dfnum_t *v, uint64_t *plo, uint64_t *phi);

/* Canonical quiet NaN (sign 0, no payload). */
void dfm_qnan(int bits, dfnum_t *r);

/* NaN propagation: first NaN operand wins, sNaN quieted + FE_INVALID.
 * Return 1 when *r was filled with the NaN result. */
int dfm_nan1(int bits, const dfnum_t *a, dfnum_t *r);
int dfm_nan2(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r);

/* NaN result for a two-operand op that may narrow (sbits -> dbits): the
 * first NaN operand wins, an sNaN raises FE_INVALID, a narrowed NaN loses
 * its payload (the result width may not hold it). */
void dfm_nan2out(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                 dfnum_t *r);

/* Magnitude / value comparisons of decoded finite-or-special operands
 * (NaN handling is the caller's job). */
int dfm_magcmp(const dfnum_t *a, const dfnum_t *b);
int dfm_valcmp(const dfnum_t *a, const dfnum_t *b);

/* Aligned add/subtract of finite magnitudes: sign * C1 * 10^E1 combined
 * with sign * C2 * 10^E2, rounded at rbits. */
void dfm_addcore(int rbits, int s1, const dfp_bn_t *C1, long long E1,
                 int s2, const dfp_bn_t *C2, long long E2, dfnum_t *r);

/* Zero / infinity decoded-value constructors. */
void dfm_zero(int bits, int sign, dfnum_t *r);
void dfm_inf(int bits, int sign, dfnum_t *r);

/* Round the exact value sign * C * 10^E (C >= 0) to width bits and store
 * the result in *r.  Raises the appropriate flags. */
void dfm_round(int bits, int sign, const dfp_bn_t *C, long long E, dfnum_t *r);

/* ... with an exact rational tail (num/den, in pre-scale ulp units of C). */
void dfm_round_tail(int bits, int sign, const dfp_bn_t *C, long long E,
                    const dfp_bn_t *tn, const dfp_bn_t *td, dfnum_t *r);

/* Exact value sign * C * 10^E (C >= 0) with preferred exponent `ideal`:
 * pad the coefficient toward the ideal exponent (IEEE applyExponent) while
 * it stays exactly representable, otherwise round.  C may be modified. */
void dfm_exact(int bits, int sign, dfp_bn_t *C, long long E, long long ideal,
               dfnum_t *r);

/* Arithmetic cores.  Operands decode at width `sbits`, the result rounds
 * at width `dbits` (the narrowing operations use sbits != dbits). */
void dfm_addsub(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
                dfnum_t *r, int sub);
void dfm_mul(int sbits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r,
             int dbits);
void dfm_div(int sbits, const dfnum_t *a, const dfnum_t *b, int dbits,
             dfnum_t *r);
void dfm_fma(int sbits, const dfnum_t *a, const dfnum_t *b, const dfnum_t *c,
             int dbits, dfnum_t *r);
void dfm_sqrt(int sbits, const dfnum_t *a, int dbits, dfnum_t *r);
int __dfm_iseqsig(int bits, uint64_t alo, uint64_t ahi,
                  uint64_t blo, uint64_t bhi);
void __dfm_fabs(int bits, uint64_t lo, uint64_t hi,
                uint64_t *plo, uint64_t *phi);
void __dfm_copysign(int bits, uint64_t xlo, uint64_t xhi,
                    uint64_t ylo, uint64_t yhi, uint64_t *plo, uint64_t *phi);
int __dfm_issignaling(int bits, uint64_t lo, uint64_t hi);
int __dfm_iscanonical(int bits, uint64_t lo, uint64_t hi);
int __dfm_isunordered(int bits, uint64_t alo, uint64_t ahi,
                      uint64_t blo, uint64_t bhi);

/* Round to integral value.  op: 0 ceil, 1 floor, 2 trunc, 3 round (half
 * away), 4 roundeven, 5 rint (mode, inexact), 6 nearbyint (mode). */
void dfm_roundint(int bits, const dfnum_t *a, dfnum_t *r, int op);

/* fromfp family.  dir: FP_INT_*; unsig: ufromfp; inexact: raise
 * FE_INEXACT when the value changes (the *fpx variants). */
void dfm_fromfp(int bits, const dfnum_t *a, int dir, unsigned width,
                int unsig, int inexact, dfnum_t *r);

/* nextafter-style stepping; dir > 0 steps up, dir < 0 steps down. */
void dfm_nextstep(int bits, const dfnum_t *a, int dir, dfnum_t *r);

/* Round to integer per the current decimal rounding mode and convert to
 * long long, saturating with FE_INVALID (lrint/llrint/lround/llround). */
long long dfm_toll(int bits, const dfnum_t *a, int mode);

/* minmax family (sel: DFM_FMAX..DFM_FMINIMUM_NUM) and fdim. */
void dfm_minmax(int bits, const dfnum_t *a, const dfnum_t *b, int sel,
                dfnum_t *r);
void dfm_fdim(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r);

/* Exact remainders (finite operands; special cases handled by callers). */
void dfm_fmod(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r);
void dfm_remainder(int bits, const dfnum_t *a, const dfnum_t *b, dfnum_t *r);

/* ---- bit access (ABI: d32/d64 in one xmm, d128 as 16 bytes) ------------ */

static inline void dfm_get32(_Decimal32 x, uint64_t *lo, uint64_t *hi)
{
	uint32_t w;
	memcpy(&w, &x, 4);
	*lo = w;
	*hi = 0;
}
static inline void dfm_set32(_Decimal32 *r, uint64_t lo, uint64_t hi)
{
	uint32_t w = (uint32_t)lo;
	(void)hi;
	memcpy(r, &w, 4);
}
static inline void dfm_get64(_Decimal64 x, uint64_t *lo, uint64_t *hi)
{
	memcpy(lo, &x, 8);
	*hi = 0;
}
static inline void dfm_set64(_Decimal64 *r, uint64_t lo, uint64_t hi)
{
	(void)hi;
	memcpy(r, &lo, 8);
}
static inline void dfm_get128(_Decimal128 x, uint64_t *lo, uint64_t *hi)
{
	memcpy(lo, &x, 8);
	memcpy(hi, (const char *)&x + 8, 8);
}
static inline void dfm_set128(_Decimal128 *r, uint64_t lo, uint64_t hi)
{
	memcpy(r, &lo, 8);
	memcpy((char *)r + 8, &hi, 8);
}

#define DFM_GET(bits, x, plo, phi) dfm_get##bits((x), (plo), (phi))
#define DFM_SET(bits, r, lo, hi)   dfm_set##bits(&(r), (lo), (hi))
#define DFM_DEC(bits, v, lo, hi)   dfm_decode((bits), &(v), (lo), (hi))
#define DFM_ENC(bits, v, plo, phi) dfm_pack((bits), &(v), (plo), (phi))

/* Unary wrapper: _DecimalN fname dN(x) computed by core(bits, &a, &r). */
#define DFM_UNARY(bits, fname, core)                                  \
	_Decimal##bits fname##d##bits(_Decimal##bits x)               \
	{                                                             \
		uint64_t lo_, hi_, plo_, phi_;                        \
		dfnum_t a_, r_;                                       \
		_Decimal##bits res_;                                  \
		DFM_GET(bits, x, &lo_, &hi_);                         \
		DFM_DEC(bits, a_, lo_, hi_);                          \
		core(bits, &a_, &r_);                                 \
		DFM_ENC(bits, r_, &plo_, &phi_);                      \
		DFM_SET(bits, res_, plo_, phi_);                      \
		return res_;                                          \
	}

/* Binary wrapper: core(bits, &a, &b, &r). */
#define DFM_BINARY(bits, fname, core)                                 \
	_Decimal##bits fname##d##bits(_Decimal##bits x, _Decimal##bits y) \
	{                                                             \
		uint64_t xlo_, xhi_, ylo_, yhi_, plo_, phi_;          \
		dfnum_t a_, b_, r_;                                   \
		_Decimal##bits res_;                                  \
		DFM_GET(bits, x, &xlo_, &xhi_);                       \
		DFM_GET(bits, y, &ylo_, &yhi_);                       \
		DFM_DEC(bits, a_, xlo_, xhi_);                        \
		DFM_DEC(bits, b_, ylo_, yhi_);                        \
		core(bits, &a_, &b_, &r_);                            \
		DFM_ENC(bits, r_, &plo_, &phi_);                      \
		DFM_SET(bits, res_, plo_, phi_);                      \
		return res_;                                          \
	}

/* Ternary wrapper (fma): core(bits, &a, &b, &c, &r). */
#define DFM_TERNARY(bits, fname, core)                                \
	_Decimal##bits fname##d##bits(_Decimal##bits x, _Decimal##bits y, \
	                              _Decimal##bits z)               \
	{                                                             \
		uint64_t xlo_, xhi_, ylo_, yhi_, zlo_, zhi_, plo_, phi_; \
		dfnum_t a_, b_, c_, r_;                               \
		_Decimal##bits res_;                                  \
		DFM_GET(bits, x, &xlo_, &xhi_);                       \
		DFM_GET(bits, y, &ylo_, &yhi_);                       \
		DFM_GET(bits, z, &zlo_, &zhi_);                       \
		DFM_DEC(bits, a_, xlo_, xhi_);                        \
		DFM_DEC(bits, b_, ylo_, yhi_);                        \
		DFM_DEC(bits, c_, zlo_, zhi_);                        \
		core(bits, &a_, &b_, &c_, &r_);                       \
		DFM_ENC(bits, r_, &plo_, &phi_);                      \
		DFM_SET(bits, res_, plo_, phi_);                      \
		return res_;                                          \
	}

/* Narrowing wrappers: operands decode at sbits, result rounds at dbits. */
#define DFM_NARROW1(sbits, dbits, fname, core)                        \
	_Decimal##dbits fname##d##sbits(_Decimal##sbits x)            \
	{                                                             \
		uint64_t lo_, hi_, plo_, phi_;                        \
		dfnum_t a_, r_;                                       \
		_Decimal##dbits res_;                                 \
		DFM_GET(sbits, x, &lo_, &hi_);                        \
		DFM_DEC(sbits, a_, lo_, hi_);                         \
		core(sbits, &a_, dbits, &r_);                         \
		DFM_ENC(dbits, r_, &plo_, &phi_);                     \
		DFM_SET(dbits, res_, plo_, phi_);                     \
		return res_;                                          \
	}

#define DFM_NARROW2(sbits, dbits, fname, core)                        \
	_Decimal##dbits fname##d##sbits(_Decimal##sbits x,            \
	                                _Decimal##sbits y)            \
	{                                                             \
		uint64_t xlo_, xhi_, ylo_, yhi_, plo_, phi_;          \
		dfnum_t a_, b_, r_;                                   \
		_Decimal##dbits res_;                                 \
		DFM_GET(sbits, x, &xlo_, &xhi_);                      \
		DFM_GET(sbits, y, &ylo_, &yhi_);                      \
		DFM_DEC(sbits, a_, xlo_, xhi_);                       \
		DFM_DEC(sbits, b_, ylo_, yhi_);                       \
		core(sbits, &a_, &b_, dbits, &r_);                    \
		DFM_ENC(dbits, r_, &plo_, &phi_);                     \
		DFM_SET(dbits, res_, plo_, phi_);               \
		return res_;                                          \
	}

#define DFM_NARROW3(sbits, dbits, fname, core)                        \
	_Decimal##dbits fname##d##sbits(_Decimal##sbits x,            \
	                                _Decimal##sbits y,            \
	                                _Decimal##sbits z)            \
	{                                                             \
		uint64_t xlo_, xhi_, ylo_, yhi_, zlo_, zhi_, plo_, phi_; \
		dfnum_t a_, b_, c_, r_;                               \
		_Decimal##dbits res_;                                 \
		DFM_GET(sbits, x, &xlo_, &xhi_);                      \
		DFM_GET(sbits, y, &ylo_, &yhi_);                      \
		DFM_GET(sbits, z, &zlo_, &zhi_);                      \
		DFM_DEC(sbits, a_, xlo_, xhi_);                       \
		DFM_DEC(sbits, b_, ylo_, yhi_);                       \
		DFM_DEC(sbits, c_, zlo_, zhi_);                       \
		core(sbits, &a_, &b_, &c_, dbits, &r_);               \
		DFM_ENC(dbits, r_, &plo_, &phi_);                     \
		DFM_SET(dbits, res_, plo_, phi_);                     \
		return res_;                                          \
	}

#endif /* __DEC32_MANT_DIG__ */
#endif /* _C23_DFP_MATH_H */
