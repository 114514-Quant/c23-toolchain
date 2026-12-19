/* W5-H-FENV: C23 7.6.5p3 — the exception and rounding macros are distinct
   constant expressions; printed values follow the x86-64 encoding shared by
   this libc and glibc. */
#include <fenv.h>
#include <stdio.h>
// FEATURES: libc.fenv.FE_INVALID libc.fenv.FE_DIVBYZERO libc.fenv.FE_OVERFLOW libc.fenv.FE_UNDERFLOW libc.fenv.FE_INEXACT libc.fenv.FE_TONEAREST libc.fenv.FE_DOWNWARD libc.fenv.FE_UPWARD libc.fenv.FE_TOWARDZERO
// ORACLE: gcc
// MODE: run
// EXIT: 0
int main(void) {
    printf("%d %d %d %d %d\n", FE_INVALID, FE_DIVBYZERO, FE_OVERFLOW, FE_UNDERFLOW, FE_INEXACT);
    printf("%d %d %d %d\n", FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO);
    return 0;
}
