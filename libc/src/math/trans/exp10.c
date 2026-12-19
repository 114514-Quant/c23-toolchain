/* exp10.c — double-precision 10^x (C23).
 *
 * The naive exp2(x*log2(10)) loses up to ~ln2*|x*log2(10)|*2^-53 relative
 * error from the rounding of the exponent argument, which is far more than
 * 2 ULP for moderate |x|.  Instead the general path reuses pow(10, x):
 * musl's pow carries the logarithm in double-double (y, tail) through
 * exp_inline, so pow(10, x) is within ~0.54 ULP of the true 10^x for every
 * x.  Small integer exponents are answered from an exact table so that
 * exp10(1) == 10 and exp10(2) == 100 hold bit-exactly.
 */
#include "mconf.h"

double exp10(double x)
{
	static const double p10[23] = {
		1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7,
		1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
		1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22,
	};
	double_t t;
	int i;

	if (x != x)
		return x;

	/* exact for small integer exponents (10^k is exactly representable
	 * for k <= 22; division is correctly rounded for negative k) */
	t = i_rint(x);
	if (t == x && i_fabs(x) <= 22.0) {
		i = (int)t;
		return i >= 0 ? p10[i] : 1.0 / p10[-i];
	}

	return pow(10.0, x);
}
