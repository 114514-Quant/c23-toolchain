/* W5-H-FENV: C23 7.6.3.4 — 0/0 and sqrt(-1) raise FE_INVALID (not
   FE_DIVBYZERO) and yield a NaN. */
#include <fenv.h>
#include <math.h>
#include <stdio.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_INVALID libc.fenv.FE_DIVBYZERO
// MODE: run
// EXIT: 0
volatile double vzero = 0.0, vminus = -1.0;
int main(void) {
    volatile double r;
    feclearexcept(FE_ALL_EXCEPT);
    r = vzero / vzero;
    if (fetestexcept(FE_INVALID) == 0) return 1;
    if (fetestexcept(FE_DIVBYZERO)) return 2;
    if (!isnan(r)) return 3;
    feclearexcept(FE_ALL_EXCEPT);
    r = sqrt(vminus);
    if (fetestexcept(FE_INVALID) == 0) return 4;
    if (!isnan(r)) return 5;
    return 0;
}
