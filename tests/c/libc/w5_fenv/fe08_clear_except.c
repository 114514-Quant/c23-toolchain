/* W5-H-FENV: C23 7.6.4.2 feclearexcept — clears the selected exception
   flags one at a time and returns zero; other flags are untouched. */
#include <fenv.h>
// FEATURES: libc.fenv.feclearexcept libc.fenv.feraiseexcept libc.fenv.fetestexcept libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
int main(void) {
    if (feclearexcept(FE_ALL_EXCEPT) != 0) return 1;
    if (feraiseexcept(FE_ALL_EXCEPT) != 0) return 2;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_ALL_EXCEPT) return 3;

    if (feclearexcept(FE_INVALID) != 0) return 4;
    if (fetestexcept(FE_INVALID)) return 5;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 6;

    if (feclearexcept(FE_OVERFLOW | FE_UNDERFLOW) != 0) return 7;
    if (fetestexcept(FE_OVERFLOW) || fetestexcept(FE_UNDERFLOW)) return 8;
    if (fetestexcept(FE_DIVBYZERO | FE_INEXACT) != (FE_DIVBYZERO | FE_INEXACT)) return 9;

    if (feclearexcept(FE_ALL_EXCEPT) != 0) return 10;
    if (fetestexcept(FE_ALL_EXCEPT)) return 11;
    return 0;
}
