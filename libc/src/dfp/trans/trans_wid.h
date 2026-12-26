/* trans_wid.h — width-dispatch entry points for the decimal <math.h>
 * approximation functions (PH3-DFP-TRANS).
 *
 * trans_wrap.c converts _DecimalN arguments to BID, calls the run
 * function for its width with a function id from the enum below, and
 * converts the BID result back.  trans_wrap.c implements the dispatch.
 */
#ifndef _C23_TRANS_WID_H
#define _C23_TRANS_WID_H

#include "../dfp_bid.h"

/* operation ids */
enum {
	F_SIN, F_COS, F_TAN, F_ASIN, F_ACOS, F_ATAN, F_ATAN2,
	F_SINPI, F_COSPI, F_TANPI, F_ASINPI, F_ACOSPI, F_ATANPI,
	F_ATAN2PI,
	F_SINH, F_COSH, F_TANH, F_ASINH, F_ACOSH, F_ATANH,
	F_EXP, F_EXP10, F_EXP2, F_EXPM1, F_EXP10M1, F_EXP2M1,
	F_LOG, F_LOG10, F_LOG2, F_LOG1P, F_LOGP1, F_LOG10P1, F_LOG2P1,
	F_HYPOT, F_POW, F_POWR, F_POWN, F_ROOTN, F_COMPOUNDN,
	F_CBRT, F_RSQRT, F_ERF, F_ERFC, F_TGAMMA, F_LGAMMA
};

__c23_bid32_t __c23_trans_run32(int id, __c23_bid32_t x, __c23_bid32_t y,
				long long n);
__c23_bid64_t __c23_trans_run64(int id, __c23_bid64_t x, __c23_bid64_t y,
				long long n);
void __c23_trans_run128(int id, const __c23_bid128_t *x,
			const __c23_bid128_t *y, long long n,
			__c23_bid128_t *r);

#endif /* _C23_TRANS_WID_H */
