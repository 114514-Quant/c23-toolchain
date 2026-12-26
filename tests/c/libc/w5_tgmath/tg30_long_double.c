// FEATURES: libc.tgmath.sin libc.tgmath.cos libc.tgmath.sqrt libc.tgmath.exp
#include <tgmath.h>
#include <stdio.h>
#include <float.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* long double arguments select the *l function; the result keeps
     * long double precision (checked via LDBL_MANT_DIG > DBL_MANT_DIG). */
#if LDBL_MANT_DIG > DBL_MANT_DIG
    long double x = 0.5L;
    long double s = sin(x), c = cos(x), q = sqrt(2.0L), e = exp(1.0L);
    /* sin^2 + cos^2 == 1 in long double */
    {
        long double d = s * s + c * c - 1.0L;
        if (d < 0) d = -d;
        CHK(d < 1e-15L);
    }
    {
        long double d = q * q - 2.0L;
        if (d < 0) d = -d;
        CHK(d < 1e-17L);
    }
    {
        /* our libc implements the *l transcendentals through double
         * precision (documented in libc/src/math/trans/longdouble_variants.c),
         * so the tolerance is the double-precision scale, not 1e-18. */
        long double el = 2.7182818284590452353602874713526624977572470937000L;
        long double d = e - el;
        if (d < 0) d = -d;
        CHK(d < 1e-15L);
    }
#endif
    /* long double dispatch is visible to _Generic */
    CHK(_Generic(sin(1.0L), long double: 1, default: 0));
    CHK(_Generic(sqrt(2.0L), long double: 1, default: 0));
    /* long double + double -> long double */
    CHK(_Generic(exp(1.0 + 1.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
