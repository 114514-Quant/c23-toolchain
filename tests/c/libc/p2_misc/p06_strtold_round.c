// FEATURES: libc.stdlib.strtold libc.fenv.fesetround
// MODE: run
// strtold honors the current rounding mode (C23 7.22.1.3).  The mantissa and
// exponent fields of the x87 80-bit long double are checked directly.
#include <fenv.h>
#include <stdlib.h>
#include <stdint.h>

static void ld_bits(long double ld, uint64_t *m, uint16_t *se) {
    union {
        long double ld;
        struct { uint64_t m; uint16_t se; uint16_t pad[3]; } x;
    } u;
    u.ld = ld;
    *m = u.x.m;
    *se = u.x.se;
}

int main(void) {
    uint64_t m;
    uint16_t se;

    if (fegetround() != FE_TONEAREST) return 1;
    ld_bits(strtold("0.1", 0), &m, &se);
    if (m != 0xcccccccccccccccdULL || se != 0x3ffb) return 2;

    if (fesetround(FE_DOWNWARD) != 0) return 3;
    ld_bits(strtold("0.1", 0), &m, &se);
    if (m != 0xccccccccccccccccULL || se != 0x3ffb) return 4;
    /* tie between 0x1.FFFFFFFFFFFFFFFFp0L and 2.0L: round to even -> 2.0L */
    ld_bits(strtold("0x1.ffffffffffffffff8p0", 0), &m, &se);
    if (m != 0xffffffffffffffffULL || se != 0x3fff) return 5;

    if (fesetround(FE_UPWARD) != 0) return 6;
    ld_bits(strtold("0.1", 0), &m, &se);
    if (m != 0xcccccccccccccccdULL || se != 0x3ffb) return 7;
    ld_bits(strtold("0x1.ffffffffffffffff8p0", 0), &m, &se);
    if (m != 0x8000000000000000ULL || se != 0x4000) return 8;

    if (fesetround(FE_TOWARDZERO) != 0) return 9;
    ld_bits(strtold("0.1", 0), &m, &se);
    if (m != 0xccccccccccccccccULL || se != 0x3ffb) return 10;

    if (fesetround(FE_TONEAREST) != 0) return 11;
    /* exact values are mode-independent */
    ld_bits(strtold("1.5", 0), &m, &se);
    if (m != 0xc000000000000000ULL || se != 0x3fff) return 12;
    return 0;
}
