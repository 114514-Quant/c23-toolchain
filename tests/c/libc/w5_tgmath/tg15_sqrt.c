// ORACLE: none — exact C23 values (7.12.7.5 sqrt)
// FEATURES: libc.tgmath.sqrt
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(sqrt(0.0) == 0.0);
    CHK(sqrt(1.0) == 1.0);
    CHK(sqrt(4.0) == 2.0);
    CHK(sqrt(2.25) == 1.5);
    CHK(sqrt(4.0f) == 2.0f);
    CHK(sqrt(2.25f) == 1.5f);
    CHK(sqrt(4.0L) == 2.0L);
    CHK(sqrt(9) == 3.0);             /* integer arg -> double version */
    /* sqrt(x) * sqrt(x) == x */
    {
        double x = 7.5, d = sqrt(x) * sqrt(x) - x;
        if (d < 0) d = -d;
        CHK(d < 1e-12);
    }
    CHK(_Generic(sqrt(4.0f), float: 1, default: 0));
    CHK(_Generic(sqrt(4.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
