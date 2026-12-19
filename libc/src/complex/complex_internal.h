/* Shared static helpers for the complex implementations.  Each public
   entry point is a plain function; the per-type cores are instantiated
   as `static` in the including .c file.  Special-value handling follows
   C23 Annex G (matching glibc), including the signs of zero and
   infinity results on the axes and branch cuts. */
#ifndef _COMPLEX_INTERNAL_H
#define _COMPLEX_INTERNAL_H

#include <complex.h>
#include <math.h>
#include <string.h>

/* Quiet NaN with clear / set sign bit, and the constants used below. */
#define C_NAN(F)  ((F)NAN)
#define C_NANS(F) (-(F)NAN)
#define C_INF(F)  ((F)INFINITY)
#define C_PI(F)   ((F)3.14159265358979323846L)
#define C_PI2(F)  ((F)1.57079632679489661924L)
#define C_PI4(F)  ((F)0.78539816339744830962L)

/* Read the real/imaginary parts of a complex object (C23 6.2.5p13). */
#define C_PARTS(z, x, y, F) \
  do { F p_[2]; memcpy(p_, &(z), sizeof p_); (x) = p_[0]; (y) = p_[1]; } while (0)

/* Public wrapper for a static per-type core. */
#define C_PUB(F, name, L) \
  F _Complex name##L(F _Complex z) { F x_, y_; C_PARTS(z, x_, y_, F); return name##_spec_##L(x_, y_); }

/* sqrt(x + iy) via the standard half-angle formula, with the Annex G
   special cases on the axes. */
