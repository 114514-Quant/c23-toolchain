/* W5-H-FENV: C23 7.6.4.6 fesetexcept (C23) — sets the given exception flags
   directly in the floating-point environment and returns zero.  Unlike
   feraiseexcept it has no IEC 60559 side effects: exactly the named flags
   are set. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetexcept libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT

// MODE: run
// EXIT: 0
int main(void) {
    feclearexcept(FE_ALL_EXCEPT);
    if (fesetexcept(FE_UNDERFLOW) != 0) return 1;
    if (fetestexcept(FE_UNDERFLOW) == 0) return 2;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_UNDERFLOW) return 3;
    if (fesetexcept(FE_INVALID | FE_DIVBYZERO) != 0) return 4;
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_UNDERFLOW | FE_INVALID | FE_DIVBYZERO)) return 5;
    if (fesetexcept(0) != 0) return 6;
    if (fetestexcept(FE_ALL_EXCEPT) != (FE_UNDERFLOW | FE_INVALID | FE_DIVBYZERO)) return 7;
    return 0;
}
