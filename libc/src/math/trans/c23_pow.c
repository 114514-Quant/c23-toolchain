/* c23_pow.c — C23 pown / powr / rootn / rsqrt / compoundn.
 *
 * pown(x, n)   = x^n with integer n: delegated to pow(x, (double)n);
 *                every |n| <= 2^53 is exactly representable and musl's
 *                pow keeps the logarithm in double-double, so integer
 *                results (pown(2,3) = 8) come out bit-exact.
 * powr(x, y)   = exp(y*log(x)) for x > 0; negative x is invalid (unlike
 *                pow), zero follows the exp(y*log(0)) limits.
 * rootn(x, q)  = x^(1/q) with integer q; q = 2 and 4 use the correctly
 *                rounded internal sqrt (exact for perfect powers), q = 3
 *                uses cbrt, other q use pow(|x|, 1/q) with the sign rule
 *                (negative x is valid for odd q only).
 * rsqrt(x)     = 1/sqrt(x) via the correctly rounded internal sqrt.
 * compoundn(p, r) = (1+p)^r.
 */
#include "mconf.h"

double pown(double x, long long n)
{
	return pow(x, (double)n);
}

double powr(double x, double y)
{
	if (x > 0.0)
		return pow(x, y);
	if (x == 0.0) {
		if (y > 0.0)
			return 0.0;
		if (y < 0.0)
			return __math_oflow(0);
	}
	return __math_invalid(x);   /* x < 0, or y nan, or 0^0: C23 §7.12.10.9 */
}

double rootn(double x, long long q)
{
	double ax, r;
	int oddq;

	if (x != x)
		return x;
	if (q == 0)
		return __math_invalid(x);   /* C23 §7.12.10.10: q = 0 invalid */

	oddq = (int)(q & 1);     /* two's complement: correct parity */

	if (x == 0.0) {
		if (q < 0)
			return __math_oflow(signbit(x) && oddq);
		return (oddq && signbit(x)) ? x : 0.0;
	}

	ax = i_fabs(x);
	if (q < 0) {
		if (q == -9223372036854775807LL - 1) {
			/* |q| = 2^63 (even): rootn = 1/x^(1/2^63) ~= 1 */
			if (x < 0.0)
				return 0.0 / 0.0;
			return 1.0 / pow(ax, 1.0 / 9223372036854775808.0);
		}
		r = rootn(x, -q);
		return 1.0 / r;
	}

	if (x < 0.0 && !oddq)
		return __math_invalid(x);   /* even root of negative: C23 §7.12.10.4 */

	switch (q) {
	case 1:
		return x;
	case 2:
		return i_sqrt(ax);
	case 3:
		return (x < 0.0) ? -cbrt(ax) : cbrt(x);
	case 4:
		return i_sqrt(i_sqrt(ax));
	default:
		r = pow(ax, 1.0 / (double)q);
		return (x < 0.0) ? -r : r;
	}
}

double rsqrt(double x)
{
	if (x != x)
		return x;
	if (x == 0.0)
		return __math_divzero(signbit(x));
	if (x < 0.0)
		return __math_invalid(x);
	return 1.0 / i_sqrt(x);
}

double compoundn(double p, long long r)
{
	/* (1+p)^r with pown semantics: pown(x, 0) = 1 even for NaN x
	   (C23 F.9.4.4), so n = 0 short-circuits before the NaN check. */
	if (r == 0)
		return 1.0;
	if (p != p)
		return p;
	return pown(1.0 + p, r);
}
