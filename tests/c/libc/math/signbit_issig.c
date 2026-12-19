/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.signbit libc.math.issignaling libc.math.copysign libc.math.copysignf libc.math.copysignl
#include <math.h>
// EXIT: 0
int main(void) {
    /* signbit */
    if (signbit(-1.0) == 0) return 1;
    if (signbit(1.0)) return 2;
    if (signbit(-0.0) == 0) return 3;
    if (signbit(0.0)) return 4;
    if (signbit(-INFINITY) == 0) return 5;
    if (signbit(INFINITY)) return 6;
    if (signbit(-NAN) == 0) return 7;
    if (signbit(-1.0f) == 0) return 8;
    if (signbit(-1.0L) == 0) return 9;

    /* issignaling: NAN macro is quiet */
    if (issignaling(NAN)) return 10;
    if (issignaling(1.0)) return 11;
    if (issignaling(INFINITY)) return 12;

    /* copysign sets the sign bit */
    if (copysign(1.0, -2.0) != -1.0) return 13;
    if (copysign(-1.0, 2.0) != 1.0) return 14;
    if (signbit(copysign(1.0, -0.0)) == 0) return 15;
    if (signbit(copysign(-1.0, 0.0))) return 16;
    if (copysignf(2.0f, -1.0f) != -2.0f) return 17;
    if (copysignl(3.0L, -1.0L) != -3.0L) return 18;
    if (signbit(copysign(NAN, -1.0)) == 0) return 19;
    return 0;
}
