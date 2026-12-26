/* ORACLE: none (glibc 2.34 lacks exp10m1/exp2m1/logp1/log2p1/log10p1) */
// FEATURES: libc.math.exp10m1 libc.math.exp10m1f libc.math.exp10m1l libc.math.exp2m1 libc.math.exp2m1f libc.math.exp2m1l libc.math.logp1 libc.math.logp1f libc.math.logp1l libc.math.log2p1 libc.math.log2p1f libc.math.log2p1l libc.math.log10p1 libc.math.log10p1f libc.math.log10p1l
#include <math.h>
// EXIT: 0
int main(void) {
    /* exp10m1(x) = 10^x - 1, accurate near 0 */
    if (exp10m1(0.0) != 0.0) return 1;
    if (exp10m1(1.0) != 9.0) return 2;
    if (exp10m1(-1.0) != -0.9) return 3;
    /* correctly rounded value 0x1.759da48bd8d94p-99; allow a few ulp */
    if (fabs(exp10m1(1e-30) - 0x1.759da48bd8d94p-99) > 0x1p-50 * 0x1.759da48bd8d94p-99) return 4;
    if (exp10m1f(0.0f) != 0.0f) return 5;
    if (exp10m1f(1.0f) != 9.0f) return 6;
    if (exp10m1l(0.0L) != 0.0L) return 7;

    /* exp2m1(x) = 2^x - 1 */
    if (exp2m1(0.0) != 0.0) return 8;
    if (exp2m1(1.0) != 1.0) return 9;
    if (exp2m1(-1.0) != -0.5) return 10;
    if (exp2m1(10.0) != 1023.0) return 11;
    if (exp2m1(1e-30) != 1e-30 * 0.69314718055994530942) return 12;
    if (exp2m1f(1.0f) != 1.0f) return 13;
    if (exp2m1l(-1.0L) != -0.5L) return 14;

    /* logp1(x) = log(1+x) */
    if (logp1(0.0) != 0.0) return 15;
    if (logp1(1.0) != 0.69314718055994530942) return 16;
    if (logp1(1e-30) != 1e-30) return 17;
    if (logp1f(0.0f) != 0.0f) return 18;
    if (logp1l(0.0L) != 0.0L) return 19;

    /* log2p1(x) = log2(1+x) */
    if (log2p1(0.0) != 0.0) return 20;
    if (log2p1(1.0) != 1.0) return 21;
    if (log2p1(1e-30) != 1e-30 / 0.69314718055994530942) return 22;
    if (log2p1f(1.0f) != 1.0f) return 23;
    if (log2p1l(0.0L) != 0.0L) return 24;

    /* log10p1(x) = log10(1+x) */
    if (log10p1(0.0) != 0.0) return 25;
    if (log10p1(9.0) != 1.0) return 26;
    /* correctly rounded value 0x1.19df8c47c4894p-101; allow a few ulp */
    if (fabs(log10p1(1e-30) - 0x1.19df8c47c4894p-101) > 0x1p-50 * 0x1.19df8c47c4894p-101) return 27;
    if (log10p1f(0.0f) != 0.0f) return 28;
    if (log10p1l(9.0L) != 1.0L) return 29;
    return 0;
}
