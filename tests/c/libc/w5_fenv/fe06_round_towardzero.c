/* W5-H-FENV: C23 7.6.4.6 — arithmetic under FE_TOWARDZERO truncates:
   1+2^-53 (tie) rounds to 1, -(1+2^-53) rounds to -1, and 1/3 truncates in
   both signs. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetround libc.fenv.FE_TOWARDZERO libc.fenv.fegetround
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vthree = 3.0, veps = 0x1p-53;
int main(void) {
    if (fesetround(FE_TOWARDZERO)) return 1;
    if (fegetround() != FE_TOWARDZERO) return 2;
    if (vone + veps != 1.0) return 3;                    /* tie -> to zero */
    if (-(vone + veps) != -1.0) return 4;
    if (vone / vthree != 0x1.5555555555555p-2) return 5;
    if (-(vone / vthree) != -0x1.5555555555555p-2) return 6;
    return 0;
}
