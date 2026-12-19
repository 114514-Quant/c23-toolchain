/* ORACLE: glibc 2.34 (roundeven, C23 7.12.9.7; round half to even) */
// FEATURES: libc.math.roundeven libc.math.roundevenf libc.math.roundevenl
#include <math.h>
// EXIT: 0
int main(void) {
    if (roundeven(2.5) != 2.0) return 1;
    if (roundeven(3.5) != 4.0) return 2;
    if (roundeven(-2.5) != -2.0) return 3;
    if (roundeven(-3.5) != -4.0) return 4;
    if (roundeven(0.5) != 0.0) return 5;
    if (roundeven(1.5) != 2.0) return 6;
    if (roundeven(4.5) != 4.0) return 7;
    if (roundeven(-4.5) != -4.0) return 8;
    if (signbit(roundeven(-0.5)) == 0) return 9;
    if (roundeven(2.0) != 2.0) return 10;
    if (roundevenf(2.5f) != 2.0f) return 11;
    if (roundevenf(3.5f) != 4.0f) return 12;
    if (roundevenl(2.5L) != 2.0L) return 13;
    if (roundevenl(3.5L) != 4.0L) return 14;
    return 0;
}
