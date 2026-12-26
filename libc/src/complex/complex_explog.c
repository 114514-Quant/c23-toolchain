/* Complex exponential, logarithm, power and square root (C23 7.3.9). */
#include "complex_internal.h"

#define DEFINE_EXPLOG(F, L, BIG) \
CSQRT_CORE(F, L) \
CEXP_SPEC(F, L) \
CLOG_SPEC(F, L) \
C_PUB(F, cexp, L) C_PUB(F, clog, L) C_PUB(F, csqrt, L) \
F _Complex cpow##L(F _Complex z, F _Complex c) \
{ \
  F zr, zi, cr, ci; \
  C_PARTS(c, cr, ci, F); \
  C_PARTS(z, zr, zi, F); \
  if (cr == 0 && ci == 0) \
    return __builtin_complex((F)1, (F)0); \
  if (zr == 0 && zi == 0) \
    return __builtin_complex((F)0, (F)0); \
  { \
    F zr_, zi_; \
    F _Complex w; \
    C_PARTS(z, zr_, zi_, F); \
    w = clog_spec_##L(zr_, zi_); \
    F _Complex p = c * w; \
    F pr, pi; \
    C_PARTS(p, pr, pi, F); \
    return cexp_spec_##L(pr, pi); \
  } \
}

DEFINE_EXPLOG(float, f, HUGE_VALF)
DEFINE_EXPLOG(double, , HUGE_VAL)
DEFINE_EXPLOG(long double, l, HUGE_VALL)
