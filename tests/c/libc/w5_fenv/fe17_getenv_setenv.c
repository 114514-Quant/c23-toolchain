/* W5-H-FENV: C23 7.6.5.1 fegetenv / fesetenv — the full environment (flags
   and rounding direction) is saved and restored; FE_DFL_ENV installs the
   default environment (all flags clear, round-to-nearest). */
#include <fenv.h>
// FEATURES: libc.fenv.fegetenv libc.fenv.fesetenv libc.fenv.FE_DFL_ENV libc.fenv.fenv_t libc.fenv.fegetround libc.fenv.fetestexcept libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vthree = 3.0, veps = 0x1p-53;
int main(void) {
    fenv_t env;
    if (fesetround(FE_DOWNWARD)) return 1;
    feraiseexcept(FE_INVALID | FE_INEXACT);
    if (fegetenv(&env) != 0) return 2;
    if (fesetenv(FE_DFL_ENV) != 0) return 3;
    if (fegetround() != FE_TONEAREST) return 4;
    if (fetestexcept(FE_ALL_EXCEPT)) return 5;
    if (fesetenv(&env) != 0) return 6;
    if (fegetround() != FE_DOWNWARD) return 7;
    if (fetestexcept(FE_INVALID | FE_INEXACT) != (FE_INVALID | FE_INEXACT)) return 8;
    if (vone + veps != 1.0) return 9;   /* still rounding downward */
    return 0;
}
