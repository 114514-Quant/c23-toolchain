/* ORACLE: glibc 2.34 fenv C23 additions */
#include <fenv.h>
// FEATURES: libc.fenv.feraiseexcept libc.fenv.feclearexcept libc.fenv.fegetexceptflag libc.fenv.fesetexceptflag libc.fenv.fesetexcept libc.fenv.fetestexceptflag libc.fenv.fetestexcept libc.fenv.fexcept_t
// EXIT: 0
int main(void) {
    /* feraiseexcept + fetestexcept */
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID | FE_DIVBYZERO);
    if (fetestexcept(FE_INVALID) == 0) return 1;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 2;
    if (fetestexcept(FE_OVERFLOW)) return 3;

    /* fexcept_t save/restore */
    {
        fexcept_t flagp;
        if (fegetexceptflag(&flagp, FE_INVALID | FE_DIVBYZERO)) return 4;
        feclearexcept(FE_ALL_EXCEPT);
        if (fetestexcept(FE_INVALID)) return 5;
        if (fesetexceptflag(&flagp, FE_INVALID | FE_DIVBYZERO)) return 6;
        if (fetestexcept(FE_INVALID) == 0) return 7;
        if (fetestexcept(FE_DIVBYZERO) == 0) return 8;
        if (fetestexcept(FE_OVERFLOW)) return 9;
    }

    /* fesetexcept (C23): set flags directly */
    feclearexcept(FE_ALL_EXCEPT);
    if (fesetexcept(FE_OVERFLOW)) return 10;
    if (fetestexcept(FE_OVERFLOW) == 0) return 11;
    if (fetestexcept(FE_INVALID)) return 12;

    /* fetestexceptflag (C23): test flags stored in an fexcept_t object */
    {
        fexcept_t flagp;
        feclearexcept(FE_ALL_EXCEPT);
        feraiseexcept(FE_INEXACT);
        if (fegetexceptflag(&flagp, FE_INEXACT | FE_OVERFLOW)) return 13;
        if (fetestexceptflag(&flagp, FE_INEXACT) == 0) return 14;
        if (fetestexceptflag(&flagp, FE_OVERFLOW)) return 15;
    }

    feclearexcept(FE_ALL_EXCEPT);
    if (fetestexcept(FE_ALL_EXCEPT)) return 16;
    return 0;
}
