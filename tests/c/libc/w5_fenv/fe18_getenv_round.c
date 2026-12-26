/* W5-H-FENV: C23 7.6.5.1 fesetenv — installing a saved environment restores
   its rounding direction for subsequent arithmetic. */
#include <fenv.h>
// FEATURES: libc.fenv.fegetenv libc.fenv.fesetenv libc.fenv.fesetround libc.fenv.FE_UPWARD
// MODE: run
// EXIT: 0
volatile double vone = 1.0, veps = 0x1p-53;
int main(void) {
    fenv_t env;
    if (fesetround(FE_UPWARD)) return 1;
    if (fegetenv(&env) != 0) return 2;
    if (fesetround(FE_DOWNWARD)) return 3;
    if (vone + veps != 1.0) return 4;    /* downward: tie rounds down */
    if (fesetenv(&env) != 0) return 5;
    if (vone + veps != 0x1.0000000000001p0) return 6;   /* upward again */
    return 0;
}
