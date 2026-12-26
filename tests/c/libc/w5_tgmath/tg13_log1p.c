// ORACLE: none — exact C23 values (7.12.6.5 log1p)
// FEATURES: libc.tgmath.log1p
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(log1p(0.0) == 0.0);
    CHK(log1p(0.0f) == 0.0f);
    CHK(log1p(0.0L) == 0.0L);
    /* log1p(x) == log(1 + x) */
    {
        double x = 0.75, a = log1p(x), b = log(1.0 + x);
        CHK(a - b < 1e-15 && b - a < 1e-15);
    }
    /* accuracy near 0: log1p(x) ~ x */
    {
        double x = 1e-12, m = log1p(x);
        CHK(m > x / 2.0 && m <= x * 1.0000000001);
    }
    /* log1p(-0.5) == log(0.5) */
    {
        double a = log1p(-0.5), b = log(0.5);
        CHK(a - b < 1e-15 && b - a < 1e-15);
    }
    CHK(_Generic(log1p(0.0f), float: 1, default: 0));
    CHK(_Generic(log1p(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
