// ORACLE: none — exact C23 values (7.12.13.1 fma)
// FEATURES: libc.tgmath.fma
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* fma(x, y, z) == x*y + z without intermediate rounding */
    CHK(fma(2.0, 3.0, 4.0) == 10.0);
    CHK(fma(-2.0, 3.0, 4.0) == -2.0);
    CHK(fma(0.0, 5.0, 7.0) == 7.0);
    CHK(fma(2.5f, 2.0f, 1.0f) == 6.0f);
    CHK(fma(2.5L, 2.0L, 1.0L) == 6.0L);
    CHK(fma(2, 3, 4) == 10.0);      /* integer args -> double version */
    /* fma(0.1, 0.2, 0.0) is the correctly-rounded product, within 1 ulp of 0.02 */
    {
        double r = fma(0.1, 0.2, 0.0);
        CHK(r - 0.02 < 1e-16 && 0.02 - r < 1e-16);
    }
    /* mixed types */
    CHK(_Generic(fma(1.0f, 2.0, 3.0), double: 1, default: 0));
    CHK(_Generic(fma(1.0L, 2.0f, 3.0), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
