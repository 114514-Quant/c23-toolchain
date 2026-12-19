/* ORACLE: glibc 2.34, x86-64 SSE rounding control */
#include <fenv.h>
#include <math.h>
// FEATURES: libc.fenv.fegetround libc.fenv.fesetround libc.fenv.FE_TONEAREST libc.fenv.FE_DOWNWARD libc.fenv.FE_UPWARD libc.fenv.FE_TOWARDZERO
volatile double vthree = 3.0;
int main(void) {
    volatile double vd;
    /* default rounding is to-nearest */
    if (fegetround() != FE_TONEAREST) return 1;

    /* 1/3 rounded at runtime under each mode */
    if (fesetround(FE_DOWNWARD)) return 2;
    if (fegetround() != FE_DOWNWARD) return 3;
    vd = 1.0 / vthree;
    if (vd != 0x1.5555555555555p-2) return 4;
    vd = -1.0 / vthree;
    if (vd != -0x1.5555555555556p-2) return 5;

    if (fesetround(FE_UPWARD)) return 6;
    vd = 1.0 / vthree;
    if (vd != 0x1.5555555555556p-2) return 7;
    vd = -1.0 / vthree;
    if (vd != -0x1.5555555555555p-2) return 8;

    if (fesetround(FE_TOWARDZERO)) return 9;
    vd = 1.0 / vthree;
    if (vd != 0x1.5555555555555p-2) return 10;
    vd = -1.0 / vthree;
    if (vd != -0x1.5555555555555p-2) return 11;

    if (fesetround(FE_TONEAREST)) return 12;
    vd = 1.0 / vthree;
    if (vd != 0x1.5555555555555p-2) return 13;
    vd = -1.0 / vthree;
    if (vd != -0x1.5555555555555p-2) return 14;

    /* invalid round mode: fesetround returns nonzero, mode unchanged */
    if (fesetround(0x3000) == 0) return 15;
    if (fegetround() != FE_TONEAREST) return 16;
    return 0;
}
