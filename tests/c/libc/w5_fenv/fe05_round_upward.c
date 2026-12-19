/* W5-H-FENV: C23 7.6.4.6 — arithmetic under FE_UPWARD rounds toward
   +infinity: 1+2^-53 (tie) rounds up to 1+2^-52, (-1)-2^-53 (tie) rounds up
   to -1, and 1/3 rounds up one ulp. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetround libc.fenv.FE_UPWARD libc.fenv.fegetround
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vthree = 3.0, veps = 0x1p-53;
int main(void) {
    if (fesetround(FE_UPWARD)) return 1;
    if (fegetround() != FE_UPWARD) return 2;
    if (vone + veps != 0x1.0000000000001p0) return 3;  /* tie -> up */
    if (-vone - veps != -1.0) return 4;                /* tie -> up */
    if (vone / vthree != 0x1.5555555555556p-2) return 5;
    if (-vone / vthree != -0x1.5555555555555p-2) return 6;
    return 0;
}
