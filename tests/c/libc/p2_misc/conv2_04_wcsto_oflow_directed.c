// FEATURES: libc.wchar.wcstod libc.wchar.wcstof libc.wchar.wcstold
// libc.fenv.fesetround
// MODE: run
// EXIT: 0
// wcsto* float conversion shares the strtod core, so the directed-rounding
// overflow fix (clamp to +-max finite instead of +-infinity) applies to the
// wide functions too.
#include <fenv.h>
#include <errno.h>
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
static void bitsl(long double l, unsigned long long *m, unsigned *se) {
    union { long double l; struct { unsigned long long m; unsigned short se; } x; } u;
    u.l = l;
    *m = u.x.m;
    *se = u.x.se;
}

int main(void) {
    unsigned se;
    unsigned long long m;

    if (fesetround(FE_DOWNWARD) != 0) return 1;
    errno = 0;
    if (bits(wcstod(L"1e309", 0)) != 0x7FEFFFFFFFFFFFFFULL) return 2;
    if (errno != ERANGE) return 3;
    errno = 0;
    if (bits(wcstod(L"-1e7000", 0)) != 0xFFF0000000000000ULL) return 4;
    if (errno != ERANGE) return 5;
    errno = 0;
    if (bitsf(wcstof(L"3.5e38", 0)) != 0x7F7FFFFFu) return 6;
    if (errno != ERANGE) return 7;
    errno = 0;
    if (bitsf(wcstof(L"-1e5000", 0)) != 0xFF800000u) return 8; /* -inf */
    if (errno != ERANGE) return 9;
    errno = 0;
    bitsl(wcstold(L"1e5000", 0), &m, &se);
    if (se != 0x7FFE || m != 0xFFFFFFFFFFFFFFFFULL) return 10;
    if (errno != ERANGE) return 11;

    if (fesetround(FE_TOWARDZERO) != 0) return 12;
    errno = 0;
    if (bits(wcstod(L"-1e309", 0)) != 0xFFEFFFFFFFFFFFFFULL) return 13;
    if (errno != ERANGE) return 14;
    errno = 0;
    if (bitsf(wcstof(L"1e5000", 0)) != 0x7F7FFFFFu) return 15;
    if (errno != ERANGE) return 16;

    if (fesetround(FE_TONEAREST) != 0) return 17;
    errno = 0;
    if (bits(wcstod(L"1e309", 0)) != 0x7FF0000000000000ULL) return 18;
    if (errno != ERANGE) return 19;
    return 0;
}
