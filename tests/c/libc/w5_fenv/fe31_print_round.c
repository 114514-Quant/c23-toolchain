/* W5-H-FENV: C23 7.6.4.5/7.6.4.6 — fegetround reports the FE_* constant
   chosen by fesetround; printed as an integer (x86-64 encoding). */
#include <fenv.h>
#include <stdio.h>
// FEATURES: libc.fenv.fegetround libc.fenv.fesetround libc.fenv.FE_UPWARD
// MODE: run
// EXIT: 0
int main(void) {
    if (fesetround(FE_UPWARD)) return 1;
    printf("%d\n", fegetround());
    return 0;
}
