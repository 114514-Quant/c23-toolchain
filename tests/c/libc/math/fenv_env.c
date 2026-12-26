/* ORACLE: glibc 2.34 fenv environment */
#include <fenv.h>
#include <math.h>
// FEATURES: libc.fenv.fegetenv libc.fenv.fesetenv libc.fenv.feholdexcept libc.fenv.feupdateenv libc.fenv.fegetmode libc.fenv.fesetmode libc.fenv.FE_DFL_ENV libc.fenv.fenv_t libc.fenv.femode_t libc.fenv.FE_DFL_MODE
// EXIT: 0
volatile double vd; volatile double v1 = 1.0, v0 = 0.0, v3 = 3.0;
int main(void) {
    /* fegetenv/fesetenv round-trip */
    {
        fenv_t env;
        vd = v1 / v0;
        if (fegetenv(&env)) return 1;
        feclearexcept(FE_ALL_EXCEPT);
        if (fetestexcept(FE_DIVBYZERO)) return 2;
        if (fesetenv(&env)) return 3;
        if (fetestexcept(FE_DIVBYZERO) == 0) return 4;
    }

    /* feholdexcept: non-stop mode, flags cleared */
    {
        fenv_t env;
        feclearexcept(FE_ALL_EXCEPT);
        if (feholdexcept(&env)) return 5;
        if (fetestexcept(FE_ALL_EXCEPT)) return 6;
        vd = v0 / v0;   /* must not trap; flag set in new env */
        if (fetestexcept(FE_INVALID) == 0) return 7;
        fesetenv(&env);
        if (fetestexcept(FE_INVALID)) return 8;
    }

    /* feupdateenv: restores env and re-raises current flags */
    {
        fenv_t env;
        feclearexcept(FE_ALL_EXCEPT);
        if (fegetenv(&env)) return 9;
        feclearexcept(FE_ALL_EXCEPT);
        vd = v1 / v3;   /* inexact */
        if (feupdateenv(&env)) return 10;
        if (fetestexcept(FE_INEXACT) == 0) return 11;
    }

    /* FE_DFL_ENV restores default state */
    {
        vd = v1 / v0;
        fesetenv(FE_DFL_ENV);
        if (fetestexcept(FE_ALL_EXCEPT)) return 12;
        if (fegetround() != FE_TONEAREST) return 13;
    }

    /* fegetmode/fesetmode (C23): rounding mode only, flags untouched */
    {
        fenv_t saved;
        femode_t mode;
        feclearexcept(FE_ALL_EXCEPT);
        vd = v1 / v0;
        if (fegetmode(&mode)) return 14;
        fesetround(FE_UPWARD);
        if (fesetmode(&mode)) return 15;
        if (fegetround() != FE_TONEAREST) return 16;
        if (fetestexcept(FE_DIVBYZERO) == 0) return 17;   /* flags preserved */
        (void)saved;
    }

    /* FE_DFL_MODE restores default rounding */
    {
        fesetround(FE_DOWNWARD);
        if (fesetmode(FE_DFL_MODE)) return 18;
        if (fegetround() != FE_TONEAREST) return 19;
    }
    return 0;
}
