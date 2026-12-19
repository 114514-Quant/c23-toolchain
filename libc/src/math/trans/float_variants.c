/* float_variants.c — float (f-suffix) versions of the transcendental
 * functions owned by W2-LIBC-MATH2.
 *
 * Per the task brief the f variants may go through double precision:
 * each is computed as the double function of the widened argument and
 * rounded once to float.  The double implementations are <= 1 ULP, which
 * is far below float precision, so the results are within ~1 float ULP
 * of the correctly rounded value (and exact where the double result is
 * exactly representable, e.g. exp2f(10) = 1024).
 *
 * fabsf/fabsl belong to W2-LIBC-MATH1 and are deliberately not defined
 * here (only fabs itself is provided in fabs.c because the locked math2
 * tests reference it).
 */
#include "mconf.h"

#define F2(name, expr) \
float name(float x) { return (float)(expr); }

/* exponentials */
F2(expf,   exp((double)x))
F2(exp2f,  exp2((double)x))
F2(exp10f, exp10((double)x))
F2(expm1f, expm1((double)x))
F2(exp2m1f,  exp2m1((double)x))
F2(exp10m1f, exp10m1((double)x))

/* logarithms */
F2(logf,    log((double)x))
F2(log2f,   log2((double)x))
F2(log10f,  log10((double)x))
F2(log1pf,  log1p((double)x))
F2(log2p1f,  log2p1((double)x))
F2(log10p1f, log10p1((double)x))
F2(logp1f,   logp1((double)x))

/* trigonometric */
F2(sinf,   sin((double)x))
F2(cosf,   cos((double)x))
F2(tanf,   tan((double)x))
F2(asinf,  asin((double)x))
F2(acosf,  acos((double)x))
F2(atanf,  atan((double)x))
F2(sinpif,  sinpi((double)x))
F2(cospif,  cospi((double)x))
F2(tanpif,  tanpi((double)x))
F2(asinpif,  asinpi((double)x))
F2(acospif,  acospi((double)x))
F2(atanpif,  atanpi((double)x))

float atan2f(float y, float x)
{
	return (float)atan2((double)y, (double)x);
}

float atan2pif(float y, float x)
{
	return (float)atan2pi((double)y, (double)x);
}

/* hyperbolic */
F2(sinhf,   sinh((double)x))
F2(coshf,   cosh((double)x))
F2(tanhf,   tanh((double)x))
F2(asinhf,  asinh((double)x))
F2(acoshf,  acosh((double)x))
F2(atanhf,  atanh((double)x))

/* error and gamma functions */
F2(erff,     erf((double)x))
F2(erfcf,    erfc((double)x))
F2(tgammaf,  tgamma((double)x))
F2(lgammaf,  lgamma((double)x))

/* powers and roots */
F2(cbrtf,   cbrt((double)x))
F2(rsqrtf,  rsqrt((double)x))

float hypotf(float x, float y)
{
	return (float)hypot((double)x, (double)y);
}

float powf(float x, float y)
{
	return (float)pow((double)x, (double)y);
}

float pownf(float x, long long n)
{
	return (float)pown((double)x, n);
}

float powrf(float x, float y)
{
	return (float)powr((double)x, (double)y);
}

float rootnf(float x, long long q)
{
	return (float)rootn((double)x, q);
}

float compoundnf(float p, long long r)
{
	return (float)compoundn((double)p, r);
}
