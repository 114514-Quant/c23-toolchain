/* W5-H-FENV: C23 7.6.3.4 — underflow raises FE_UNDERFLOW together with
   FE_INEXACT. */
#include <fenv.h>
#include <float.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_UNDERFLOW libc.fenv.FE_INEXACT
// MODE: run
// EXIT: 0
volatile double vthree = 3.0;
int main(void) {
    volatile double r;
    feclearexcept(FE_ALL_EXCEPT);
    r = DBL_MIN / vthree;
    if (fetestexcept(FE_UNDERFLOW) == 0) return 1;
    if (fetestexcept(FE_INEXACT) == 0) return 2;
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_UNDERFLOW | FE_INEXACT)) return 3;
    return 0;
}
