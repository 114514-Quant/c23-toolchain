/* Complex circular functions and their inverses (C23 7.3.5, 7.3.6). */
#include "complex_internal.h"

#define DEFINE_TRIG(F, L, THRESH) \
CSIN_SPEC(F, L) \
CCOS_SPEC(F, L) \
CTAN_SPEC(F, L) \
CATAN_GEN(F, L) \
CATAN_SPEC(F, L) \
CASINH_GEN(F, L, THRESH) \
CASINH_SPEC(F, L, THRESH) \
CASIN_SPECIALS(F, L, THRESH) \
C_PUB(F, csin, L) C_PUB(F, ccos, L) C_PUB(F, ctan, L) \
C_PUB(F, catan, L) C_PUB(F, casinh, L) C_PUB(F, casin, L) \
F _Complex cacos##L(F _Complex z) \
{ \
  F x, y, u, v; \
  C_PARTS(z, x, y, F); \
  if (isinf(x) && isnan(y)) \
    return __builtin_complex(C_NAN(F), -C_INF(F)); \
  { \
    F _Complex w = casin_spec_##L(x, y); \
    C_PARTS(w, u, v, F); \
    return __builtin_complex((F)C_PI2(F) - u, -v); \
  } \
}

DEFINE_TRIG(float, f, 1e18f)
DEFINE_TRIG(double, , 1e150)
DEFINE_TRIG(long double, l, 1e2400L)
