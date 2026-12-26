/* W5-H-FENV: C23 7.6.5.2 feholdexcept — saves the environment, clears all
   exception flags and installs non-stop mode; the saved environment can be
   reinstated with fesetenv. */
#include <fenv.h>
// FEATURES: libc.fenv.feholdexcept libc.fenv.fesetenv libc.fenv.fetestexcept libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vzero = 0.0;
int main(void) {
    fenv_t env;
    volatile double r;
    feraiseexcept(FE_INVALID);
    if (feholdexcept(&env) != 0) return 1;
    if (fetestexcept(FE_ALL_EXCEPT)) return 2;      /* flags cleared */
    r = vone / vzero;                               /* non-stop: no trap */
    if (fetestexcept(FE_DIVBYZERO) == 0) return 3;  /* flag set in new env */
    if (fesetenv(&env) != 0) return 4;
    if (fetestexcept(FE_INVALID) == 0) return 5;    /* saved flags restored */
    if (fetestexcept(FE_DIVBYZERO)) return 6;       /* post-hold flags gone */
    return 0;
}
