// FEATURES: libc.stdlib.strtold libc.fenv.fesetround
// MODE: run
// EXIT: 0
// Same contract as strtod, for long double: directed rounding modes clamp
// overflow to +-LDBL_MAX (both the magnitude clamp and the final rounding
// step), FE_TONEAREST still gives +-infinity, errno is ERANGE either way.
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdlib.h>

static void bitsl(long double l, unsigned long long *m, unsigned *se) {
    union { long double l; struct { unsigned long long m; unsigned short se; } x; } u;
    u.l = l;
    *m = u.x.m;
    *se = u.x.se;
}

#define LMAX  (0x7FFEu)  /* exponent field of +LDBL_MAX */
#define LMAXM (0xFFFFFFFFFFFFFFFFULL)
#define LPINF (0x7FFFu)  /* +inf */
#define LNINF (0xFFFFu)  /* -inf */
#define LNMAX (0xFFFEu)  /* -LDBL_MAX */

int main(void) {
    unsigned se;
    unsigned long long m;

    /* FE_TONEAREST keeps the historical +-infinity result */
    errno = 0;
    bitsl(strtold("1e5000", 0), &m, &se);
    if (se != LPINF || m != 0x8000000000000000ULL) return 1;
    errno = 0;
    bitsl(strtold("-1e5000", 0), &m, &se);
    if (se != LNINF || m != 0x8000000000000000ULL) return 2;
    if (errno != ERANGE) return 3;

    if (fesetround(FE_DOWNWARD) != 0) return 4;
    errno = 0;
    bitsl(strtold("1e5000", 0), &m, &se);        /* magnitude clamp */
    if (se != LMAX || m != LMAXM) return 5;
    if (errno != ERANGE) return 6;
    errno = 0;
    bitsl(strtold("1e4933", 0), &m, &se);        /* round_frac path */
    if (se != LMAX || m != LMAXM) return 7;
    if (errno != ERANGE) return 8;
    errno = 0;
    bitsl(strtold("0x1p20000", 0), &m, &se);     /* hex clamp */
    if (se != LMAX || m != LMAXM) return 9;
    if (errno != ERANGE) return 10;
    errno = 0;
    bitsl(strtold("-1e5000", 0), &m, &se);
    if (se != LNINF || m != 0x8000000000000000ULL) return 11; /* -inf */
    if (errno != ERANGE) return 12;

    if (fesetround(FE_UPWARD) != 0) return 13;
    errno = 0;
    bitsl(strtold("1e5000", 0), &m, &se);
    if (se != LPINF || m != 0x8000000000000000ULL) return 14; /* +inf */
    if (errno != ERANGE) return 15;
    errno = 0;
    bitsl(strtold("-1e4933", 0), &m, &se);
    if (se != LNMAX || m != LMAXM) return 16;                 /* -LDBL_MAX */
    if (errno != ERANGE) return 17;

    if (fesetround(FE_TOWARDZERO) != 0) return 18;
    errno = 0;
    bitsl(strtold("1e5000", 0), &m, &se);
    if (se != LMAX || m != LMAXM) return 19;
    if (errno != ERANGE) return 20;
    errno = 0;
    bitsl(strtold("-1e5000", 0), &m, &se);
    if (se != LNMAX || m != LMAXM) return 21;
    if (errno != ERANGE) return 22;

    /* at or below LDBL_MAX nothing changes */
    if (fesetround(FE_DOWNWARD) != 0) return 23;
    errno = 0;
    bitsl(strtold("1.18973149535723176502e4932", 0), &m, &se);
    if (se != LMAX || m != LMAXM - 1) return 24; /* just below LDBL_MAX: rounds down one ulp */
    if (errno != 0) return 25;
    if (fesetround(FE_TONEAREST) != 0) return 26;
    bitsl(strtold("1e4932", 0), &m, &se);
    if (se == LPINF) return 27; /* 1e4932 stays finite */
    return 0;
}
