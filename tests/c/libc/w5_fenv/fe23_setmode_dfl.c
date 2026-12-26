/* W5-H-FENV: C23 7.6.4.10 fesetmode with FE_DFL_MODE — restores the default
   rounding direction (round-to-nearest). */
#include <fenv.h>
// FEATURES: libc.fenv.fesetmode libc.fenv.FE_DFL_MODE libc.fenv.fegetround
// MODE: run
// EXIT: 0
int main(void) {
    if (fesetround(FE_DOWNWARD)) return 1;
    if (fesetmode(FE_DFL_MODE) != 0) return 2;
    if (fegetround() != FE_TONEAREST) return 3;
    return 0;
}
