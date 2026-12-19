// ORACLE: none — exact C23 values (7.12.6.1 exp)
// FEATURES: libc.tgmath.exp
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(exp(0.0) == 1.0);
    CHK(exp(0.0f) == 1.0f);
    CHK(exp(0.0L) == 1.0L);
    CHK(exp(0) == 1.0);
    /* exp(1) == e */
    {
        double e = 2.71828182845904523536, x = exp(1.0);
        CHK(x - e < 1e-12 && e - x < 1e-12);
    }
    /* exp(-1) == 1/e */
    {
        double x = exp(-1.0), y = 1.0 / 2.71828182845904523536;
        CHK(x - y < 1e-15 && y - x < 1e-15);
    }
    /* exp(x) * exp(-x) == 1 */
    {
        double x = 3.5, d = exp(x) * exp(-x) - 1.0;
        if (d < 0) d = -d;
        CHK(d < 1e-12);
    }
    CHK(_Generic(exp(0.0f), float: 1, default: 0));
    CHK(_Generic(exp(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
