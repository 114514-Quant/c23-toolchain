/* longdouble_variants.c — long double (l-suffix) versions of the
 * transcendental functions owned by W2-LIBC-MATH2.
 *
 * Per the task brief the l variants may be implemented through double
 * precision: the argument is narrowed to double, the double function is
 * evaluated, and the result is widened back to long double (the widening
 * is exact; only the argument loses precision beyond binary64).
 *
 * fabsl belongs to W2-LIBC-MATH1 and is deliberately not defined here.
 */
#include "mconf.h"

#define L1(name, expr) \
long double name(long double x) { return (expr); }

/* exponentials */
L1(expl,     exp((double)x))
L1(exp2l,    exp2((double)x))
L1(exp10l,   exp10((double)x))
L1(expm1l,   expm1((double)x))
L1(exp2m1l,  exp2m1((double)x))
L1(exp10m1l, exp10m1((double)x))

/* logarithms */
L1(logl,     log((double)x))
L1(log2l,    log2((double)x))
L1(log10l,   log10((double)x))
L1(log1pl,   log1p((double)x))
L1(log2p1l,  log2p1((double)x))
L1(log10p1l, log10p1((double)x))
L1(logp1l,   logp1((double)x))

/* trigonometric */
L1(sinl,   sin((double)x))
L1(cosl,   cos((double)x))
L1(tanl,   tan((double)x))
L1(asinl,  asin((double)x))
L1(acosl,  acos((double)x))
L1(atanl,  atan((double)x))
L1(sinpil,  sinpi((double)x))
L1(cospil,  cospi((double)x))
L1(tanpil,  tanpi((double)x))
L1(asinpil,  asinpi((double)x))
L1(acospil,  acospi((double)x))
L1(atanpil,  atanpi((double)x))

long double atan2l(long double y, long double x)
{
	return atan2((double)y, (double)x);
}

long double atan2pil(long double y, long double x)
{
	return atan2pi((double)y, (double)x);
}

/* hyperbolic */
L1(sinhl,   sinh((double)x))
L1(coshl,   cosh((double)x))
L1(tanhl,   tanh((double)x))
L1(asinhl,  asinh((double)x))
L1(acoshl,  acosh((double)x))
L1(atanhl,  atanh((double)x))

/* error and gamma functions */
L1(erfl,     erf((double)x))
L1(erfcl,    erfc((double)x))
L1(tgammal,  tgamma((double)x))
L1(lgammal,  lgamma((double)x))

/* powers and roots */
L1(cbrtl,   cbrt((double)x))
L1(rsqrtl,  rsqrt((double)x))

long double hypotl(long double x, long double y)
{
	return hypot((double)x, (double)y);
}

long double powl(long double x, long double y)
{
	return pow((double)x, (double)y);
}

long double pownl(long double x, long long n)
{
	return pown((double)x, n);
}

long double powrl(long double x, long double y)
{
	return powr((double)x, (double)y);
}

long double rootnl(long double x, long long q)
{
	return rootn((double)x, q);
}

long double compoundnl(long double p, long long r)
{
	return compoundn((double)p, r);
}
