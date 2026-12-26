// FEATURES: libc.stdlib.strtof libc.fenv.fesetround
// MODE: run
// EXIT: 0
// Same contract as strtod, for float: directed rounding modes clamp
// overflow to +-FLT_MAX (both the magnitude clamp and the final rounding
// step), FE_TONEAREST still gives +-HUGE_VALF, errno is ERANGE either way.
#include <fenv.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

static uint32_t bitsf(float f) {
    union { float f; uint32_t u; } x;
    x.f = f;
    return x.u;
}

#define MAXF  0x7F7FFFFFu /* +FLT_MAX */
#define NMAXF 0xFF7FFFFFu /* -FLT_MAX */
#define PINF  0x7F800000u
#define NINF  0xFF800000u

int main(void) {
    errno = 0;
    if (bitsf(strtof("3.5e38", 0)) != PINF) return 1;
    if (errno != ERANGE) return 2;
    errno = 0;
    if (bitsf(strtof("-3.5e38", 0)) != NINF) return 3;
    if (errno != ERANGE) return 4;

    if (fesetround(FE_DOWNWARD) != 0) return 5;
    errno = 0;
    if (bitsf(strtof("3.5e38", 0)) != MAXF) return 6;
    if (errno != ERANGE) return 7;
    errno = 0;
    if (bitsf(strtof("1e5000", 0)) != MAXF) return 8;   /* magnitude clamp */
    if (errno != ERANGE) return 9;
    errno = 0;
    if (bitsf(strtof("0x1p128", 0)) != MAXF) return 10; /* hex round_frac */
    if (errno != ERANGE) return 11;
    errno = 0;
    if (bitsf(strtof("-3.5e38", 0)) != NINF) return 12;
    if (errno != ERANGE) return 13;

    if (fesetround(FE_UPWARD) != 0) return 14;
    errno = 0;
    if (bitsf(strtof("3.5e38", 0)) != PINF) return 15;
    if (errno != ERANGE) return 16;
    errno = 0;
    if (bitsf(strtof("-3.5e38", 0)) != NMAXF) return 17;
    if (errno != ERANGE) return 18;

    if (fesetround(FE_TOWARDZERO) != 0) return 19;
    errno = 0;
    if (bitsf(strtof("3.5e38", 0)) != MAXF) return 20;
    if (errno != ERANGE) return 21;
    errno = 0;
    if (bitsf(strtof("-3.5e38", 0)) != NMAXF) return 22;
    if (errno != ERANGE) return 23;
    errno = 0;
    if (bitsf(strtof("-1e5000", 0)) != NMAXF) return 24;
    if (errno != ERANGE) return 25;

    /* at or below FLT_MAX nothing changes */
    if (fesetround(FE_DOWNWARD) != 0) return 26;
    errno = 0;
    if (bitsf(strtof("3.4028234e38", 0)) != 0x7F7FFFFEu) return 27;
    if (errno != 0) return 28;
    if (fesetround(FE_TONEAREST) != 0) return 29;
    if (bitsf(strtof("1e38", 0)) != 0x7E967699u) return 30;
    return 0;
}
