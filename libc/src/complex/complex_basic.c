/* Basic complex accessors and value operations (C23 7.3.9.6).
 *
 * C23 6.2.5p13: each complex type has the same representation as an array
 * of two floating elements (real, imaginary), so the parts are read
 * through a memcpy into a two-element array. */
#include <complex.h>
#include <math.h>
#include <string.h>

#define DEFINE_PARTS(F, L) \
F creal##L(F _Complex z) { F p[2]; memcpy(p, &z, sizeof p); return p[0]; } \
F cimag##L(F _Complex z) { F p[2]; memcpy(p, &z, sizeof p); return p[1]; } \
F _Complex conj##L(F _Complex z) { F p[2]; memcpy(p, &z, sizeof p); return __builtin_complex(p[0], -p[1]); } \
F _Complex cproj##L(F _Complex z) \
{ \
  F p[2]; memcpy(p, &z, sizeof p); \
  if (isinf(p[0]) || isinf(p[1])) \
    return __builtin_complex((F)INFINITY, \
                             signbit(p[1]) ? -(F)0.0 : (F)0.0); \
  return z; \
} \
F carg##L(F _Complex z) { F p[2]; memcpy(p, &z, sizeof p); return atan2##L(p[1], p[0]); } \
F cabs##L(F _Complex z) { F p[2]; memcpy(p, &z, sizeof p); return hypot##L(p[0], p[1]); }

DEFINE_PARTS(float, f)
DEFINE_PARTS(double, )
DEFINE_PARTS(long double, l)
