#ifdef __DEC32_MANT_DIG__
/* Public entry points for the neighbor-stepping family (nextafter,
 * nexttoward, nextup, nextdown) of the decimal <math.h> routines. */

#include "dfp_math.h"

/* nextafterdN(x, y): step x one ulp toward y. */
static void nextafter_core(int bits, const dfnum_t *a, const dfnum_t *b,
                           dfnum_t *r)
{
	int d;

	if (dfm_nan2(bits, a, b, r))
		return;
	if (a->cls == 2) {
		/* x infinite: equal infinities -> x, else largest finite
		 * in x's direction (one step toward y) */
		if (b->cls == 2 && a->sign == b->sign)
			*r = *a;
		else
			dfm_nextstep(bits, a, a->sign ? 1 : -1, r);
		return;
	}
	if (b->cls == 2) {
		dfm_nextstep(bits, a, b->sign ? -1 : 1, r);
		return;
	}
	d = dfm_valcmp(a, b);
	if (d == 0) {
		*r = *b;                        /* x == y: return y */
		return;
	}
	dfm_nextstep(bits, a, d > 0 ? -1 : 1, r);
}

#define DFM_NEXTAFTER(bits)                                               \
	_Decimal##bits nextafterd##bits(_Decimal##bits x, _Decimal##bits y) \
	{                                                                 \
		uint64_t xlo_, xhi_, ylo_, yhi_, plo_, phi_;              \
		dfnum_t a_, b_, r_;                                       \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &xlo_, &xhi_);                           \
		DFM_GET(bits, y, &ylo_, &yhi_);                           \
		DFM_DEC(bits, a_, xlo_, xhi_);                            \
		DFM_DEC(bits, b_, ylo_, yhi_);                            \
		nextafter_core(bits, &a_, &b_, &r_);                      \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}
DFM_NEXTAFTER(32)
DFM_NEXTAFTER(64)
DFM_NEXTAFTER(128)

/* nexttowarddN(x, _Decimal128 y). */
#define DFM_NEXTTOWARD(bits)                                              \
	_Decimal##bits nexttowardd##bits(_Decimal##bits x, _Decimal128 y) \
	{                                                                 \
		uint64_t xlo_, xhi_, ylo_, yhi_, plo_, phi_;              \
		dfnum_t a_, b_, r_;                                       \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &xlo_, &xhi_);                           \
		DFM_GET(128, y, &ylo_, &yhi_);                            \
		DFM_DEC(bits, a_, xlo_, xhi_);                            \
		DFM_DEC(128, b_, ylo_, yhi_);                             \
		nextafter_core(bits, &a_, &b_, &r_);                      \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}
DFM_NEXTTOWARD(32)
DFM_NEXTTOWARD(64)
DFM_NEXTTOWARD(128)

/* nextupdN / nextdowndN. */
#define DFM_NEXTSTEP(bits, fname, dirv)                                   \
	_Decimal##bits fname##d##bits(_Decimal##bits x)                   \
	{                                                                 \
		uint64_t lo_, hi_, plo_, phi_;                            \
		dfnum_t a_, r_;                                           \
		_Decimal##bits res_;                                      \
		DFM_GET(bits, x, &lo_, &hi_);                             \
		DFM_DEC(bits, a_, lo_, hi_);                              \
		dfm_nextstep(bits, &a_, (dirv), &r_);                     \
		DFM_ENC(bits, r_, &plo_, &phi_);                          \
		DFM_SET(bits, res_, plo_, phi_);                          \
		return res_;                                              \
	}
DFM_NEXTSTEP(32, nextup, 1)
DFM_NEXTSTEP(32, nextdown, -1)
DFM_NEXTSTEP(64, nextup, 1)
DFM_NEXTSTEP(64, nextdown, -1)
DFM_NEXTSTEP(128, nextup, 1)
DFM_NEXTSTEP(128, nextdown, -1)
#endif
