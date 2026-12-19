/* W5-H-FENV: C23 7.6.3.5 — inexact is raised by any result that is not
   exact; with all exceptions masked the flags accumulate in the environment
   and fetestexcept reports exactly FE_INEXACT. */
#include <fenv.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_INEXACT
// MODE: run
// EXIT: 0
volatile double vone = 1.0, vthree = 3.0;
int main(void) {
    volatile double r;
    feclearexcept(FE_ALL_EXCEPT);
    r = vone / vthree;
    if (fetestexcept(FE_INEXACT) == 0) return 1;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_INEXACT) return 2;
    return 0;
}
