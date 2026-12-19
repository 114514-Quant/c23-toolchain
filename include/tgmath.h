/* tgmath.h — C23 §7.27 type-generic math (real and complex).
 *
 * Implemented with _Generic on the common type of the arguments, as required
 * by the task spec.  The controlling expression of _Generic is not evaluated,
 * so each argument is evaluated exactly once (at the call itself).
 *
 * The double-named function (e.g. `sin`) appears inside the expansion of the
 * macro of the same name; C's "blue paint" rule keeps it from expanding
 * recursively, so it designates the <math.h> function.  For the functions
 * that <complex.h> also declares (§7.27p2), a complex argument selects the
 * c-prefixed <complex.h> function.
 */
#ifndef _C23_TGMATH_H
#define _C23_TGMATH_H

/* §7.27p1: the plain (double-named) functions designated inside the generic
 * macros are the <math.h> functions, so math.h must be in scope. */
#include <math.h>
#include <complex.h>

/* One real-floating argument: pick the f/l variant by the type of x. */
#define __c23_tg1(fn, x) \
  _Generic((x) + 0, float: fn##f, double: fn, long double: fn##l, default: fn)((x))

/* Representative type of one argument (C23 7.27p3): an integer argument
 * counts as double, so only float and long double map away from double.
 * Mapping each argument to a representative first and then taking the
 * common type of the representatives avoids the usual arithmetic
 * conversions of the original arguments, which would let a float
 * argument swallow an integer one (e.g. hypot(1, 2.0f) must be hypot). */
#define __c23_tgt(x) \
  _Generic((x), float: 0.0f, long double: 0.0L, default: 0.0)

/* Two real-floating arguments: the common type of the representatives. */
#define __c23_tg2(fn, x, y) \
  _Generic(__c23_tgt(x) + __c23_tgt(y), float: fn##f, double: fn, long double: fn##l, default: fn)((x), (y))

/* One argument that may be complex: a complex type selects the c-prefixed
 * function of the same precision, a real type the plain math.h one. */
#define __cgt1(fn, cfn, x) \
  _Generic((x), \
    float _Complex: cfn##f, double _Complex: cfn, long double _Complex: cfn##l, \
    float: fn##f, double: fn, long double: fn##l, default: fn)((x))

/* Two arguments that may be complex (only pow has a complex form). */
#define __cgt2(fn, cfn, x, y) \
  _Generic((x) + (y), \
    float _Complex: cfn##f, double _Complex: cfn, long double _Complex: cfn##l, \
    float: fn##f, double: fn, long double: fn##l, default: fn)((x), (y))

/* Trigonometric and hyperbolic. */
#define acos(x)   __cgt1(acos, cacos, x)
#define asin(x)   __cgt1(asin, casin, x)
#define atan(x)   __cgt1(atan, catan, x)
#define atan2(x, y) __c23_tg2(atan2, x, y)
#define acosh(x)  __cgt1(acosh, cacosh, x)
#define asinh(x)  __cgt1(asinh, casinh, x)
#define atanh(x)  __cgt1(atanh, catanh, x)
#define cos(x)    __cgt1(cos, ccos, x)
#define sin(x)    __cgt1(sin, csin, x)
#define tan(x)    __cgt1(tan, ctan, x)
#define cosh(x)   __cgt1(cosh, ccosh, x)
#define sinh(x)   __cgt1(sinh, csinh, x)
#define tanh(x)   __cgt1(tanh, ctanh, x)

/* Exponential, logarithm, power, square root, absolute value. */
#define exp(x)    __cgt1(exp, cexp, x)
#define log(x)    __cgt1(log, clog, x)
#define pow(x, y) __cgt2(pow, cpow, x, y)
#define sqrt(x)   __cgt1(sqrt, csqrt, x)
#define fabs(x)   __cgt1(fabs, cabs, x)

/* The remaining real-only type-generic functions (unchanged). */
#define acospi(x)   __c23_tg1(acospi, x)
#define asinpi(x)   __c23_tg1(asinpi, x)
#define atanpi(x)   __c23_tg1(atanpi, x)
#define atan2pi(x, y) __c23_tg2(atan2pi, x, y)
#define acospi(x)   __c23_tg1(acospi, x)
#define cbrt(x)   __c23_tg1(cbrt, x)
#define ceil(x)   __c23_tg1(ceil, x)
#define exp2(x)   __c23_tg1(exp2, x)
#define exp10(x)  __c23_tg1(exp10, x)
#define expm1(x)  __c23_tg1(expm1, x)
#define floor(x)  __c23_tg1(floor, x)
#define hypot(x, y) __c23_tg2(hypot, x, y)
#define log10(x)  __c23_tg1(log10, x)
#define log1p(x)  __c23_tg1(log1p, x)
#define log2(x)   __c23_tg1(log2, x)
#define logb(x)   __c23_tg1(logb, x)
#define nearbyint(x) __c23_tg1(nearbyint, x)
#define rint(x)   __c23_tg1(rint, x)
#define round(x)  __c23_tg1(round, x)
#define roundeven(x) __c23_tg1(roundeven, x)
#define trunc(x)  __c23_tg1(trunc, x)

/* Remainder, manipulation, maximum/minimum, FMA. */
#define fmod(x, y)     __c23_tg2(fmod, x, y)
#define remainder(x, y) __c23_tg2(remainder, x, y)
#define fdim(x, y)     __c23_tg2(fdim, x, y)
#define fmax(x, y)     __c23_tg2(fmax, x, y)
#define fmin(x, y)     __c23_tg2(fmin, x, y)
#define fmaximum(x, y) __c23_tg2(fmaximum, x, y)
#define fminimum(x, y) __c23_tg2(fminimum, x, y)
#define copysign(x, y) __c23_tg2(copysign, x, y)
#define nextafter(x, y) __c23_tg2(nextafter, x, y)
#define fma(x, y, z) \
  _Generic((__c23_tgt(x) + __c23_tgt(y) + __c23_tgt(z)), \
           float: fmaf, double: fma, long double: fmal, default: fma)((x), (y), (z))

/* Mixed-type signatures: the generic type is that of the floating argument. */
#define ldexp(x, n) \
  _Generic((x) + 0, float: ldexpf, double: ldexp, long double: ldexpl, default: ldexp)((x), (n))
#define frexp(x, e) \
  _Generic((x) + 0, float: frexpf, double: frexp, long double: frexpl, default: frexp)((x), (e))

#endif /* _C23_TGMATH_H */
