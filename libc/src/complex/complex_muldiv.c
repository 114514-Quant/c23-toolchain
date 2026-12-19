/* libgcc-compatible complex multiply/divide helpers.  The compiler emits
   calls to these for complex*complex and complex/complex (Annex G.5.1
   inf/nan recovery, as GCC's default -fno-cx-limited-range). */
#include <complex.h>
#include <math.h>

#define DEFINE_MULDIV(F, L, FABS, BIG) \
F _Complex __mul##L##c3(F a, F b, F c, F d) \
{ \
  F ac = a * c, bd = b * d, ad = a * d, bc = b * c, x, y; \
  x = ac - bd; \
  y = ad + bc; \
  if (isnan(x) && isnan(y)) { \
    int recalc = 0; \
    if (isinf(a) || isinf(b)) { \
      a = copysign(isinf(a) ? (F)1 : (F)0, a); \
      b = copysign(isinf(b) ? (F)1 : (F)0, b); \
      if (isnan(c)) c = copysign((F)0, c); \
      if (isnan(d)) d = copysign((F)0, d); \
      recalc = 1; \
    } \
    if (isinf(c) || isinf(d)) { \
      c = copysign(isinf(c) ? (F)1 : (F)0, c); \
      d = copysign(isinf(d) ? (F)1 : (F)0, d); \
      if (isnan(a)) a = copysign((F)0, a); \
      if (isnan(b)) b = copysign((F)0, b); \
      recalc = 1; \
    } \
    if (!recalc) { \
      x = (F)NAN; \
      y = (F)NAN; \
    } else { \
      x = BIG * (a * c - b * d); \
      y = BIG * (a * d + b * c); \
    } \
  } \
  return __builtin_complex(x, y); \
} \
F _Complex __div##L##c3(F a, F b, F c, F d) \
{ \
  F x, y, denom; \
  if (FABS(c) < FABS(d)) { \
    F ratio = c / d; \
    denom = c * ratio + d; \
    x = (a * ratio + b) / denom; \
    y = (b * ratio - a) / denom; \
  } else { \
    F ratio = d / c; \
    denom = d * ratio + c; \
    x = (a + b * ratio) / denom; \
    y = (b - a * ratio) / denom; \
  } \
  if (isnan(x) && isnan(y)) { \
    if (denom == (F)0 && (!isnan(a) || !isnan(b))) { \
      x = copysign(BIG, denom) * c; \
      y = copysign(BIG, denom) * d; \
    } else if ((isinf(a) || isinf(b)) && isfinite(c) && isfinite(d)) { \
      a = copysign(isinf(a) ? (F)1 : (F)0, a); \
      b = copysign(isinf(b) ? (F)1 : (F)0, b); \
      x = BIG * (a * c + b * d); \
      y = BIG * (b * c - a * d); \
    } else if (isinf(denom) && isfinite(a) && isfinite(b)) { \
      c = copysign(isinf(c) ? (F)1 : (F)0, c); \
      d = copysign(isinf(d) ? (F)1 : (F)0, d); \
      x = (F)0 * (a * c + b * d); \
      y = (F)0 * (b * c - a * d); \
    } \
  } \
  return __builtin_complex(x, y); \
}

DEFINE_MULDIV(float, s, fabsf, HUGE_VALF)
DEFINE_MULDIV(double, d, fabs, HUGE_VAL)
DEFINE_MULDIV(long double, x, fabsl, HUGE_VALL)
