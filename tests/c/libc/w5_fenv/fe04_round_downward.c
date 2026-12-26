/* W5-H-FENV: C23 7.6.4.6 — arithmetic under FE_DOWNWARD rounds toward
   -infinity.  1+2^-53 is a tie between 1 and 1+2^-52; downward picks 1.
   (-1)-2^-53 is a tie between -1 and -(1+2^-52); downward picks the one
   larger in magnitude.  1/3 truncates.  Volatile forces runtime evaluation
   so the SSE rounding mode actually applies. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetround libc.fenv.FE_DOWNWARD libc.fenv.fegetround
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vthree = 3.0, veps = 0x1p-53;
int main(void) {
    if (fesetround(FE_DOWNWARD)) return 1;
    if (fegetround() != FE_DOWNWARD) return 2;
    if (vone + veps != 1.0) return 3;                    /* tie -> down */
    if (-vone - veps != -0x1.0000000000001p0) return 4;  /* tie -> away */
    if (vone / vthree != 0x1.5555555555555p-2) return 5; /* truncated */
    if (-vone / vthree != -0x1.5555555555556p-2) return 6;
    return 0;
}
