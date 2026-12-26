/* trans_core.h — multi-precision elementary functions (PH3-DFP-TRANS).
 *
 * Every function computes its result to (prec + MPD_GUARD) significant
 * digits from an argument that is exact (a decoded decimal value), so the
 * final rounding to 7/16/34 digits in trans_wid.c is a correctly rounded
 * result.  Arguments are mpd_t values; callers in trans_wid.c handle all
 * special values (NaN/inf/zero/domain) before calling into this layer.
 */
#ifndef _C23_TRANS_CORE_H
#define _C23_TRANS_CORE_H

#include "trans_mpd.h"

/* exp(x), x != 0 handled (exp(0) = 1) */
void mpd_exp(mpd_t *r, const mpd_t *x, int prec);
void mpd_expm1(mpd_t *r, const mpd_t *x, int prec);

/* ln(x), x > 0 */
void mpd_ln(mpd_t *r, const mpd_t *x, int prec);
void mpd_log10(mpd_t *r, const mpd_t *x, int prec);
void mpd_log2(mpd_t *r, const mpd_t *x, int prec);

/* circular trig, any magnitude of x */
void mpd_sin(mpd_t *r, const mpd_t *x, int prec);
void mpd_cos(mpd_t *r, const mpd_t *x, int prec);
void mpd_tan(mpd_t *r, const mpd_t *x, int prec);
/* sinpi/cospi/tanpi: argument is a number of half-periods; tanpi sets
 * *pole to 1 when the argument is an odd half-integer (true pole). */
void mpd_sinpi(mpd_t *r, const mpd_t *x, int prec);
int mpd_cospi(mpd_t *r, const mpd_t *x, int prec);
void mpd_tanpi(mpd_t *r, const mpd_t *x, int prec, int *pole);

/* inverse trig; asin/atanh need |x| < 1, acos needs |x| <= 1 */
void mpd_atan(mpd_t *r, const mpd_t *x, int prec);
void mpd_asin(mpd_t *r, const mpd_t *x, int prec);
void mpd_acos(mpd_t *r, const mpd_t *x, int prec);
void mpd_atan2(mpd_t *r, const mpd_t *y, const mpd_t *x, int prec);

/* hyperbolic */
void mpd_sinh(mpd_t *r, const mpd_t *x, int prec);
void mpd_cosh(mpd_t *r, const mpd_t *x, int prec);
void mpd_tanh(mpd_t *r, const mpd_t *x, int prec);
void mpd_ln1p(mpd_t *r, const mpd_t *x, int prec);
void mpd_asinh(mpd_t *r, const mpd_t *x, int prec);
void mpd_acosh(mpd_t *r, const mpd_t *x, int prec);
void mpd_atanh(mpd_t *r, const mpd_t *x, int prec);

/* power / roots, x > 0 for pow/pown/rootn (sign logic lives in trans_wid) */
void mpd_pow(mpd_t *r, const mpd_t *x, const mpd_t *y, int prec);
void mpd_pown(mpd_t *r, const mpd_t *x, long long n, int prec);
void mpd_rootn(mpd_t *r, const mpd_t *x, long long k, int prec);

/* error functions */
void mpd_erf(mpd_t *r, const mpd_t *x, int prec);
void mpd_erfc(mpd_t *r, const mpd_t *x, int prec);

/* gamma; pole detection (zero / negative integer) lives in trans_wid */
void mpd_tgamma_core(mpd_t *r, const mpd_t *x, int prec);
void mpd_lgamma_core(mpd_t *r, const mpd_t *x, int prec);

#endif /* _C23_TRANS_CORE_H */
