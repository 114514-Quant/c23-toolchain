/* shared helpers for the math2 test suite (W1-T-MATH2); not a test itself */
#ifndef MATH2_AUX_UTIL_H
#define MATH2_AUX_UTIL_H

#include <math.h>

static unsigned long long m2_ubits_d(double d) {
    union { double d; unsigned long long u; } v;
    v.d = d;
    return v.u;
}

static unsigned int m2_ubits_f(float f) {
    union { float f; unsigned int u; } v;
    v.f = f;
    return v.u;
}

/* order-preserving key: ULP distance is |key(a) - key(b)|, computed without overflow */
static unsigned long long m2_key_d(double d) {
    unsigned long long u = m2_ubits_d(d);
    return (u >> 63) ? ~u : (u | 0x8000000000000000ULL);
}

static unsigned int m2_key_f(float f) {
    unsigned int u = m2_ubits_f(f);
    return (u >> 31) ? ~u : (u | 0x80000000U);
}

/* 1 iff got is within maxulp ULPs of want (NaN never matches) */
static int m2_ulp_d(double got, double want, unsigned long long maxulp) {
    if (isnan(got) || isnan(want)) return 0;
    unsigned long long a = m2_key_d(got), b = m2_key_d(want);
    return (a >= b ? a - b : b - a) <= maxulp;
}

static int m2_ulp_f(float got, float want, unsigned maxulp) {
    if (isnan(got) || isnan(want)) return 0;
    unsigned a = m2_key_f(got), b = m2_key_f(want);
    return (a >= b ? a - b : b - a) <= maxulp;
}

/* exact bit-pattern equality (distinguishes +0.0 from -0.0) */
static int m2_eq_d(double got, double want) { return m2_ubits_d(got) == m2_ubits_d(want); }

static int m2_eq_f(float got, float want) { return m2_ubits_f(got) == m2_ubits_f(want); }

#endif
