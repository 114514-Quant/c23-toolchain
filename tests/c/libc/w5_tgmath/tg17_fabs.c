// ORACLE: none — exact C23 values (7.12.7.3 fabs)
// FEATURES: libc.tgmath.fabs
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(fabs(2.5) == 2.5);
    CHK(fabs(-2.5) == 2.5);
    CHK(fabs(-0.0) == 0.0);
    CHK(fabs(2.5f) == 2.5f);
    CHK(fabs(-2.5f) == 2.5f);
    CHK(fabs(2.5L) == 2.5L);
    CHK(fabs(-2.5L) == 2.5L);
    /* integer arg -> double version */
    CHK(fabs(-3) == 3.0);
    CHK(_Generic(fabs(-3), double: 1, default: 0));
    CHK(_Generic(fabs(2.5f), float: 1, default: 0));
    CHK(_Generic(fabs(2.5L), long double: 1, default: 0));
    /* fabs of the largest finite double is itself */
    {
        double big = 1.7976931348623157e308;
        CHK(fabs(-big) == big);
    }
    printf("0\n");
    return 0;
}
