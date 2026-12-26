/* ORACLE: glibc 2.34 (floor/ceil, C23 7.12.9.8-9) */
// FEATURES: libc.math.floor libc.math.floorf libc.math.floorl libc.math.ceil libc.math.ceilf libc.math.ceill
#include <math.h>
// EXIT: 0
int main(void) {
    if (floor(2.7) != 2.0) return 1;
    if (floor(-2.7) != -3.0) return 2;
    if (floor(2.0) != 2.0) return 3;
    if (signbit(floor(-0.0)) == 0) return 4;
    if (signbit(floor(-0.1)) == 0) return 5;
    if (ceil(2.1) != 3.0) return 6;
    if (ceil(-2.1) != -2.0) return 7;
    if (ceil(2.0) != 2.0) return 8;
    if (signbit(ceil(-0.0)) == 0) return 9;
    if (floorf(2.7f) != 2.0f) return 10;
    if (ceilf(2.1f) != 3.0f) return 11;
    if (floorl(2.7L) != 2.0L) return 12;
    if (ceill(2.1L) != 3.0L) return 13;
    return 0;
}
