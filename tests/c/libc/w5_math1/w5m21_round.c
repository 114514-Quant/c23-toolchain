/* ORACLE: glibc 2.34 (round, C23 7.12.9.16; half away from zero) */
// FEATURES: libc.math.round libc.math.roundf libc.math.roundl
#include <math.h>
// EXIT: 0
int main(void) {
    if (round(2.5) != 3.0) return 1;
    if (round(3.5) != 4.0) return 2;
    if (round(-2.5) != -3.0) return 3;
    if (round(-3.5) != -4.0) return 4;
    if (round(2.4) != 2.0) return 5;
    if (round(2.6) != 3.0) return 6;
    if (round(0.4) != 0.0) return 7;
    if (signbit(round(-0.4)) == 0) return 8;
    if (round(0.0) != 0.0) return 9;
    if (signbit(round(-0.0)) == 0) return 10;
    if (roundf(2.5f) != 3.0f) return 11;
    if (roundl(2.5L) != 3.0L) return 12;
    return 0;
}
