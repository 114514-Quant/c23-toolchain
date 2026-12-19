/* W5-H-FENV: C23 7.6.4.6 fesetround — an invalid rounding direction is not
   established: fesetround returns nonzero and the direction is unchanged. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetround libc.fenv.fegetround libc.fenv.FE_TONEAREST
// MODE: run
// EXIT: 0
int main(void) {
    if (fesetround(FE_TONEAREST)) return 1;
    /* 3, 0x2000 and -1 are none of the four FE_* direction constants */
    if (fesetround(3) == 0) return 2;
    if (fegetround() != FE_TONEAREST) return 3;
    if (fesetround(0x2000) == 0) return 4;
    if (fegetround() != FE_TONEAREST) return 5;
    if (fesetround(-1) == 0) return 6;
    if (fegetround() != FE_TONEAREST) return 7;
    return 0;
}
