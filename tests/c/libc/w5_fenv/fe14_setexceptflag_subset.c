/* W5-H-FENV: C23 7.6.4.3 fesetexceptflag — only the flags named in excepts
   are restored from the saved state; other current flags are untouched and
   flags named in excepts but clear when saved are restored clear. */
#include <fenv.h>
// FEATURES: libc.fenv.fesetexceptflag libc.fenv.fegetexceptflag libc.fenv.feclearexcept libc.fenv.feraiseexcept libc.fenv.fetestexcept libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
int main(void) {
    fexcept_t f;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID | FE_OVERFLOW);
    if (fegetexceptflag(&f, FE_INVALID | FE_OVERFLOW) != 0) return 1;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INEXACT);
    /* restore only FE_INVALID (was set when saved) */
    if (fesetexceptflag(&f, FE_INVALID) != 0) return 2;
    if (fetestexcept(FE_INVALID) == 0) return 3;
    /* FE_OVERFLOW was in excepts of the save but not of the restore: the
       clear state stays clear */
    if (fetestexcept(FE_OVERFLOW)) return 4;
    /* FE_INEXACT was not named in either call: untouched */
    if (fetestexcept(FE_INEXACT) == 0) return 5;
    return 0;
}
