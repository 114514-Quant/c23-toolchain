/* W5-H-FENV: C23 7.6.4.10 fegetmode / fesetmode (C23) — fegetmode stores the
   floating-point modes (rounding direction), fesetmode restores them without
   touching the exception flags. */
#include <fenv.h>
// FEATURES: libc.fenv.fegetmode libc.fenv.fesetmode libc.fenv.femode_t libc.fenv.fesetround libc.fenv.fegetround libc.fenv.fetestexcept
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vzero = 0.0;
int main(void) {
    femode_t mode;
    volatile double r;
    if (fesetround(FE_UPWARD)) return 1;
    r = vone / vzero;   /* raise FE_DIVBYZERO (masked) */
    if (fegetmode(&mode) != 0) return 2;
    if (fesetround(FE_TOWARDZERO)) return 3;
    if (fegetround() != FE_TOWARDZERO) return 4;
    if (fesetmode(&mode) != 0) return 5;
    if (fegetround() != FE_UPWARD) return 6;
    /* fesetmode must not disturb the exception flags */
    if (fetestexcept(FE_DIVBYZERO) == 0) return 7;
    return 0;
}
