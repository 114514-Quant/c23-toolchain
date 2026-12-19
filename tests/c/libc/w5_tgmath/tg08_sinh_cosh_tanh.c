/* ORACLE: none — exact C23 values (7.12.5.5 acosh, 7.12.5.6 asinh, 7.12.5.7 atanh);
 * acosh/asinh/atanh have no tgmath entry in spec/catalog/libc.json, so FEATURES
 * lists the sinh/sinh/tanh family ids these tests numerically extend. */
// FEATURES: libc.tgmath.sinh libc.tgmath.cosh libc.tgmath.tanh
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* acosh(1) == 0, acosh(cosh(x)) == x for x >= 1 */
    CHK(acosh(1.0) == 0.0);
    CHK(acosh(1.0f) == 0.0f);
    CHK(acosh(1.0L) == 0.0L);
    {
        double x = 2.5;
        double y = acosh(cosh(x));
        CHK(y - x < 1e-12 && x - y < 1e-12);
    }
    /* asinh(0) == 0, odd */
    CHK(asinh(0.0) == 0.0);
    CHK(asinh(-1.5) == -asinh(1.5));
    /* atanh(0) == 0, odd, atanh(1) diverges */
    CHK(atanh(0.0) == 0.0);
    CHK(atanh(0.0f) == 0.0f);
    CHK(atanh(-0.25) == -atanh(0.25));
    /* identity: atanh(x) == 0.5 * (log1p(x) - log1p(-x)) */
    {
        double x = 0.5, a = atanh(x), b = 0.5 * (log1p(x) - log1p(-x));
        CHK(a - b < 1e-12 && b - a < 1e-12);
    }
    /* identity: acosh(x) == log(x + sqrt(x*x - 1)) */
    {
        double x = 3.25, a = acosh(x), b = log(x + sqrt(x * x - 1.0));
        CHK(a - b < 1e-12 && b - a < 1e-12);
    }
    printf("0\n");
    return 0;
}
