/* ORACLE: glibc 2.34 (nextafter/nexttoward, C23 7.12.11.3; zero-sign follows y) */
// FEATURES: libc.math.nextafter libc.math.nextafterf libc.math.nextafterl libc.math.nexttoward libc.math.nexttowardf libc.math.nexttowardl
#include <math.h>
#include <float.h>
// EXIT: 0
int main(void) {
    if (nextafter(0.0, 1.0) != 0x1p-1074) return 1;
    if (nextafter(-0.0, 1.0) != 0x1p-1074) return 2;
    if (nextafter(0.0, -1.0) != -0x1p-1074) return 3;
    if (nextafter(-0.0, -1.0) != -0x1p-1074) return 4;
    /* zero result takes the sign of y */
    if (!signbit(nextafter(0.0, -0.0))) return 5;
    if (signbit(nextafter(-0.0, 0.0))) return 6;
    if (nextafter(1.0, 1.0) != 1.0) return 7;
    if (nextafter(1.0, 2.0) != 0x1.0000000000001p+0) return 8;
    if (nextafter(1.0, 0.0) != 0x1.fffffffffffffp-1) return 9;
    if (nextafter((double)DBL_MAX, (double)INFINITY) != (double)INFINITY) return 10;
    if (nextafter((double)INFINITY, 0.0) != (double)DBL_MAX) return 11;
    if (nextafterf(0.0f, 1.0f) != 0x1p-149f) return 12;
    if (nextafterf(1.0f, 2.0f) != 0x1.000002p+0f) return 13;
    if (nextafterl(0.0L, 1.0L) != 0x1p-16445L) return 14;
    if (nextafterl(0x1p-16445L, 0.0L) != 0.0L) return 15;
    if (nexttoward(1.0, 2.0L) != 0x1.0000000000001p+0) return 16;
    if (nexttowardf(0.0f, 1.0L) != 0x1p-149f) return 17;
    return 0;
}
