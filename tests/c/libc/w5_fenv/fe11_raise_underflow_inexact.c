/* W5-H-FENV: C23 7.6.4.4 feraiseexcept raises underflow. Whether it additionally raises
   "inexact" is implementation-defined (7.6.4.4p2), so FE_INEXACT is not checked. */
#include <fenv.h>
// FEATURES: libc.fenv.feraiseexcept libc.fenv.fetestexcept libc.fenv.FE_UNDERFLOW libc.fenv.FE_INEXACT
// ORACLE: gcc
// MODE: run
// EXIT: 0
int main(void) {
    feclearexcept(FE_ALL_EXCEPT);
    if (feraiseexcept(FE_UNDERFLOW) != 0) return 1;
    if (fetestexcept(FE_UNDERFLOW) == 0) return 2;
    return 0;
}
