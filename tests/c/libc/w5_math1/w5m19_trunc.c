/* ORACLE: glibc 2.34 (trunc, C23 7.12.9.22; toward zero) */
// FEATURES: libc.math.trunc libc.math.truncf libc.math.truncl
#include <math.h>
// EXIT: 0
int main(void) {
    if (trunc(2.7) != 2.0) return 1;
    if (trunc(-2.7) != -2.0) return 2;
    if (trunc(0.5) != 0.0) return 3;
    if (signbit(trunc(-0.5)) == 0) return 4;
    if (trunc(-0.0) != 0.0) return 5;
    if (signbit(trunc(-0.0)) == 0) return 6;
    if (trunc(1.0) != 1.0) return 7;
    if (truncf(2.7f) != 2.0f) return 8;
    if (truncl(2.7L) != 2.0L) return 9;
    return 0;
}
