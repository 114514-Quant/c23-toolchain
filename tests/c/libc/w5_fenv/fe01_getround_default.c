/* W5-H-FENV: C23 7.6.4.5 fegetround / 7.6.4.6 fesetround — default rounding
   direction is round-to-nearest at program startup (C23 7.6.2p4). */
#include <fenv.h>
// FEATURES: libc.fenv.fegetround libc.fenv.FE_TONEAREST
// MODE: run
// EXIT: 0
int main(void) {
    if (fegetround() != FE_TONEAREST) return 1;
    return 0;
}
