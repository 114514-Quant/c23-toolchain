/* W5-H-FENV: C23 7.6.3.4 — float (binary32) arithmetic raises the same
   exception flags through the same environment. */
#include <fenv.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_INEXACT libc.fenv.FE_DIVBYZERO
// MODE: run
// EXIT: 0
volatile float vf1 = 1.0f, vf3 = 3.0f, vf0 = 0.0f;
int main(void) {
    volatile float r;
    feclearexcept(FE_ALL_EXCEPT);
    r = vf1 / vf3;
    if (fetestexcept(FE_INEXACT) == 0) return 1;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_INEXACT) return 2;
    feclearexcept(FE_ALL_EXCEPT);
    r = 1.0f / vf0;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 3;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_DIVBYZERO) return 4;
    return 0;
}
