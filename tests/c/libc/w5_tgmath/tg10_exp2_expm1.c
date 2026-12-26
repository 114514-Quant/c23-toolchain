// ORACLE: none — exact C23 values (7.12.6.2 exp2, 7.12.6.3 expm1)
// FEATURES: libc.tgmath.exp2 libc.tgmath.expm1
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* exp2: exact powers of two */
    CHK(exp2(0.0) == 1.0);
    CHK(exp2(3.0) == 8.0);
    CHK(exp2(-1.0) == 0.5);
    CHK(exp2(10.0) == 1024.0);
    CHK(exp2(2.0f) == 4.0f);
    CHK(exp2(3.0L) == 8.0L);
    CHK(exp2(4) == 16.0);
    /* expm1: exp(x) - 1 computed accurately near 0 */
    CHK(expm1(0.0) == 0.0);
    CHK(expm1(0.0f) == 0.0f);
    {
        double x = 1e-10, m = expm1(x);
        /* must be close to x, not to 0 (the naive exp(x)-1 loses the value) */
        CHK(m > x / 2.0 && m <= x * 1.0000000001);
    }
    /* expm1(x) == exp(x) - 1 for moderate x */
    {
        double x = 0.5, d = expm1(x) - (exp(x) - 1.0);
        if (d < 0) d = -d;
        CHK(d < 1e-15);
    }
    printf("0\n");
    return 0;
}
