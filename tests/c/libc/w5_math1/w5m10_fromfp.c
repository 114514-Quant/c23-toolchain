/* C23 7.12.9.5-8 fromfp family (out-of-range and NaN results are unspecified and not checked) */
// FEATURES: libc.math.fromfp libc.math.fromfpf libc.math.fromfpl libc.math.ufromfp libc.math.ufromfpf libc.math.ufromfpl libc.math.fromfpx libc.math.fromfpxf libc.math.fromfpxl libc.math.ufromfpx libc.math.ufromfpxf libc.math.ufromfpxl libc.fenv.FE_INEXACT libc.fenv.FE_INVALID
#include <fenv.h>
#include <math.h>
// EXIT: 0
int main(void) {
    if (fromfp(2.5, FP_INT_UPWARD, 8) != 3) return 1;
    if (fromfp(2.5, FP_INT_DOWNWARD, 8) != 2) return 2;
    if (fromfp(2.5, FP_INT_TOWARDZERO, 8) != 2) return 3;
    if (fromfp(2.5, FP_INT_TONEAREST, 8) != 2) return 4;
    if (fromfp(3.5, FP_INT_TONEAREST, 8) != 4) return 5;
    if (fromfp(-2.5, FP_INT_TONEAREST, 8) != -2) return 6;
    if (fromfp(2.5, FP_INT_TONEARESTFROMZERO, 8) != 3) return 7;
    if (fromfp(-2.5, FP_INT_TONEARESTFROMZERO, 8) != -3) return 8;
    if (fromfp(-2.5, FP_INT_UPWARD, 8) != -2) return 9;
    /* ufromfp discards the sign: -0.5 downward is -1, not representable unsigned */
    if (ufromfp(-0.5, FP_INT_DOWNWARD, 8) != 0) return 10;
    if (fromfp(-0.5, FP_INT_DOWNWARD, 8) != -1) return 11;
    if (ufromfp(2.5, FP_INT_UPWARD, 8) != 3) return 12;
    /* out of range and NaN: domain error, the returned value is unspecified (C23 7.12.9.10) — not checked */
    if (fromfpf(2.5f, FP_INT_UPWARD, 8) != 3) return 17;
    if (fromfpl(2.5L, FP_INT_UPWARD, 8) != 3) return 18;
    /* fpx variants raise FE_INEXACT only when x was not an integer */
    feclearexcept(FE_ALL_EXCEPT);
    if (fromfpx(2.5, FP_INT_UPWARD, 8) != 3) return 19;
    if (fetestexcept(FE_INEXACT) == 0) return 20;
    feclearexcept(FE_ALL_EXCEPT);
    if (fromfpx(2.0, FP_INT_UPWARD, 8) != 2) return 21;
    if (fetestexcept(FE_INEXACT) != 0) return 22;
    /* fpx raise FE_INVALID when not representable */
    feclearexcept(FE_ALL_EXCEPT);
    (void)fromfpx(300.0, FP_INT_UPWARD, 8);   /* value unspecified; only the exception is checked */
    if (fetestexcept(FE_INVALID) == 0) return 24;
    return 0;
}
