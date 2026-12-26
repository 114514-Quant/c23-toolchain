/* mconf.h — internal configuration and helpers for the transcendental
 * <math.h> functions (W2-LIBC-MATH2).
 *
 * Adapted from musl libc (src/internal/libm.h, MIT license) with the
 * project constraints from docs/DESIGN.md: only the builtins listed in
 * docs/DESIGN.md §3 are used, no inline assembly, no external libc calls.
 * Functions owned by the W2-LIBC-MATH1 task (fabs, floor, sqrt, ...) are
 * provided here as internal `i_*` helpers so this directory is
 * self-contained and does not create duplicate symbols.
 *
 * The double-precision algorithms are derived from:
 *   - musl libc (MIT license), which is in turn derived from
 *   - FDLIBM (Copyright (C) 1993, 2004 Sun Microsystems, Inc.; freely
 *     redistributable provided the copyright notice is preserved).
 */
#ifndef _C23_TRANS_MCONF_H
#define _C23_TRANS_MCONF_H

#include <math.h>
#include <stdint.h>
#include <float.h>

/* Support non-nearest rounding mode handling like musl. */
#define WANT_ROUNDING 1
/* Signaling NaN support (musl keeps this off). */
#define WANT_SNAN 0
#define issignalingf_inline(x) 0
#define issignaling_inline(x) 0

#ifndef TOINT_INTRINSICS
#define TOINT_INTRINSICS 0
#endif

/* musl marks internal symbols hidden; we have no visibility control and
 * do not need it inside a static archive. */
#define hidden

/* No static branch prediction intrinsics: keep the code plain C23 so it
 * also compiles with c23cc. */
#define predict_true(x) (x)
#define predict_false(x) (x)

/* Evaluate an expression with the precision of its type (barrier against
 * excess precision / constant folding). */
static inline float eval_as_float(float x)
{
	float y = x;
	return y;
}

static inline double eval_as_double(double x)
{
	double y = x;
	return y;
}

static inline float fp_barrierf(float x)
{
	volatile float y = x;
	return y;
}

static inline double fp_barrier(double x)
{
	volatile double y = x;
	return y;
}

static inline void fp_force_evalf(float x)
{
	volatile float y;
	y = x;
}

static inline void fp_force_eval(double x)
{
	volatile double y;
	y = x;
}

#define FORCE_EVAL(x) do {                        \
	if (sizeof(x) == sizeof(float))           \
		fp_force_evalf(x);                \
	else                                      \
		fp_force_eval(x);                 \
} while (0)

#define asuint(f)    ((union { float _f; uint32_t _i; }){f})._i
#define asfloat(i)   ((union { uint32_t _i; float _f; }){i})._f
#define asuint64(f)  ((union { double _f; uint64_t _i; }){f})._i
#define asdouble(i)  ((union { uint64_t _i; double _f; }){i})._f

#define EXTRACT_WORDS(hi, lo, d)                  \
do {                                              \
	uint64_t __u = asuint64(d);               \
	(hi) = __u >> 32;                         \
	(lo) = (uint32_t)__u;                     \
} while (0)

#define GET_HIGH_WORD(hi, d)                      \
do {                                              \
	(hi) = asuint64(d) >> 32;                 \
} while (0)

#define GET_LOW_WORD(lo, d)                       \
do {                                              \
	(lo) = (uint32_t)asuint64(d);             \
} while (0)

#define INSERT_WORDS(d, hi, lo)                   \
do {                                              \
	(d) = asdouble(((uint64_t)(hi) << 32) | (uint32_t)(lo)); \
} while (0)

#define SET_HIGH_WORD(d, hi)                      \
	INSERT_WORDS(d, hi, (uint32_t)asuint64(d))

#define SET_LOW_WORD(d, lo)                       \
	INSERT_WORDS(d, asuint64(d) >> 32, lo)

#define GET_FLOAT_WORD(w, d)                      \
do {                                              \
	(w) = asuint(d);                          \
} while (0)

#define SET_FLOAT_WORD(d, w)                      \
do {                                              \
	(d) = (w);                                \
} while (0)

/* ---- internal cross-module interface ------------------------------------ *
 * These functions are defined in this directory (musl-derived kernels and
 * error helpers) and used by several translation units. */
hidden int    __rem_pio2_large(double *, double *, int, int, int);
hidden int    __rem_pio2(double, double *);
hidden double __sin(double, double, int);
hidden double __cos(double, double);
hidden double __tan(double, double, int);
hidden double __expo2(double, double);

/* error handling helpers (raise the FP exceptions; errno is not tracked) */
hidden double __math_xflow(uint32_t, double);
hidden double __math_uflow(uint32_t);
hidden double __math_oflow(uint32_t);
hidden double __math_divzero(uint32_t);
hidden double __math_invalid(double);

/* ---- internal replacements for W2-LIBC-MATH1 functions ----------------- *
 * The exact-function task owns fabs/floor/sqrt/... in the libc build, so
 * this directory must not define or call them by those names.  These
 * bit-level helpers are self-contained and < 1 ULP. */

static inline double i_fabs(double x)
{
	union { double f; uint64_t i; } u = {x};
	u.i &= (uint64_t)-1 >> 1;
	return u.f;
}

static inline float i_fabsf(float x)
{
	union { float f; uint32_t i; } u = {x};
	u.i &= 0x7fffffffu;
	return u.f;
}

static inline double i_floor(double x)
{
	union { double f; uint64_t i; } u = {x};
	uint64_t sign = u.i >> 63;
	int e = (int)(u.i >> 52 & 0x7ff) - 0x3ff;
	if (e >= 52)
		return x;      /* integral, inf, nan */
	if (e < 0) {
		/* |x| < 1 (covers zero and subnormals) */
		if (x == 0.0)
			return x;
		return sign ? -1.0 : 0.0;
	}
	/* mask off the fractional bits */
	if (!(u.i & ((1ULL << (52 - e)) - 1)))
		return x;      /* already integral */
	u.i &= ~((1ULL << (52 - e)) - 1);
	if (sign)
		return u.f - 1.0;
	return u.f;
}

/* round to nearest, ties to even; valid for |x| < 2^52 (returns x above) */
static inline double i_rint(double x)
{
	double magic = 0x1.8p52; /* 2^52 + 2^51 */
	double r = (x + magic) - magic;
	return i_fabs(x) >= 0x1p52 ? x : r;
}

/* x * 2^n (musl scalbn.c, MIT) */
static inline double i_scalbn(double x, int n)
{
	union { double f; uint64_t i; } u;
	double y = x;

	if (n > 1023) {
		y *= 0x1p1023;
		n -= 1023;
		if (n > 1023) {
			y *= 0x1p1023;
			n -= 1023;
			if (n > 1023)
				n = 1023;
		}
	} else if (n < -1022) {
		/* keep final n < -53 to avoid double rounding in the subnormal range */
		y *= 0x1p-1022 * 0x1p53;
		n += 1022 - 53;
		if (n < -1022) {
			y *= 0x1p-1022 * 0x1p53;
			n += 1022 - 53;
			if (n < -1022)
				n = -1022;
		}
	}
	u.i = (uint64_t)(0x3ff + n) << 52;
	x = y * u.f;
	return x;
}

#include "isqrt.h"

#endif
