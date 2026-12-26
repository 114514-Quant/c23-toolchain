// FEATURES: libc.math.exp2 libc.math.exp2f libc.math.exp2l libc.math.exp10 libc.math.exp10f libc.math.exp10l libc.math.log2 libc.math.log2f libc.math.log2l libc.math.log10 libc.math.log10f libc.math.log10l
#include <math.h>
// EXIT: 0
int main(void) {
    if (exp2(10.0) != 1024.0) return 1;
    if (exp2(0.0) != 1.0) return 2;
    if (exp2(-1.0) != 0.5) return 3;
    if (exp2f(4.0f) != 16.0f) return 4;
    if (exp2l(3.0L) != 8.0L) return 5;
    if (exp10(2.0) != 100.0) return 6;
    if (exp10(0.0) != 1.0) return 7;
    if (exp10f(2.0f) != 100.0f) return 8;
    if (exp10l(1.0L) != 10.0L) return 9;
    if (log2(8.0) != 3.0) return 10;
    if (log2(1.0) != 0.0) return 11;
    if (log2(0.5) != -1.0) return 12;
    if (log2f(16.0f) != 4.0f) return 13;
    if (log2l(2.0L) != 1.0L) return 14;
    if (log10(100.0) != 2.0) return 15;
    if (log10(1.0) != 0.0) return 16;
    if (log10(1000.0) != 3.0) return 17;
    if (log10f(100.0f) != 2.0f) return 18;
    if (log10l(10.0L) != 1.0L) return 19;
    /* domain: log of negative -> NaN */
    if (!isnan(log2(-2.0))) return 20;
    if (!isnan(log10(-1.0))) return 21;
    /* log10(0) = -inf, log2(0) = -inf */
    if (!isinf(log2(0.0)) || signbit(log2(0.0)) == 0) return 22;
    if (!isinf(exp2(1e4))) return 23;
    return 0;
}
