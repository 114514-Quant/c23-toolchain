/* W5-H-FENV: C23 7.6.3.4 — division by zero raises FE_DIVBYZERO (not
   FE_INVALID) and yields +infinity. */
#include <fenv.h>
#include <stdio.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_DIVBYZERO libc.fenv.FE_INVALID
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vzero = 0.0;
int main(void) {
    volatile double r;
    feclearexcept(FE_ALL_EXCEPT);
    r = vone / vzero;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 1;
    if (fetestexcept(FE_INVALID)) return 2;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_DIVBYZERO) return 3;
    return 0;
}
