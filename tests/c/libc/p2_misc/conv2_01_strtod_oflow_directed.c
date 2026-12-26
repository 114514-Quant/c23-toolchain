// FEATURES: libc.stdlib.strtod libc.fenv.fesetround libc.errno.errno
// MODE: run
// EXIT: 0
// C23 7.24.1.5p10 + Annex F.5: on overflow strtod returns +-the largest
// finite value under directed rounding modes; only FE_TONEAREST yields
// +-HUGE_VAL.  errno is ERANGE either way.  Both overflow paths are
// covered: the magnitude clamp (1e7000, 0x1p20000) and the final rounding
// step (1e309, 1e400, 0x1p1024).
#include <fenv.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

static uint64_t bits(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    return x.u;
}

#define MAXF  0x7FEFFFFFFFFFFFFFULL /* +DBL_MAX */
#define NMAXF 0xFFEFFFFFFFFFFFFFULL /* -DBL_MAX */
#define PINF  0x7FF0000000000000ULL
#define NINF  0xFFF0000000000000ULL

int main(void) {
    /* FE_TONEAREST keeps the historical +-infinity result */
    errno = 0;
    if (bits(strtod("1e309", 0)) != PINF) return 1;
    if (errno != ERANGE) return 2;
    errno = 0;
    if (bits(strtod("-1e309", 0)) != NINF) return 3;
    if (errno != ERANGE) return 4;
    errno = 0;
    if (bits(strtod("1e5000", 0)) != PINF) return 5;
    if (errno != ERANGE) return 6;

    if (fesetround(FE_DOWNWARD) != 0) return 7;
    errno = 0;
    if (bits(strtod("1e309", 0)) != MAXF) return 8;      /* round_frac path */
    if (errno != ERANGE) return 9;
    errno = 0;
    if (bits(strtod("1e400", 0)) != MAXF) return 10;
    if (errno != ERANGE) return 11;
    errno = 0;
    if (bits(strtod("1e7000", 0)) != MAXF) return 12;    /* magnitude clamp */
    if (errno != ERANGE) return 13;
    errno = 0;
    if (bits(strtod("0x1p1024", 0)) != MAXF) return 14;  /* hex round_frac */
    if (errno != ERANGE) return 15;
    errno = 0;
    if (bits(strtod("0x1p20000", 0)) != MAXF) return 16; /* hex clamp */
    if (errno != ERANGE) return 17;
    errno = 0;
    if (bits(strtod("-1e309", 0)) != NINF) return 18;    /* downward: -inf */
    if (errno != ERANGE) return 19;
    errno = 0;
    if (bits(strtod("-1e7000", 0)) != NINF) return 20;
    if (errno != ERANGE) return 21;

    if (fesetround(FE_UPWARD) != 0) return 22;
    errno = 0;
    if (bits(strtod("1e309", 0)) != PINF) return 23;     /* upward: +inf */
    if (errno != ERANGE) return 24;
    errno = 0;
    if (bits(strtod("-1e309", 0)) != NMAXF) return 25;
    if (errno != ERANGE) return 26;
    errno = 0;
    if (bits(strtod("-1e7000", 0)) != NMAXF) return 27;
    if (errno != ERANGE) return 28;

    if (fesetround(FE_TOWARDZERO) != 0) return 29;
    errno = 0;
    if (bits(strtod("1e309", 0)) != MAXF) return 30;     /* toward zero */
    if (errno != ERANGE) return 31;
    errno = 0;
    if (bits(strtod("-1e309", 0)) != NMAXF) return 32;
    if (errno != ERANGE) return 33;
    errno = 0;
    if (bits(strtod("1e7000", 0)) != MAXF) return 34;
    if (errno != ERANGE) return 35;
    errno = 0;
    if (bits(strtod("-0x1p20000", 0)) != NMAXF) return 36;
    if (errno != ERANGE) return 37;

    /* values at or below DBL_MAX are unaffected in every mode */
    if (fesetround(FE_DOWNWARD) != 0) return 38;
    errno = 0;
    if (bits(strtod("1e308", 0)) != 0x7FE1CCF385EBC89FULL) return 39;
    if (errno != 0) return 40;
    if (bits(strtod("1.7976931348623157e308", 0)) != 0x7FEFFFFFFFFFFFFEULL) return 41;
    if (errno != 0) return 42;
    if (fesetround(FE_TONEAREST) != 0) return 43;
    if (bits(strtod("1e308", 0)) != 0x7FE1CCF385EBC8A0ULL) return 44;
    return 0;
}
