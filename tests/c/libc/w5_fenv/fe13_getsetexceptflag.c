/* W5-H-FENV: C23 7.6.4.3 fegetexceptflag / fesetexceptflag — save the state
   of a set of flags, clear everything, and restore exactly the saved state. */
#include <fenv.h>
// FEATURES: libc.fenv.fegetexceptflag libc.fenv.fesetexceptflag libc.fenv.feclearexcept libc.fenv.fetestexcept libc.fenv.fexcept_t libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
int main(void) {
    fexcept_t f;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID | FE_OVERFLOW);
    if (fegetexceptflag(&f, FE_INVALID | FE_OVERFLOW) != 0) return 1;
    feclearexcept(FE_ALL_EXCEPT);
    if (fetestexcept(FE_ALL_EXCEPT)) return 2;
    if (fesetexceptflag(&f, FE_INVALID | FE_OVERFLOW) != 0) return 3;
    if (fetestexcept(FE_INVALID) == 0) return 4;
    if (fetestexcept(FE_OVERFLOW) == 0) return 5;
    if (fetestexcept(FE_DIVBYZERO | FE_UNDERFLOW | FE_INEXACT)) return 6;
    return 0;
}
