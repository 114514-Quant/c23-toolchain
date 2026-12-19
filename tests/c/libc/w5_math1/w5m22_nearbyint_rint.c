/* ORACLE: glibc 2.34 (nearbyint/rint, C23 7.12.9.13-15; default RN mode, ties to even) */
// FEATURES: libc.math.nearbyint libc.math.nearbyintf libc.math.nearbyintl libc.math.rint libc.math.rintf libc.math.rintl
#include <math.h>
// EXIT: 0
int main(void) {
    if (nearbyint(2.5) != 2.0) return 1;
    if (nearbyint(3.5) != 4.0) return 2;
    if (nearbyint(-2.5) != -2.0) return 3;
    if (nearbyint(-3.5) != -4.0) return 4;
    if (nearbyint(0.5) != 0.0) return 5;
    if (nearbyint(1.5) != 2.0) return 6;
    if (rint(2.5) != 2.0) return 7;
    if (rint(3.5) != 4.0) return 8;
    if (rint(-2.5) != -2.0) return 9;
    if (rint(-3.5) != -4.0) return 10;
    if (nearbyintf(2.5f) != 2.0f) return 11;
    if (rintf(2.5f) != 2.0f) return 12;
    if (nearbyintl(2.5L) != 2.0L) return 13;
    if (rintl(2.5L) != 2.0L) return 14;
    return 0;
}
