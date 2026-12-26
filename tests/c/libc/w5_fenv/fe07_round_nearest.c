/* W5-H-FENV: C23 7.6.4.6 — arithmetic under FE_TONEAREST: 1+2^-53 is a tie
   between 1 and 1+2^-52 and resolves to the even mantissa (1.0); 1+3*2^-53
   (1.5 ulp, also a tie) resolves to 1+2^-51, the even neighbour. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetround libc.fenv.FE_TONEAREST
// MODE: run
// EXIT: 0
volatile double vone = 1.0, veps = 0x1p-53, v3eps = 3.0 * 0x1p-53;
int main(void) {
    if (vone + veps != 1.0) return 1;                    /* tie -> even (1.0) */
    if (vone + v3eps != 0x1.0000000000002p0) return 2;   /* tie -> even (2 ulp) */
    return 0;
}
