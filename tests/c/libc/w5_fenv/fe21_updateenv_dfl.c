/* W5-H-FENV: C23 7.6.5.3 feupdateenv with FE_DFL_ENV — installs the default
   environment (round-to-nearest, flags clear) and then re-raises the
   exceptions that were raised before the call. */
#include <fenv.h>
// FEATURES: libc.fenv.feupdateenv libc.fenv.FE_DFL_ENV libc.fenv.feraiseexcept libc.fenv.fetestexcept libc.fenv.fegetround
// MODE: run
// EXIT: 0
volatile double vone = 1.0, veps = 0x1p-53;
int main(void) {
    if (fesetround(FE_UPWARD)) return 1;
    feraiseexcept(FE_INVALID);
    if (feupdateenv(FE_DFL_ENV) != 0) return 2;
    if (fegetround() != FE_TONEAREST) return 3;
    if (fetestexcept(FE_INVALID) == 0) return 4;
    if (fetestexcept(FE_OVERFLOW | FE_DIVBYZERO | FE_UNDERFLOW)) return 5;
    if (vone + veps != 1.0) return 6;   /* nearest: tie rounds to even (1.0) */
    return 0;
}
