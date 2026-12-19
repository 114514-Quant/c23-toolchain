// FEATURES: libc.stdlib.strtod libc.fenv.fesetround libc.fenv.fegetround
// MODE: run
// EXIT: 0
// strtod honors the current rounding mode (C23 7.22.1.3 + IEEE 754): the
// decimal and hex forms round the same way fesetround selects.
#include <fenv.h>
#include <stdlib.h>
#include <stdint.h>

static uint64_t bits(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    return x.u;
}

int main(void) {
    if (fegetround() != FE_TONEAREST) return 1;
    if (bits(strtod("0.1", 0)) != 0x3fb999999999999aULL) return 2;
    if (bits(strtod("0x1.fffffffffffff8p0", 0)) != 0x4000000000000000ULL) return 3;

    if (fesetround(FE_DOWNWARD) != 0) return 4;
    if (bits(strtod("0.1", 0)) != 0x3fb9999999999999ULL) return 5;
    if (bits(strtod("0x1.fffffffffffff8p0", 0)) != 0x3fffffffffffffffULL) return 6;
    if (bits(strtod("0x0.00000000000018p-1022", 0)) != 1) return 7;
    if (bits(strtod("0x0.0000000000001p-1022", 0)) != 1) return 8;

    if (fesetround(FE_UPWARD) != 0) return 9;
    if (bits(strtod("0.1", 0)) != 0x3fb999999999999aULL) return 10;
    if (bits(strtod("0x1.fffffffffffff8p0", 0)) != 0x4000000000000000ULL) return 11;
    if (bits(strtod("0x0.00000000000018p-1022", 0)) != 2) return 12;

    if (fesetround(FE_TOWARDZERO) != 0) return 13;
    if (bits(strtod("0.1", 0)) != 0x3fb9999999999999ULL) return 14;
    if (bits(strtod("-0.1", 0)) != 0xbfb9999999999999ULL) return 15;
    if (bits(strtod("0x1.fffffffffffff8p0", 0)) != 0x3fffffffffffffffULL) return 16;

    if (fesetround(FE_TONEAREST) != 0) return 17;
    if (bits(strtod("0.1", 0)) != 0x3fb999999999999aULL) return 18;
    /* exact values are mode-independent */
    if (bits(strtod("0x1.8p0", 0)) != 0x3ff8000000000000ULL) return 19;
    if (bits(strtod("1.5", 0)) != 0x3ff8000000000000ULL) return 20;
    return 0;
}
