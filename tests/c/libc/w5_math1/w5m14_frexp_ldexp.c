/* ORACLE: glibc 2.34 (frexp/ldexp, C23 7.12.11.1-2) */
// FEATURES: libc.math.frexp libc.math.frexpf libc.math.frexpl libc.math.ldexp libc.math.ldexpf libc.math.ldexpl
#include <math.h>
// EXIT: 0
int main(void) {
    int e;
    if (frexp(48.0, &e) != 0.75 || e != 6) return 1;
    if (frexp(-48.0, &e) != -0.75 || e != 6) return 2;
    if (frexp(0.0, &e) != 0.0 || e != 0) return 3;
    if (signbit(frexp(-0.0, &e)) == 0 || e != 0) return 4;
    if (frexp((double)INFINITY, &e) != (double)INFINITY) return 5;
    if (!isnan(frexp((double)NAN, &e))) return 6;
    if (frexp(0x1p-1074, &e) != 0.5 || e != -1073) return 7;
    if (frexp(0x1p-1022, &e) != 0.5 || e != -1021) return 8;
    if (frexpf(48.0f, &e) != 0.75f || e != 6) return 9;
    if (frexpl(48.0L, &e) != 0.75L || e != 6) return 10;
    if (frexpl(0x1p-16445L, &e) != 0.5L || e != -16444) return 11;
    /* ldexp */
    if (ldexp(1.0, 10) != 1024.0) return 20;
    if (ldexp(1.0, -10) != 0x1p-10) return 21;
    if (ldexp(0.0, 100) != 0.0) return 22;
    if (ldexp(3.0, 0) != 3.0) return 23;
    if (ldexpf(1.0f, 10) != 1024.0f) return 24;
    if (ldexpl(1.0L, 10) != 1024.0L) return 25;
    if (ldexpl(1.0L, -16445) != 0x1p-16445L) return 26;
    return 0;
}
