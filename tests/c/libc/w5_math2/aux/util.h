/* shared helpers for the w5_math2 test suite (W5-H-MATH2); not a test itself */
#ifndef W5_MATH2_AUX_UTIL_H
#define W5_MATH2_AUX_UTIL_H

#include <math.h>
#include <errno.h>
#include <fenv.h>

static unsigned long long w5_ubits_d(double d)
{
	union { double d; unsigned long long u; } v;
	v.d = d;
	return v.u;
}

static unsigned int w5_ubits_f(float f)
{
	union { float f; unsigned int u; } v;
	v.f = f;
	return v.u;
}

/* order-preserving key: ULP distance is |key(a) - key(b)|, no overflow */
static unsigned long long w5_key_d(double d)
{
	unsigned long long u = w5_ubits_d(d);
	return u >> 63 ? ~u : u | 0x8000000000000000ULL;
}

static unsigned int w5_key_f(float f)
{
	unsigned int u = w5_ubits_f(f);
	return u >> 31 ? ~u : u | 0x80000000U;
}

/* 1 if got is within maxulp ULPs of want (NaN never matches) */
static int w5_ulp_d(double got, double want, unsigned long long maxulp)
{
	unsigned long long a, b;
	if (isnan(got) || isnan(want))
		return 0;
	a = w5_key_d(got);
	b = w5_key_d(want);
	return a >= b ? a - b <= maxulp : b - a <= maxulp;
}

static int w5_ulp_f(float got, float want, unsigned maxulp)
{
	unsigned a, b;
	if (isnan(got) || isnan(want))
		return 0;
	a = w5_key_f(got);
	b = w5_key_f(want);
	return a >= b ? a - b <= maxulp : b - a <= maxulp;
}

/* exact bit-pattern equality (distinguishes +0.0 from -0.0) */
static int w5_eq_d(double got, double want) { return w5_ubits_d(got) == w5_ubits_d(want); }

static int w5_eq_f(float got, float want) { return w5_ubits_f(got) == w5_ubits_f(want); }

/* errno currently equals e */
static int w5_errno_is(int e) { return errno == e; }

/* every flag in f is raised */
static int w5_raised(int f) { return (fetestexcept(f) & f) == f; }

#endif
