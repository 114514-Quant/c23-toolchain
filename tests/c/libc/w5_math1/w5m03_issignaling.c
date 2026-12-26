/* ORACLE: glibc 2.39 (issignaling, C23 7.12.3.7) */
// FEATURES: libc.math.issignaling libc.math.isnan
#include <math.h>
#include <string.h>
// EXIT: 0
static double dnan(unsigned long long u) { double d; memcpy(&d, &u, 8); return d; }
static float fnan(unsigned int u) { float f; memcpy(&f, &u, 4); return f; }
static long double lnan(unsigned short se, unsigned long long m) {
    long double l; unsigned short w[8]; int i;
    for (i = 0; i < 4; i++) w[i] = (unsigned short)(m >> (16 * i));
    w[4] = se; w[5] = w[6] = w[7] = 0;
    __builtin_memcpy(&l, w, 16);
    return l;
}
int main(void) {
    /* double: quiet NaNs are not signaling */
    if (issignaling(dnan(0x7ff8000000000000ULL))) return 1;   /* +qNaN */
    if (issignaling(dnan(0xfff8000000000000ULL))) return 2;   /* -qNaN */
    if (!issignaling(dnan(0x7ff0000000000001ULL))) return 3;  /* +sNaN */
    if (!issignaling(dnan(0x7ff7ffffffffffffULL))) return 4;  /* sNaN, max payload */
    if (!issignaling(dnan(0xfff0000000000001ULL))) return 5;  /* -sNaN */
    if (issignaling(dnan(0x7ff0000000000000ULL))) return 6;   /* +inf */
    if (issignaling(dnan(0x0000000000000000ULL))) return 7;   /* +0 */
    if (issignaling(dnan(0x3ff0000000000000ULL))) return 8;   /* 1.0 */
    /* float */
    if (issignaling(fnan(0x7fc00000u))) return 9;             /* qNaN */
    if (!issignaling(fnan(0x7f800001u))) return 10;           /* sNaN */
    if (!issignaling(fnan(0x7fbfffffu))) return 11;           /* sNaN, max payload */
    if (issignaling(fnan(0x7f800000u))) return 12;            /* inf */
    /* long double (x87 80-bit): quiet bit is mantissa bit 62 */
    if (issignaling(lnan(0x7fff, 0xc000000000000000ULL))) return 13;  /* qNaN */
    if (!issignaling(lnan(0x7fff, 0x8000000000000001ULL))) return 14; /* sNaN */
    if (issignaling(lnan(0x7fff, 0x8000000000000000ULL))) return 15;  /* inf (x87: explicit integer bit set) */
    return 0;
}
