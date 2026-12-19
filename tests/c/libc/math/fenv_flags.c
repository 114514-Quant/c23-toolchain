/* ORACLE: glibc 2.34, x86-64 SSE exception flags.
   All arithmetic uses volatile operands so operations execute at runtime
   (constant expressions are folded without raising flags). */
#include <fenv.h>
#include <math.h>
#include <float.h>
// FEATURES: libc.fenv.FE_DIVBYZERO libc.fenv.FE_INEXACT libc.fenv.FE_INVALID libc.fenv.FE_OVERFLOW libc.fenv.FE_UNDERFLOW libc.fenv.FE_ALL_EXCEPT
volatile double v1 = 1.0, v0 = 0.0, vminf = -1.0, vtwo = 2.0, vthree = 3.0;
volatile float vf1 = 1.0f, vf0 = 0.0f;
volatile long double vl1 = 1.0L;
int main(void) {
    volatile double vd;
    feclearexcept(FE_ALL_EXCEPT);
    vd = v1 / v0;
    if (fetestexcept(FE_DIVBYZERO) == 0) return 1;
    if (fetestexcept(FE_INVALID)) return 2;

    feclearexcept(FE_ALL_EXCEPT);
    vd = v0 / v0;
    if (fetestexcept(FE_INVALID) == 0) return 3;
    if (fetestexcept(FE_DIVBYZERO)) return 4;

    feclearexcept(FE_ALL_EXCEPT);
    vd = v1 * (1.0 / v0 * 0.0);   /* inf * 0 */
    if (fetestexcept(FE_INVALID) == 0) return 5;

    feclearexcept(FE_ALL_EXCEPT);
    vd = DBL_MAX * vtwo;
    if (fetestexcept(FE_OVERFLOW) == 0) return 6;
    if (fetestexcept(FE_INEXACT) == 0) return 7;

    feclearexcept(FE_ALL_EXCEPT);
    vd = DBL_MIN / vthree;
    if (fetestexcept(FE_UNDERFLOW) == 0) return 8;
    if (fetestexcept(FE_INEXACT) == 0) return 9;

    feclearexcept(FE_ALL_EXCEPT);
    vd = v1 / vthree;
    if (fetestexcept(FE_INEXACT) == 0) return 10;
    if (fetestexcept(FE_ALL_EXCEPT) != FE_INEXACT) return 11;

    feclearexcept(FE_ALL_EXCEPT);
    vd = sqrt(vminf);
    if (fetestexcept(FE_INVALID) == 0) return 12;

    /* float and long double raise the same flags */
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float vfr = vf1 / vf0; (void)vfr; }
    if (fetestexcept(FE_DIVBYZERO) == 0) return 13;

    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double vlr = sqrtl(vl1 * vminf); (void)vlr; }
    if (fetestexcept(FE_INVALID) == 0) return 14;

    return 0;
}
