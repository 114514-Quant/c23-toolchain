/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.signbit
#include <math.h>
#include <string.h>
#include <float.h>
// EXIT: 0
static double dbits(unsigned long long u) { double d; memcpy(&d, &u, 8); return d; }
static float fbits(unsigned int u) { float f; memcpy(&f, &u, 4); return f; }
static long double lbits(unsigned short se) { long double l; unsigned short w[8]; int i; for (i = 0; i < 8; i++) w[i] = 0; w[4] = se; memcpy(&l, w, 16); return l; }
int main(void) {
    /* double */
    if (signbit(0.0)) return 1;
    if (!signbit(-0.0)) return 2;
    if (signbit(1.0)) return 3;
    if (!signbit(-1.0)) return 4;
    if (signbit((double)INFINITY)) return 5;
    if (!signbit(-(double)INFINITY)) return 6;
    if (!signbit(-DBL_TRUE_MIN)) return 7;
    if (signbit(DBL_TRUE_MIN)) return 8;
    if (!signbit(dbits(0xfff8000000000000ULL))) return 9;   /* -qNaN */
    if (signbit(dbits(0x7ff8000000000000ULL))) return 10;   /* +qNaN */
    /* float */
    if (signbit(0.0f)) return 11;
    if (!signbit(-0.0f)) return 12;
    if (!signbit(-1.0f)) return 13;
    if (!signbit(fbits(0xffc00000u))) return 14;            /* -qNaN float */
    if (signbit(fbits(0x7fc00000u))) return 15;             /* +qNaN float */
    /* long double */
    if (signbit(0.0L)) return 16;
    if (!signbit(-0.0L)) return 17;
    if (signbit(1.0L)) return 18;
    if (!signbit(-1.0L)) return 19;
    if (!signbit(lbits(0xffff))) return 20;                 /* -qNaN long double */
    if (signbit(lbits(0x7fff))) return 21;                  /* +qNaN long double */
    return 0;
}
