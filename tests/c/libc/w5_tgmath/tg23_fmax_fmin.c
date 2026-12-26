/* ORACLE: none — exact C23 values (7.12.9.4 fmax, 7.12.9.5 fmin) */
// FEATURES: libc.tgmath.fmax libc.tgmath.fmin
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(fmax(2.0, 3.0) == 3.0);
    CHK(fmax(-2.0, -3.0) == -2.0);
    CHK(fmin(2.0, 3.0) == 2.0);
    CHK(fmin(-2.0, -3.0) == -3.0);
    CHK(fmax(2.5f, 3.5f) == 3.5f);
    CHK(fmin(2.5f, 3.5f) == 2.5f);
    CHK(fmax(2.5L, 3.5L) == 3.5L);
    CHK(fmax(2, 3) == 3.0);
    CHK(fmin(2, 3) == 2.0);
    /* fmax(+0, -0) compares equal to zero either way */
    CHK(fmax(0.0, -0.0) == 0.0);
    CHK(fmin(0.0, -0.0) == 0.0);
    /* fmax/fmin return the non-NaN operand */
    CHK(fmax(1.0, 2.0) == 2.0 && fmin(1.0, 2.0) == 1.0);
    /* mixed types */
    CHK(_Generic(fmax(1.0f, 2.0), double: 1, default: 0));
    CHK(_Generic(fmin(1.0L, 2.0f), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
