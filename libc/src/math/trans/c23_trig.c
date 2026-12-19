/* c23_trig.c — C23 sinpi/cospi/tanpi and inverse-pi functions.
 *
 * sinpi(x) = sin(pi*x) etc.  Reduction: k = rint(x), r = x - k (exact by
 * Sterbenz for |x| < 2^52), r in [-0.5, 0.5].  Then
 *   sinpi(x) = (-1)^k * sin(pi*r)
 *   cospi(x) = (-1)^k * cos(pi*r)
 *   tanpi(x) = tan(pi*r)
 * sin(pi*r)/cos(pi*r) are evaluated with the musl kernels on a further
 * reduction to |arg| <= pi/4 using the exact identities
 *   sin(pi*r) = cos(pi*(r - sign(r)*0.5)) * sign(r)   for |r| > 0.25
 *   cos(pi*r) = sin(pi*(0.5 - |r|))                   for |r| > 0.25
 *   tan(pi*r) = -1/tan(pi*(r - sign(r)*0.5))          for |r| > 0.25
 * so the special points come out exactly: sinpi(+-0.5) = +-1,
 * cospi(+-0.5) = 0, tanpi(+-0.25) = +-1, sinpi(integer) = 0.
 *
 * Inverses: asinpi(x) = asin(x)/pi, acospi(x) = acos(x)/pi,
 * atanpi(x) = atan(x)/pi, atan2pi(y, x) = atan2(y, x)/pi.
 */
#include "mconf.h"

static const double Pi = 0x1.921fb54442d18p+1;

double sinpi(double x)
{
	double r, s;
	uint64_t ix, sign;
	long long k;

	ix = asuint64(x);
	if ((ix >> 52 & 0x7ff) == 0x7ff) {
		if (x == x)
			return __math_invalid(x);   /* +-inf: domain error */
		return x;                       /* nan stays nan */
	}
	if (x == 0.0)
		return x;               /* sinpi(+-0) = +-0 */

	sign = ix >> 63;
	x = i_fabs(x);
	if (x >= 0x1p52)
		return 0.0;             /* |x| >= 2^52 is integral: sinpi = 0 */

	k = (long long)i_rint(x);
	r = x - (double)k;          /* exact, r in [-0.5, 0.5] */

	if (r <= 0.25 && r >= -0.25) {
		s = __sin(Pi * r, 0.0, 0);
	} else {
		/* sin(pi*r) = cos(pi*(r - sign(r)*0.5)) * sign(r) */
		s = __cos(Pi * (r - (r < 0 ? -0.5 : 0.5)), 0.0);
		if (r < 0)
			s = -s;
	}
	if (k & 1)
		s = -s;
	return sign ? -s : s;
}

double cospi(double x)
{
	double r, s;
	uint64_t ix;
	long long k;

	ix = asuint64(x);
	if ((ix >> 52 & 0x7ff) == 0x7ff) {
		if (x == x)
			return __math_invalid(x);   /* +-inf: domain error */
		return x;                       /* nan stays nan */
	}
	if (x == 0.0)
		return 1.0;

	x = i_fabs(x);
	if (x >= 0x1p53)
		return 1.0;             /* integral and even */
	if (x >= 0x1p52)
		return (asuint64(x) & 1) ? -1.0 : 1.0;  /* odd/even integer */

	k = (long long)i_rint(x);
	r = x - (double)k;          /* exact, r in [-0.5, 0.5] */

	if (r <= 0.25 && r >= -0.25) {
		s = __cos(Pi * r, 0.0);
	} else {
		/* cos(pi*r) = sin(pi*(0.5 - |r|)) */
		s = __sin(Pi * (0.5 - (r < 0 ? -r : r)), 0.0, 0);
	}
	if (k & 1)
		s = -s;
	return s;
}

double tanpi(double x)
{
	double r, t;
	uint64_t ix, sign;
	long long k;

	ix = asuint64(x);
	if ((ix >> 52 & 0x7ff) == 0x7ff) {
		if (x == x)
			return __math_invalid(x);   /* +-inf: domain error */
		return x;                       /* nan stays nan */
	}
	if (x == 0.0)
		return x;               /* tanpi(+-0) = +-0 */

	sign = ix >> 63;
	x = i_fabs(x);
	if (x >= 0x1p52)
		return 0.0;             /* integral argument */

	k = (long long)i_rint(x);
	r = x - (double)k;          /* exact, r in [-0.5, 0.5] */

	if (r == 0.25)
		t = 1.0;
	else if (r == -0.25)
		t = -1.0;
	else if (r == 0.5 || r == -0.5) {
		/* pole: tanpi(n + 1/2) = +inf for even n, -inf for odd n
		 * (C23 F.10.1); with r = +1/2 the integer is k, with
		 * r = -1/2 it is k-1. */
		if (r == 0.5)
			t = (k & 1) ? -INFINITY : INFINITY;
		else
			t = (k & 1) ? INFINITY : -INFINITY;
	}
	else if (r <= 0.25 && r >= -0.25)
		t = __tan(Pi * r, 0.0, 0);
	else
		t = -1.0 / __tan(Pi * (r - 0.5), 0.0, 0);
	return sign ? -t : t;
}

double asinpi(double x)
{
	return asin(x) / Pi;
}

double acospi(double x)
{
	return acos(x) / Pi;
}

double atanpi(double x)
{
	return atan(x) / Pi;
}

double atan2pi(double y, double x)
{
	return atan2(y, x) / Pi;
}
