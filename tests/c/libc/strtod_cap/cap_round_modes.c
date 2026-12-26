/* Rounding modes with long inputs: "1." + 5000*'0' + "1" is just above
 * 1.0, so every directed mode must round it like any value in (1.0,
 * 1.0 + 1ulp) — upward away from zero, the others toward 1.0 (ELEC-789,
 * consistent with the ELEC-776 rounding-mode support). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold libc.fenv.fesetround libc.fenv.fegetround
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <fenv.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static char sbuf[5100];

static void mkpos(void) {
    size_t n = 0;
    sbuf[n++] = '1'; sbuf[n++] = '.';
    memset(sbuf + n, '0', 5000); n += 5000;
    sbuf[n++] = '1'; sbuf[n] = 0;
}

static uint64_t d64(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }
static uint32_t f32(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static void ld80(long double ld, uint64_t *sig, uint16_t *se) {
    struct { uint64_t sig; uint16_t se; uint16_t pad[3]; } x;
    memset(&x, 0, sizeof x);
    memcpy(&x, &ld, sizeof x);
    *sig = x.sig; *se = x.se;
}

int main(void) {
    double d; float f; long double ld;
    uint64_t sig; uint16_t se;

    if (fegetround() != FE_TONEAREST) return 1;
    mkpos();
    if (d64(strtod(sbuf, 0)) != 0x3ff0000000000000ULL) return 2; /* 1.0 */

    if (fesetround(FE_UPWARD) != 0) return 3;
    mkpos();
    if (d64(strtod(sbuf, 0)) != 0x3ff0000000000001ULL) return 4; /* nextafter(1.0,2.0) */
    if (f32(strtof(sbuf, 0)) != 0x3f800001U) return 5;
    ld = strtold(sbuf, 0);
    ld80(ld, &sig, &se);
    if (sig != 0x8000000000000001ULL || se != 0x3fff) return 6;

    if (fesetround(FE_DOWNWARD) != 0) return 7;
    mkpos();
    if (d64(strtod(sbuf, 0)) != 0x3ff0000000000000ULL) return 8; /* 1.0 */
    if (f32(strtof(sbuf, 0)) != 0x3f800000U) return 9;
    ld = strtold(sbuf, 0);
    ld80(ld, &sig, &se);
    if (sig != 0x8000000000000000ULL || se != 0x3fff) return 10;

    /* negative: directed modes flip */
    if (fesetround(FE_UPWARD) != 0) return 11;
    {
        char b[5100];
        size_t n = 0;
        b[n++] = '-';
        strcpy(b + n, sbuf);
        if (d64(strtod(b, 0)) != 0xbff0000000000000ULL) return 12; /* -1.0 */
    }

    if (fesetround(FE_DOWNWARD) != 0) return 13;
    {
        char b[5100];
        size_t n = 0;
        b[n++] = '-';
        strcpy(b + n, sbuf);
        if (d64(strtod(b, 0)) != 0xbff0000000000001ULL) return 14; /* -(1+ulp) */
    }

    if (fesetround(FE_TOWARDZERO) != 0) return 15;
    mkpos();
    if (d64(strtod(sbuf, 0)) != 0x3ff0000000000000ULL) return 16; /* 1.0 */

    if (fesetround(FE_TONEAREST) != 0) return 17;
    if (fegetround() != FE_TONEAREST) return 18;

    printf("cap_round_modes ok\n");
    return 0;
}
