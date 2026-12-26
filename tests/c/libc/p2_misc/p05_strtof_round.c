// FEATURES: libc.stdlib.strtof libc.fenv.fesetround
// MODE: run
// EXIT: 0
// strtof honors the current rounding mode (C23 7.22.1.3).
#include <fenv.h>
#include <stdlib.h>
#include <stdint.h>

static uint32_t bits(float f) {
    union { float f; uint32_t u; } x;
    x.f = f;
    return x.u;
}

int main(void) {
    if (fegetround() != FE_TONEAREST) return 1;
    if (bits(strtof("0.1", 0)) != 0x3dcccccdU) return 2;
    /* exact tie between 0x1.fffffep0 and 2.0f: round to even -> 2.0f */
    if (bits(strtof("0x1.ffffffp0", 0)) != 0x40000000U) return 3;
    /* 1 + 2^-25 is a quarter ulp above 1.0f: nearest keeps 1.0f */
    if (bits(strtof("0x1.0000008p0", 0)) != 0x3f800000U) return 4;

    if (fesetround(FE_DOWNWARD) != 0) return 5;
    if (bits(strtof("0.1", 0)) != 0x3dccccccU) return 6;
    if (bits(strtof("0x1.ffffffp0", 0)) != 0x3fffffffU) return 7;
    if (bits(strtof("0x1.0000008p0", 0)) != 0x3f800000U) return 8;

    /* downward rounds -0.1 away from zero */
    if (bits(strtof("-0.1", 0)) != 0xbdcccccdU) return 9;

    if (fesetround(FE_UPWARD) != 0) return 10;
    if (bits(strtof("0.1", 0)) != 0x3dcccccdU) return 11;
    if (bits(strtof("0x1.ffffffp0", 0)) != 0x3f800000U + 0x800000U) return 12;
    if (bits(strtof("0x1.0000008p0", 0)) != 0x3f800001U) return 13;

    if (fesetround(FE_TOWARDZERO) != 0) return 14;
    if (bits(strtof("0.1", 0)) != 0x3dccccccU) return 15;
    if (bits(strtof("-0.1", 0)) != 0xbdccccccU) return 16;

    if (fesetround(FE_TONEAREST) != 0) return 17;
    if (bits(strtof("0.1", 0)) != 0x3dcccccdU) return 18;
    return 0;
}
