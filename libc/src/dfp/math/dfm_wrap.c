#ifdef __DEC32_MANT_DIG__
/* Public entry points for the decimal arithmetic math routines
 * (fmod/remainder/fdim/fma, the min/max family, and the raw-bit
 * classification helpers whose cores live in dfm_class.c). */

#include "dfp_math.h"

/* ---- fmod / remainder / fdim / fma ------------------------------------- */

static void fmashim(int bits, const dfnum_t *a, const dfnum_t *b,
                    const dfnum_t *c, dfnum_t *r)
{
	dfm_fma(bits, a, b, c, bits, r);
}

DFM_BINARY(32, fmod, dfm_fmod)
DFM_BINARY(64, fmod, dfm_fmod)
DFM_BINARY(128, fmod, dfm_fmod)
DFM_BINARY(32, remainder, dfm_remainder)
DFM_BINARY(64, remainder, dfm_remainder)
DFM_BINARY(128, remainder, dfm_remainder)
DFM_BINARY(32, fdim, dfm_fdim)
DFM_BINARY(64, fdim, dfm_fdim)
DFM_BINARY(128, fdim, dfm_fdim)
DFM_TERNARY(32, fma, fmashim)
DFM_TERNARY(64, fma, fmashim)
DFM_TERNARY(128, fma, fmashim)

/* ---- maxima / minima --------------------------------------------------- */

#define DFM_MM(bits, fname, sel)                                          \
	_Decimal##bits fname##d##bits(_Decimal##bits x, _Decimal##bits y) \
	{                                                                 \
		uint64_t xlo_, xhi_, ylo_, yhi_, plo_, phi_;              \
		dfnum_t a_, b_, r_;                                       \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &xlo_, &xhi_);                           \
		DFM_GET(bits, y, &ylo_, &yhi_);                           \
		DFM_DEC(bits, a_, xlo_, xhi_);                            \
		DFM_DEC(bits, b_, ylo_, yhi_);                            \
		dfm_minmax(bits, &a_, &b_, sel, &r_);                     \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}

#define DFM_MM_ALL(bits)                                                  \
	DFM_MM(bits, fmax, DFM_FMAX)                                      \
	DFM_MM(bits, fmin, DFM_FMIN)                                      \
	DFM_MM(bits, fmaximum, DFM_FMAXIMUM)                              \
	DFM_MM(bits, fminimum, DFM_FMINIMUM)                              \
	DFM_MM(bits, fmaximum_mag, DFM_FMAXIMUM_MAG)                      \
	DFM_MM(bits, fminimum_mag, DFM_FMINIMUM_MAG)                      \
	DFM_MM(bits, fmaximum_num, DFM_FMAXIMUM_NUM)                      \
	DFM_MM(bits, fminimum_num, DFM_FMINIMUM_NUM)                      \
	DFM_MM(bits, fmaximum_mag_num, DFM_FMAXIMUM_MAG_NUM)              \
	DFM_MM(bits, fminimum_mag_num, DFM_FMINIMUM_MAG_NUM)

DFM_MM_ALL(32)
DFM_MM_ALL(64)
DFM_MM_ALL(128)

/* ---- classification entry points --------------------------------------- */

#define DFM_ISSIGNALING(bits)                                             \
	int __c23_issignalingd##bits(_Decimal##bits x)                    \
	{                                                                 \
		uint64_t lo_, hi_;                                        \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		return __dfm_issignaling(bits, lo_, hi_);                 \
	}

#define DFM_ISCANONICAL(bits)                                             \
	int __c23_iscanonicald##bits(_Decimal##bits x)                    \
	{                                                                 \
		uint64_t lo_, hi_;                                        \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		return __dfm_iscanonical(bits, lo_, hi_);                 \
	}

#define DFM_ISUNORDERED(bits)                                             \
	int __c23_isunorderedd##bits(_Decimal##bits x, _Decimal##bits y)  \
	{                                                                 \
		uint64_t alo_, ahi_, blo_, bhi_;                          \
		DFM_GET(bits, x, &alo_, &ahi_);                           \
		DFM_GET(bits, y, &blo_, &bhi_);                           \
		return __dfm_isunordered(bits, alo_, ahi_, blo_, bhi_);   \
	}

#define DFM_ISEQSIG(bits)                                                 \
	int __c23_iseqsigd##bits(_Decimal##bits x, _Decimal##bits y)      \
	{                                                                 \
		uint64_t alo_, ahi_, blo_, bhi_;                          \
		DFM_GET(bits, x, &alo_, &ahi_);                           \
		DFM_GET(bits, y, &blo_, &bhi_);                           \
		return __dfm_iseqsig(bits, alo_, ahi_, blo_, bhi_);       \
	}

DFM_ISSIGNALING(32)
DFM_ISSIGNALING(64)
DFM_ISSIGNALING(128)
DFM_ISCANONICAL(32)
DFM_ISCANONICAL(64)
DFM_ISCANONICAL(128)
DFM_ISUNORDERED(32)
DFM_ISUNORDERED(64)
DFM_ISUNORDERED(128)
DFM_ISEQSIG(32)
DFM_ISEQSIG(64)
DFM_ISEQSIG(128)

/* ---- fabs / copysign as raw bit operations ----------------------------- */

#define DFM_FABS(bits)                                                    \
	_Decimal##bits fabsd##bits(_Decimal##bits x)                      \
	{                                                                 \
		uint64_t lo_, hi_, plo_, phi_;                            \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		__dfm_fabs(bits, lo_, hi_, &plo_, &phi_);                 \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}

#define DFM_COPYSIGN(bits)                                                \
	_Decimal##bits copysignd##bits(_Decimal##bits x, _Decimal##bits y) \
	{                                                                 \
		uint64_t xlo_, xhi_, ylo_, yhi_, plo_, phi_;              \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &xlo_, &xhi_);                           \
		DFM_GET(bits, y, &ylo_, &yhi_);                           \
		__dfm_copysign(bits, xlo_, xhi_, ylo_, yhi_, &plo_, &phi_); \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}

DFM_FABS(32)
DFM_FABS(64)
DFM_FABS(128)
DFM_COPYSIGN(32)
DFM_COPYSIGN(64)
DFM_COPYSIGN(128)
#endif
