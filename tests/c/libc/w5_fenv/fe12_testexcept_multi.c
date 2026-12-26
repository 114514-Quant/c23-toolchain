/* W5-H-FENV: C23 7.6.4.5 fetestexcept — reports exactly the union of the
   raised flags among those queried. */
#include <fenv.h>
#include <stdio.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feraiseexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_INVALID libc.fenv.FE_INEXACT
// MODE: run
// EXIT: 0
int main(void) {
    feclearexcept(FE_ALL_EXCEPT);
    if (fetestexcept(FE_ALL_EXCEPT) != 0) return 1;
    feraiseexcept(FE_INVALID | FE_INEXACT);
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_INVALID | FE_INEXACT)) return 2;
    if (fetestexcept(FE_INVALID) != FE_INVALID) return 3;
    if (fetestexcept(FE_INEXACT) != FE_INEXACT) return 4;
    if (fetestexcept(FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW) != 0) return 5;
    /* querying a subset still reports only the raised members of it */
    if (fetestexcept(FE_INVALID | FE_DIVBYZERO) != FE_INVALID) return 6;
    feclearexcept(FE_ALL_EXCEPT);
    if (fetestexcept(FE_ALL_EXCEPT) != 0) return 7;
    return 0;
}
