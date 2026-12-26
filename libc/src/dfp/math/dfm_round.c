#ifdef __DEC32_MANT_DIG__
/* Public entry points for the integer-rounding, round-to-integer and
 * fromfp families of the decimal <math.h> routines. */

#include "dfp_math.h"

/* ---- ceil/floor/trunc/round/roundeven/rint/nearbyint ------------------- */

static void ri_ceil(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 0);
}

static void ri_floor(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 1);
}

static void ri_trunc(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 2);
}

static void ri_round(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 3);
}

static void ri_roundeven(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 4);
}

static void ri_rint(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 5);
}

static void ri_nearbyint(int bits, const dfnum_t *a, dfnum_t *r)
{
	dfm_roundint(bits, a, r, 6);
}

#define DFM_ROUND_ALL(bits)                                               \
	DFM_UNARY(bits, ceil, ri_ceil)                                    \
	DFM_UNARY(bits, floor, ri_floor)                                  \
	DFM_UNARY(bits, trunc, ri_trunc)                                  \
	DFM_UNARY(bits, round, ri_round)                                  \
	DFM_UNARY(bits, roundeven, ri_roundeven)                          \
	DFM_UNARY(bits, rint, ri_rint)                                    \
	DFM_UNARY(bits, nearbyint, ri_nearbyint)

DFM_ROUND_ALL(32)
DFM_ROUND_ALL(64)
DFM_ROUND_ALL(128)

/* ---- lrint/llrint/lround/llround --------------------------------------- */

#define DFM_TOLL(bits, fname, modeexpr)                                   \
	long long fname##d##bits(_Decimal##bits x)                        \
	{                                                                 \
		uint64_t lo_, hi_;                                        \
		dfnum_t a_;                                               \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		return dfm_toll(bits, &a_, (modeexpr));                   \
	}

#define DFM_TOL(bits, fname, modeexpr)                                    \
	long fname##d##bits(_Decimal##bits x)                             \
	{                                                                 \
		uint64_t lo_, hi_;                                        \
		dfnum_t a_;                                               \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		return (long)dfm_toll(bits, &a_, (modeexpr));             \
	}

#define DFM_TOLL_ALL(bits)                                                \
	DFM_TOL(bits, lrint, dfp_roundmode())                             \
	DFM_TOLL(bits, llrint, dfp_roundmode())                           \
	DFM_TOL(bits, lround, FE_DEC_TONEARESTFROMZERO)                   \
	DFM_TOLL(bits, llround, FE_DEC_TONEARESTFROMZERO)

DFM_TOLL_ALL(32)
DFM_TOLL_ALL(64)
DFM_TOLL_ALL(128)

/* ---- fromint / ufromint (fromfp family) -------------------------------- */

#define DFM_FROMFP(bits, fname, unsigv, inexv)                            \
	_Decimal##bits fname##d##bits(_Decimal##bits x, int dir,          \
	                              unsigned int width)                 \
	{                                                                 \
		uint64_t lo_, hi_, plo_, phi_;                            \
		dfnum_t a_, r_;                                           \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		dfm_fromfp(bits, &a_, dir, width, (unsigv), (inexv), &r_); \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}

#define DFM_FROMFP_ALL(bits)                                              \
	DFM_FROMFP(bits, fromfp, 0, 0)                                    \
	DFM_FROMFP(bits, ufromfp, 1, 0)                                   \
	DFM_FROMFP(bits, fromfpx, 0, 1)                                   \
	DFM_FROMFP(bits, ufromfpx, 1, 1)

DFM_FROMFP_ALL(32)
DFM_FROMFP_ALL(64)
DFM_FROMFP_ALL(128)
#endif
