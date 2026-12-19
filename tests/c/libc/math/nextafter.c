/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.nextafter libc.math.nextafterf libc.math.nextafterl libc.math.nexttoward libc.math.nexttowardf libc.math.nexttowardl libc.math.nextup libc.math.nextupf libc.math.nextupl libc.math.nextdown libc.math.nextdownf libc.math.nextdownl
#include <math.h>
#include <float.h>
// EXIT: 0
int main(void) {
    /* nextafter: move one ulp toward y */
    if (nextafter(1.0, 2.0) != 1.0 + DBL_EPSILON) return 1;
    if (nextafter(1.0, 0.0) != 1.0 - DBL_EPSILON/2.0) return 2;
    if (nextafter(0.0, 1.0) != 5e-324) return 3;   /* smallest subnormal */
    if (nextafterf(1.0f, 2.0f) != 1.0f + FLT_EPSILON) return 4;
    if (nextafterl(1.0L, 2.0L) != 1.0L + 0x1p-63L) return 5;
    /* nextup / nextdown: move away from -inf / +inf */
    if (nextup(1.0) != 1.0 + DBL_EPSILON) return 6;
    if (nextdown(1.0) != 1.0 - DBL_EPSILON/2.0) return 7;
    if (nextup(-1.0) != -1.0 + DBL_EPSILON/2.0) return 8;
    if (nextdown(-1.0) != -1.0 - DBL_EPSILON) return 9;
    if (nextupf(1.0f) != 1.0f + FLT_EPSILON) return 10;
    if (nextdownf(1.0f) != 1.0f - FLT_EPSILON/2.0f) return 11;
    /* zeros: nextup(0) = smallest positive subnormal */
    if (nextup(0.0) != 5e-324) return 12;
    if (nextdown(0.0) != -5e-324) return 13;
    if (nextup(-0.0) != 5e-324) return 14;
    /* infinities are fixed points of nextup/nextdown on the right side */
    if (nextup(INFINITY) != INFINITY) return 15;
    if (nextdown(-INFINITY) != -INFINITY) return 16;
    if (nextdown(INFINITY) != DBL_MAX) return 17;
    if (nextup(-INFINITY) != -DBL_MAX) return 18;
    return 0;
}
