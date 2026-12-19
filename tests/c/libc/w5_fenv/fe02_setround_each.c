/* W5-H-FENV: C23 7.6.4.6 fesetround establishes each of the four rounding
   directions and fegetround reports exactly the constant that was set. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetround libc.fenv.fegetround libc.fenv.FE_TONEAREST libc.fenv.FE_DOWNWARD libc.fenv.FE_UPWARD libc.fenv.FE_TOWARDZERO
// MODE: run
// EXIT: 0
int main(void) {
    if (fesetround(FE_DOWNWARD)) return 1;
    if (fegetround() != FE_DOWNWARD) return 2;
    if (fesetround(FE_UPWARD)) return 3;
    if (fegetround() != FE_UPWARD) return 4;
    if (fesetround(FE_TOWARDZERO)) return 5;
    if (fegetround() != FE_TOWARDZERO) return 6;
    if (fesetround(FE_TONEAREST)) return 7;
    if (fegetround() != FE_TONEAREST) return 8;
    return 0;
}
