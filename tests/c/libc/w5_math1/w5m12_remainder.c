/* ORACLE: glibc 2.34 (remainder, C23 7.12.10.2; IEEE 754 remainder, ties to even) */
// FEATURES: libc.math.remainder libc.math.remainderf libc.math.remainderl libc.math.isnan
#include <math.h>
// EXIT: 0
int main(void) {
    if (remainder(6.5, 2.0) != 0.5) return 1;
    if (remainder(7.5, 2.0) != -0.5) return 2;
    if (remainder(-6.5, 2.0) != -0.5) return 3;
    if (remainder(-7.5, 2.0) != 0.5) return 4;
    if (remainder(6.0, 3.0) != 0.0) return 5;
    /* 5/3 = 1.666.., nearest int 2, 5-6 = -1 */
    if (remainder(5.0, 3.0) != -1.0) return 6;
    if (remainder(-5.0, 3.0) != 1.0) return 7;
    /* exact halves tie to even quotient: 9/2 = 4.5 -> q=4, r=1 */
    if (remainder(9.0, 2.0) != 1.0) return 8;
    /* 11/2 = 5.5 -> q=6, r=-1 */
    if (remainder(11.0, 2.0) != -1.0) return 9;
    if (!isnan(remainder(1.0, 0.0))) return 10;
    if (!isnan(remainder((double)INFINITY, 1.0))) return 11;
    if (!isnan(remainder((double)NAN, 1.0))) return 12;
    if (remainderf(6.5f, 2.0f) != 0.5f) return 13;
    if (remainderl(6.5L, 2.0L) != 0.5L) return 14;
    return 0;
}