#define CSQRT_CORE(F, L) \
static F _Complex csqrt_spec_##L(F x, F y) \
{ \
  F t; \
  if (isnan(x)) { \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), copysign##L(C_INF(F), y)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isnan(y)) { \
    if (isinf(x)) { \
      if (x > 0) \
        return __builtin_complex(C_INF(F), (F)0 * y); \
      return __builtin_complex((F)0 * y, C_INF(F)); \
    } \
    return __builtin_complex(C_NAN(F), y); \
  } \
  if (isinf(y)) \
    return __builtin_complex(C_INF(F), copysign##L(C_INF(F), y)); \
  if (isinf(x)) { \
    if (x < 0) \
      return __builtin_complex((F)0, copysign##L(C_INF(F), y)); \
    return __builtin_complex((F)INFINITY, (F)0 * y); \
  } \
  if (x == 0 && y == 0) \
    return __builtin_complex((F)0, y); \
  t = sqrt##L((fabs##L(x) + hypot##L(x, y)) / 2); \
  if (t == 0) \
    return __builtin_complex((F)0, y); \
  if (x >= 0) \
    return __builtin_complex(t, y / (2 * t)); \
  return __builtin_complex(fabs##L(y) / (2 * t), copysign##L(t, y)); \
}

/* asinh(x + iy) = log(z + sqrt(z*z + 1)), with the square root computed
   from the parts of z*z + 1 so large |z| does not overflow.  General
   formula, for interior points only. */
#define CASINH_GEN(F, L, THRESH) \
static F _Complex casinh_gen_##L(F x, F y) \
{ \
  F re, im, t, sr, si; \
  if (x == 0 && y == 0) \
    return __builtin_complex(x, y); \
  re = x * x - y * y + 1; \
  im = 2 * x * y; \
  t = sqrt##L((fabs##L(re) + hypot##L(re, im)) / 2); \
  if (t == 0) { sr = 0; si = im; } \
  else if (re >= 0) { sr = t; si = im / (2 * t); } \
  else { sr = fabs##L(im) / (2 * t); si = copysign##L(t, im); } \
  x += sr; y += si; \
  return __builtin_complex(log##L(hypot##L(x, y)), atan2##L(y, x)); \
}

/* ---- csin ---- */
#define CSIN_SPEC(F, L) \
static F _Complex csin_spec_##L(F x, F y) \
{ \
  if (x == 0) \
    return __builtin_complex(x, sinh##L(y)); \
  if (y == 0) { \
    if (isinf(x)) \
      return __builtin_complex(sin##L(x), y); \
    return __builtin_complex(sin##L(x), \
                             copysign##L((F)0, y) * copysign##L((F)1, cos##L(x))); \
  } \
  if (isnan(y)) \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  if (isinf(y)) { \
    if (isnan(x)) \
      return __builtin_complex(x, C_INF(F)); \
    if (isinf(x)) \
      return __builtin_complex(C_NANS(F), C_INF(F)); \
    return __builtin_complex(sin##L(x) * C_INF(F), \
                             cos##L(x) * copysign##L(C_INF(F), y)); \
  } \
  if (isinf(x)) \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  return __builtin_complex(sin##L(x) * cosh##L(y), cos##L(x) * sinh##L(y)); \
}

/* ---- ccos ---- */
#define CCOS_SPEC(F, L) \
static F _Complex ccos_spec_##L(F x, F y) \
{ \
  if (x == 0) { \
    if (isnan(y)) \
      return __builtin_complex(y, x); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), \
        (signbit(x) ^ signbit(y)) ? (F)0 : -(F)0); \
    return __builtin_complex(cos##L(x) * cosh##L(y), \
                             -sin##L(x) * sinh##L(y)); \
  } \
  if (isnan(x)) { \
    if (y == 0) \
      return __builtin_complex(x, (F)0); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NAN(F)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isinf(x)) { \
    if (y == 0) \
      return __builtin_complex(C_NANS(F), (F)0); \
    if (isnan(y)) \
      return __builtin_complex(C_NAN(F), C_NAN(F)); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NANS(F)); \
    return __builtin_complex(C_NANS(F), C_NAN(F)); \
  } \
  return __builtin_complex(cos##L(x) * cosh##L(y), \
                           -sin##L(x) * sinh##L(y)); \
}

/* ---- ctan ---- */
#define CTAN_SPEC(F, L) \
static F _Complex ctan_spec_##L(F x, F y) \
{ \
  F d; \
  if (y == 0) \
    return __builtin_complex(tan##L(x), y); \
  if (x == 0) { \
    if (isinf(y)) \
      return __builtin_complex(x, copysign##L((F)1, y)); \
    return __builtin_complex(x, tanh##L(y)); \
  } \
  if (isnan(y)) \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  if (isinf(y)) { \
    if (isnan(x)) \
      return __builtin_complex((F)0, copysign##L((F)1, y)); \
    if (isinf(x)) \
      return __builtin_complex(copysign##L((F)0, x), \
                               copysign##L((F)1, y)); \
    return __builtin_complex(copysign##L((F)0, sin##L(2 * x)), \
                             copysign##L((F)1, y)); \
  } \
  if (fabs##L(y) > 22) { \
    F e = exp##L(-2 * fabs##L(y)); \
    return __builtin_complex(2 * sin##L(2 * x) * e, \
                             copysign##L((F)1, y)); \
  } \
  d = cos##L(2 * x) + cosh##L(2 * y); \
  return __builtin_complex(sin##L(2 * x) / d, sinh##L(2 * y) / d); \
}

/* ---- csinh ---- */
#define CSINH_SPEC(F, L) \
static F _Complex csinh_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (y == 0) \
      return __builtin_complex(x, y); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (x == 0) { \
    if (isnan(y)) \
      return __builtin_complex(x, y); \
    if (isinf(y)) \
      return __builtin_complex(x, C_NANS(F)); \
    return __builtin_complex(sinh##L(x) * cos##L(y), cosh##L(x) * sin##L(y)); \
  } \
  if (isinf(x)) { \
    if (y == 0) \
      return __builtin_complex(x, copysign##L((F)0, y)); \
    if (isnan(y)) \
      return __builtin_complex(C_INF(F), C_NAN(F)); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NANS(F)); \
    return __builtin_complex(sinh##L(x) * cos##L(y), cosh##L(x) * sin##L(y)); \
  } \
  if (isinf(y)) \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  return __builtin_complex(sinh##L(x) * cos##L(y), cosh##L(x) * sin##L(y)); \
}

/* ---- ccosh ---- */
#define CCOSH_SPEC(F, L) \
static F _Complex ccosh_spec_##L(F x, F y) \
{ \
  if (x == 0) { \
    if (isnan(y)) \
      return __builtin_complex(y, (F)0); \
    if (isinf(y)) \
      return __builtin_complex(C_NAN(F), (F)0); \
  } else if (isnan(x)) { \
    if (y == 0) \
      return __builtin_complex(x, y); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } else if (isinf(x)) { \
    if (y == 0) \
      return __builtin_complex(C_INF(F), \
        copysign##L((F)0, x) * copysign##L((F)0, y)); \
    if (isnan(y)) \
      return __builtin_complex(C_INF(F), C_NAN(F)); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NANS(F)); \
  } else if (isinf(y)) { \
    return __builtin_complex(C_NANS(F), C_NAN(F)); \
  } \
  return __builtin_complex(cosh##L(x) * cos##L(y), sinh##L(x) * sin##L(y)); \
}

/* ---- ctanh ---- */
#define CTANH_SPEC(F, L) \
static F _Complex ctanh_spec_##L(F x, F y) \
{ \
  F d, e, s2; \
  if (x == 0) { \
    if (!isfinite(y)) \
      return __builtin_complex(x, C_NAN(F)); \
  } else if (isnan(x)) { \
    if (y == 0) \
      return __builtin_complex(x, y); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isinf(x)) { \
    s2 = sin##L(2 * y); \
    return __builtin_complex(copysign##L((F)1, x), \
                             isinf(y) ? copysign##L((F)0, y) \
                                      : (isnan(s2) ? (F)0 \
                                                   : copysign##L((F)0, s2))); \
  } \
  if (fabs##L(x) > 22) { \
    e = exp##L(-2 * fabs##L(x)); \
    return __builtin_complex(copysign##L((F)1, x), 2 * sin##L(2 * y) * e); \
  } \
  d = cosh##L(2 * x) + cos##L(2 * y); \
  return __builtin_complex(sinh##L(2 * x) / d, sin##L(2 * y) / d); \
}

/* ---- casin (general path composes casinh on the rotated argument) ---- */
#define CASIN_SPECIALS(F, L, THRESH) \
static F _Complex casin_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (isinf(y)) \
      return __builtin_complex(x, copysign##L(C_INF(F), y)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isnan(y)) { \
    if (x == 0) \
      return __builtin_complex(x, y); \
    if (isinf(x)) \
      return __builtin_complex(C_NAN(F), copysign##L(C_INF(F), y)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (y == 0) { \
    if (isinf(x)) \
      return __builtin_complex(copysign##L(C_PI2(F), x), \
                               copysign##L(C_INF(F), y)); \
    if (fabs##L(x) == 1) \
      return __builtin_complex(copysign##L(C_PI2(F), x), y); \
    if (fabs##L(x) > 1) \
      return __builtin_complex(copysign##L(C_PI2(F), x), \
                               copysign##L(acosh##L(fabs##L(x)), y)); \
    return __builtin_complex(asin##L(x), y); \
  } \
  if (x == 0) \
    return __builtin_complex(x, asinh##L(y)); \
  if (isinf(y)) { \
    if (isinf(x)) \
      return __builtin_complex(copysign##L(C_PI4(F), x), \
                               copysign##L(C_INF(F), y)); \
    return __builtin_complex(copysign##L((F)0, x), \
                             copysign##L(C_INF(F), y)); \
  } \
  if (isinf(x)) \
    return __builtin_complex(copysign##L(C_PI2(F), x), \
                             copysign##L(C_INF(F), y)); \
  { \
    F _Complex w = casinh_gen_##L(-y, x); \
    return __builtin_complex(cimag##L(w), creal##L(w) * -1); \
  } \
}

/* ---- catan (general formula; also used by catanh) ---- */
#define CATAN_GEN(F, L) \
static F _Complex catan_gen_##L(F x, F y) \
{ \
  F re = 0.5 * atan2##L(2 * x, 1 - x * x - y * y); \
  F im = 0.25 * (log##L(x * x + (y + 1) * (y + 1)) \
                 - log##L(x * x + (y - 1) * (y - 1))); \
  return __builtin_complex(re, im); \
}

#define CATAN_SPEC(F, L) \
static F _Complex catan_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (isinf(y)) \
      return __builtin_complex(x, copysign##L((F)0, y)); \
    if (y == 0) \
      return __builtin_complex(x, y); \
    return __builtin_complex(x, C_NAN(F)); \
  } \
  if (isinf(x)) \
    return __builtin_complex(copysign##L(C_PI2(F), x), \
                             copysign##L((F)0, y)); \
  if (isnan(y)) \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  if (y == 0) \
    return __builtin_complex(atan##L(x), y); \
  if (isinf(y)) \
    return __builtin_complex(copysign##L(C_PI2(F), x), \
                             copysign##L((F)0, y)); \
  { \
    F _Complex w = catan_gen_##L(x, y); \
    return w; \
  } \
}

/* ---- catanh ---- */
#define CATANH_SPEC(F, L) \
static F _Complex catanh_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (isinf(y)) \
      return __builtin_complex(copysign##L((F)0, x), \
                               copysign##L(C_PI2(F), y)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isnan(y)) { \
    if (x == 0) \
      return __builtin_complex(x, y); \
    if (isinf(x)) \
      return __builtin_complex(copysign##L((F)0, x), y); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isinf(x)) \
    return __builtin_complex(copysign##L((F)0, x), \
                             copysign##L(C_PI2(F), y)); \
  if (isinf(y)) \
    return __builtin_complex(copysign##L((F)0, x), \
                             copysign##L(C_PI2(F), y)); \
  if (x == 0) \
    return __builtin_complex(x, atan##L(y)); \
  if (y == 0) { \
    if (fabs##L(x) < 1) \
      return __builtin_complex(atanh##L(x), copysign##L((F)0, y)); \
    if (fabs##L(x) == 1) \
      return __builtin_complex(copysign##L(C_INF(F), x), \
                               copysign##L((F)0, y)); \
    { \
      F _Complex w = catan_gen_##L(-y, x); \
      return __builtin_complex(cimag##L(w), -creal##L(w)); \
    } \
  } \
  { \
    F _Complex w = catan_gen_##L(-y, x); \
    return __builtin_complex(cimag##L(w), -creal##L(w)); \
  } \
}

/* ---- cacosh ---- */
#define CACOSH_SPEC(F, L) \
static F _Complex cacosh_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NAN(F)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isnan(y)) { \
    if (x == 0) \
      return __builtin_complex(C_NAN(F), C_PI2(F)); \
    if (isinf(x)) \
      return __builtin_complex(C_INF(F), C_NAN(F)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isinf(y) && !isinf(x)) \
    return __builtin_complex(C_INF(F), copysign##L(C_PI2(F), y)); \
  if (x == 0) \
    return __builtin_complex(asinh##L(fabs##L(y)), copysign##L(C_PI2(F), y)); \
  if (isinf(x)) { \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), \
        copysign##L(x > 0 ? C_PI4(F) : 3 * C_PI4(F), y)); \
    if (x > 0) \
      return __builtin_complex(C_INF(F), copysign##L((F)0, y)); \
    return __builtin_complex(C_INF(F), copysign##L(C_PI(F), y)); \
  } \
  if (y == 0) { \
    if (fabs##L(x) > 1) \
      return __builtin_complex(acosh##L(fabs##L(x)), \
        copysign##L(x < 0 ? C_PI(F) : (F)0, y)); \
    return __builtin_complex((F)0, \
      copysign##L(acos##L(x), y)); \
  } \
  { \
    F _Complex a = csqrt_spec_##L(x - 1, y); \
    F _Complex b = csqrt_spec_##L(x + 1, y); \
    F re, im, ar, ai, br, bi; \
    C_PARTS(a, ar, ai, F); \
    C_PARTS(b, br, bi, F); \
    re = x + (ar * br - ai * bi); \
    im = y + (ar * bi + ai * br); \
    return __builtin_complex(log##L(hypot##L(re, im)), atan2##L(im, re)); \
  } \
}

/* ---- cexp ---- */
#define CEXP_SPEC(F, L) \
static F _Complex cexp_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (y == 0) \
      return __builtin_complex(x, y); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (y == 0) \
    return __builtin_complex(exp##L(x), y); \
  if (isinf(x) && x > 0) { \
    if (isnan(y)) \
      return __builtin_complex(C_INF(F), y); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NANS(F)); \
    return __builtin_complex(cos##L(y) * C_INF(F), \
                             sin##L(y) * C_INF(F)); \
  } \
  if (isinf(x)) { \
    if (isinf(y)) \
      return __builtin_complex((F)0, copysign##L((F)0, y)); \
    if (isnan(y)) \
      return __builtin_complex((F)0, (F)0); \
    return __builtin_complex((F)0 * cos##L(y), (F)0 * sin##L(y)); \
  } \
  { \
    F e = exp##L(x); \
    return __builtin_complex(e * cos##L(y), e * sin##L(y)); \
  } \
}

/* ---- clog ---- */
#define CLOG_SPEC(F, L) \
static F _Complex clog_spec_##L(F x, F y) \
{ \
  if (isnan(x) && isnan(y)) \
    return __builtin_complex(x, y); \
  if (isnan(x) && isinf(y)) \
    return __builtin_complex(C_INF(F), C_NAN(F)); \
  if (isnan(y) && isinf(x)) \
    return __builtin_complex(C_INF(F), C_NAN(F)); \
  return __builtin_complex(log##L(hypot##L(x, y)), atan2##L(y, x)); \
}

/* ---- casinh ---- */
#define CASINH_SPEC(F, L, THRESH) \
static F _Complex casinh_spec_##L(F x, F y) \
{ \
  if (isnan(x)) { \
    if (y == 0) \
      return __builtin_complex(x, y); \
    if (isinf(y)) \
      return __builtin_complex(C_INF(F), C_NAN(F)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (isnan(y)) { \
    if (isinf(x)) \
      return __builtin_complex(x, C_NAN(F)); \
    return __builtin_complex(C_NAN(F), C_NAN(F)); \
  } \
  if (y == 0) \
    return __builtin_complex(asinh##L(x), y); \
  if (x == 0) { \
    if (y == 0) \
      return __builtin_complex(x, y); \
    if (fabs##L(y) <= 1) \
      return __builtin_complex(x, asin##L(y)); \
    return __builtin_complex(copysign##L(acosh##L(fabs##L(y)), x), \
                             copysign##L(C_PI2(F), y)); \
  } \
  if (isinf(y)) { \
    if (isinf(x)) \
      return __builtin_complex(x, copysign##L(C_PI4(F), y)); \
    return __builtin_complex(copysign##L(C_INF(F), x), \
                             copysign##L(C_PI2(F), y)); \
  } \
  if (isinf(x)) \
    return __builtin_complex(x, copysign##L((F)0, y)); \
  return casinh_gen_##L(x, y); \
}

#endif