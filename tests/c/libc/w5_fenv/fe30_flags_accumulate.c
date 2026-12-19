/* W5-H-FENV: C23 7.6.4.5 fetestexcept — flags raised by feraiseexcept and by
   arithmetic accumulate in the same environment. */
#include <fenv.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feraiseexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vzero = 0.0;
int main(void) {
    volatile double r;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID);
    r = vone / vzero;
    if (fetestexcept(FE_INVALID) == 0) return 1;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 2;
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_INVALID | FE_DIVBYZERO)) return 3;
    return 0;
}
