// ORACLE: none — exact C23 values (7.12.6.4 log)
// FEATURES: libc.tgmath.log
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(log(1.0) == 0.0);
    CHK(log(1.0f) == 0.0f);
    CHK(log(1.0L) == 0.0L);
    CHK(log(1) == 0.0);
    /* log(e) == 1 */
    {
        double x = log(2.71828182845904523536);
        CHK(x - 1.0 < 1e-12 && 1.0 - x < 1e-12);
    }
    /* log(exp(x)) == x */
    {
        double x = 2.5, y = log(exp(x));
        CHK(y - x < 1e-12 && x - y < 1e-12);
    }
    /* log(1/x) == -log(x) */
    {
        double x = 4.0, d = log(1.0 / x) + log(x);
        if (d < 0) d = -d;
        CHK(d < 1e-12);
    }
    CHK(_Generic(log(1.0f), float: 1, default: 0));
    CHK(_Generic(log(1.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
