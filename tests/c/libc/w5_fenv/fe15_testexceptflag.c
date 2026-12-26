/* W5-H-FENV: C23 7.6.4.7 fetestexceptflag — tests the state of the flags
   stored in an fexcept_t object, not the live environment. */
#include <fenv.h>
// FEATURES: libc.fenv.fetestexceptflag libc.fenv.fegetexceptflag libc.fenv.feclearexcept libc.fenv.feraiseexcept libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
int main(void) {
    fexcept_t f;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID);
    if (fegetexceptflag(&f, FE_INVALID | FE_OVERFLOW) != 0) return 1;
    /* the live environment no longer matters for fetestexceptflag */
    feclearexcept(FE_ALL_EXCEPT);
    if (fetestexceptflag(&f, FE_INVALID) == 0) return 2;
    if (fetestexceptflag(&f, FE_OVERFLOW)) return 3;
    if (fetestexceptflag(&f, FE_INVALID | FE_OVERFLOW) == 0) return 4;
    if (fetestexceptflag(&f, FE_DIVBYZERO | FE_UNDERFLOW | FE_INEXACT)) return 5;
    return 0;
}
