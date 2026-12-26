/* W5-H-FENV: C23 7.6.4.4 feraiseexcept — raises each exception flag
   individually.  FE_INVALID, FE_DIVBYZERO and FE_INEXACT are raised alone;
   for FE_OVERFLOW / FE_UNDERFLOW only the flag itself is asserted here
   (their inexact side effect is covered separately). */
#include <fenv.h>
// FEATURES: libc.fenv.feraiseexcept libc.fenv.fetestexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_INVALID libc.fenv.FE_DIVBYZERO libc.fenv.FE_INEXACT libc.fenv.FE_OVERFLOW libc.fenv.FE_UNDERFLOW
// MODE: run
// EXIT: 0
int main(void) {
    feclearexcept(FE_ALL_EXCEPT);
    if (feraiseexcept(FE_INVALID) != 0) return 1;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_INVALID) return 2;

    feclearexcept(FE_ALL_EXCEPT);
    if (feraiseexcept(FE_DIVBYZERO) != 0) return 3;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_DIVBYZERO) return 4;

    feclearexcept(FE_ALL_EXCEPT);
    if (feraiseexcept(FE_INEXACT) != 0) return 5;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_INEXACT) return 6;

    feclearexcept(FE_ALL_EXCEPT);
    if (feraiseexcept(FE_OVERFLOW) != 0) return 7;
    if (fetestexcept(FE_OVERFLOW) == 0) return 8;

    feclearexcept(FE_ALL_EXCEPT);
    if (feraiseexcept(FE_UNDERFLOW) != 0) return 9;
    if (fetestexcept(FE_UNDERFLOW) == 0) return 10;
    return 0;
}
