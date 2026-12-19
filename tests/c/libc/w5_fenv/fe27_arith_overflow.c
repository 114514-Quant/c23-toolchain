/* W5-H-FENV: C23 7.6.3.4 — overflow raises FE_OVERFLOW together with
   FE_INEXACT and yields infinity. */
#include <fenv.h>
#include <float.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_OVERFLOW libc.fenv.FE_INEXACT
// MODE: run
// EXIT: 0
volatile double vtwo = 2.0;
int main(void) {
    volatile double r;
    feclearexcept(FE_ALL_EXCEPT);
    r = DBL_MAX * vtwo;
    if (fetestexcept(FE_OVERFLOW) == 0) return 1;
    if (fetestexcept(FE_INEXACT) == 0) return 2;
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_OVERFLOW | FE_INEXACT)) return 3;
    return 0;
}
