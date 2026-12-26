// FEATURES: libc.wchar.wcstod libc.wchar.wcstof libc.fenv.fesetround
// MODE: run
// wcsto* float conversion shares the strtod core and honors the rounding mode.
#include <fenv.h>
#include <stdint.h>
#include <stdlib.h>
#include <wchar.h>

static uint64_t bits(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    return x.u;
}

static uint32_t bitsf(float f) {
    union { float f; uint32_t u; } x;
    x.f = f;
    return x.u;
}

int main(void) {
    if (fegetround() != FE_TONEAREST) return 1;
    if (bits(wcstod(L"0.1", 0)) != 0x3fb999999999999aULL) return 2;

    if (fesetround(FE_DOWNWARD) != 0) return 3;
    if (bits(wcstod(L"0.1", 0)) != 0x3fb9999999999999ULL) return 4;
    if (bitsf(wcstof(L"0.1", 0)) != 0x3dccccccU) return 5;

    if (fesetround(FE_UPWARD) != 0) return 6;
    if (bits(wcstod(L"0.1", 0)) != 0x3fb999999999999aULL) return 7;
    if (bitsf(wcstof(L"0.1", 0)) != 0x3dcccccdU) return 8;

    if (fesetround(FE_TONEAREST) != 0) return 9;
    if (bits(wcstod(L"0.1", 0)) != 0x3fb999999999999aULL) return 10;
    return 0;
}
