/* c23_exp.c — C23 exp2m1 / exp10m1 (2^x - 1 and 10^x - 1).
 *
 * Two regimes, chosen so the total error stays within ~1 ULP:
 *  - |x| < 1 (resp. < 0.5): expm1(x * ln(base)).  The single rounding of
 *    the argument costs |x*ln(base)|*2^-53 absolute, at most ~0.7 ULP of
 *    the result there, and it shrinks proportionally with x, so the
 *    tiny-|x| absolute accuracy of expm1 is preserved (for |x| < 2^-53
 *    the result is exactly fl(x*ln(base))).
 *  - |x| >= 1 (resp. >= 0.5): exp_base(x) - 1.  base^x is at least 2
 *    (resp. 3.16) away from 1 and the subtraction is exact, so the error
 *    is that of exp2/exp10 (~0.5 ULP of base^x, <= 1 ULP of the result).
 * x == 0 is answered directly to preserve the sign of zero.
 */
#include "mconf.h"

static const double Ln2 = 0x1.62e42fefa39efp-1;   /* ln(2)  */
static const double Ln10 = 0x1.26bb1bbb55516p+1;   /* ln(10) */

double exp2m1(double x)
{
	if (x != x)
		return x;
	if (x == 0.0)
		return x;               /* exp2m1(+-0) = +-0 */
	if (x >= 1024.0)
		return __math_oflow(0);  /* exp2m1(+inf) = +inf */
	if (x <= -1075.0)
		return __math_uflow(0) - 1.0;  /* 2^x underflows -> -1 */
	if (x < 1.0 && x > -1.0)
		return expm1(x * Ln2);
	return exp2(x) - 1.0;
}

double exp10m1(double x)
{
	if (x != x)
		return x;
	if (x == 0.0)
		return x;               /* exp10m1(+-0) = +-0 */
	if (x >= 309.0)
		return __math_oflow(0);  /* exp10m1(+inf) = +inf */
	if (x <= -324.0)
		return __math_uflow(0) - 1.0;  /* 10^x underflows -> -1 */
	if (x < 0.5 && x > -0.5)
		return expm1(x * Ln10);
	return exp10(x) - 1.0;
}
