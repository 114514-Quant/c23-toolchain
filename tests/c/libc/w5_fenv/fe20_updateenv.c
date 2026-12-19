/* W5-H-FENV: C23 7.6.5.3 feupdateenv — saves the currently raised exceptions,
   installs the given environment, then re-raises the saved exceptions: the
   result is the union of the saved environment's flags and the ones raised
   since. */
#include <fenv.h>
// FEATURES: libc.fenv.feupdateenv libc.fenv.fegetenv libc.fenv.feclearexcept libc.fenv.feraiseexcept libc.fenv.fetestexcept
// MODE: run
// EXIT: 0
int main(void) {
    fenv_t env;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID);
    if (fegetenv(&env) != 0) return 1;
    feraiseexcept(FE_DIVBYZERO);
    if (feupdateenv(&env) != 0) return 2;
    if (fetestexcept(FE_INVALID) == 0) return 3;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 4;
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_INVALID | FE_DIVBYZERO)) return 5;
    return 0;
}
