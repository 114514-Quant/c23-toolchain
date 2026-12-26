/* ORACLE: glibc 2.34 (lround/llround, C23 7.12.9.17-20; half away from zero) */
// FEATURES: libc.math.lround libc.math.lroundf libc.math.lroundl libc.math.llround libc.math.llroundf libc.math.llroundl
#include <math.h>
// EXIT: 0
int main(void) {
    if (lround(0.5) != 1L) return 1;
    if (lround(-0.5) != -1L) return 2;
    if (lround(4.7) != 5L) return 3;
    if (lround(-4.7) != -5L) return 4;
    if (lround(4.5) != 5L) return 5;
    if (lround(-4.5) != -5L) return 6;
    if (llround(0.5) != 1LL) return 7;
    if (llround(-0.5) != -1LL) return 8;
    if (lroundf(0.5f) != 1L) return 9;
    if (lroundl(0.5L) != 1L) return 10;
    if (llroundf(0.5f) != 1LL) return 11;
    if (llroundl(0.5L) != 1L) return 12;
    return 0;
}
