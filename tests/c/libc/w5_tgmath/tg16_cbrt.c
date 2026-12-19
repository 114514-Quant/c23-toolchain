// cbrt (7.12.7.2) need not be correctly rounded: non-trivial roots are compared with a tolerance
// FEATURES: libc.tgmath.cbrt
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(cbrt(0.0) == 0.0);
    CHK(cbrt(1.0) == 1.0);
    CHK(cbrt(8.0) == 2.0);
    CHK(cbrt(-8.0) == -2.0);         /* odd root: sign preserved */
    CHK(fabs(cbrt(27.0) - 3.0) < 1e-12);
    CHK(cbrt(8.0f) == 2.0f);
    CHK(cbrt(-8.0f) == -2.0f);
    CHK(fabsl(cbrt(125.0L) - 5.0L) < 1e-15L);
    CHK(cbrt(8) == 2.0);             /* integer arg -> double version */
    CHK(_Generic(cbrt(8.0f), float: 1, default: 0));
    CHK(_Generic(cbrt(8.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
