/* ORACLE: glibc 2.34 (FP_INT_TONEAREST/FROMZERO quirks avoided) */
// FEATURES: libc.math.fromfp libc.math.fromfpf libc.math.fromfpl libc.math.ufromfp libc.math.ufromfpf libc.math.ufromfpl libc.math.fromfpx libc.math.fromfpxf libc.math.fromfpxl libc.math.ufromfpx libc.math.ufromfpxf libc.math.ufromfpxl
#include <math.h>
// FP_INT_UPWARD 0, DOWNWARD 1, TONEAREST 2, TONEARESTFROMZERO 3, AWAYFROMZERO 4
// EXIT: 0
int main(void) {
    if (fromfp(2.7, 0, 8) != 3) return 1;    /* upward */
    if (fromfp(2.7, 1, 8) != 2) return 2;    /* downward */
    if (fromfp(2.7, 4, 8) != 3) return 3;    /* away from zero */
    if (fromfp(2.3, 0, 8) != 3) return 4;
    if (fromfp(2.3, 1, 8) != 2) return 5;
    if (fromfp(2.3, 4, 8) != 2) return 6;
    if (fromfp(-2.3, 0, 8) != -2) return 7;
    if (fromfp(-2.3, 1, 8) != -3) return 8;
    if (fromfp(-2.3, 4, 8) != -2) return 9;
    if (fromfp(-2.7, 0, 8) != -2) return 10;
    if (fromfp(-2.7, 1, 8) != -3) return 11;
    if (fromfp(-2.7, 4, 8) != -3) return 12;
    if (fromfp(0.0, 0, 8) != 0) return 13;
    /* unsigned variants: negative results clamp toward 0 */
    if (ufromfp(2.7, 0, 8) != 3) return 14;
    if (ufromfp(2.3, 1, 8) != 2) return 15;
    if (ufromfp(-0.5, 1, 8) != 0) return 16;
    /* width-bounded variants raise invalid instead of clamping on overflow */
    if (fromfpx(2.7, 0, 8) != 3) return 17;
    if (ufromfpx(2.7, 0, 8) != 3) return 18;
    /* float / long double variants */
    if (fromfpf(2.7f, 0, 8) != 3) return 19;
    if (fromfpl(2.7L, 0, 8) != 3) return 20;
    if (ufromfpf(2.7f, 0, 8) != 3) return 21;
    if (ufromfpl(2.7L, 0, 8) != 3) return 22;
    return 0;
}
