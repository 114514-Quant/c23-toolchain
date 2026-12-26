/* Complex hyperbolic functions and their inverses (C23 7.3.7, 7.3.8). */
#include "complex_internal.h"

#define DEFINE_HYPER(F, L, THRESH) \
CSQRT_CORE(F, L) \
CCOSH_SPEC(F, L) \
CSINH_SPEC(F, L) \
CTANH_SPEC(F, L) \
CATAN_GEN(F, L) \
CATANH_SPEC(F, L) \
CACOSH_SPEC(F, L) \
C_PUB(F, ccosh, L) C_PUB(F, csinh, L) C_PUB(F, ctanh, L) \
C_PUB(F, catanh, L) C_PUB(F, cacosh, L)

DEFINE_HYPER(float, f, 1e18f)
DEFINE_HYPER(double, , 1e150)
DEFINE_HYPER(long double, l, 1e2400L)
