// ORACLE: none — exact C23 values (7.12.10.3 scalbn via ldexp macro)
// FEATURES: libc.tgmath.ldexp
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* ldexp(x, n) == x * 2^n, exact for these values */
    CHK(ldexp(1.0, 3) == 8.0);
    CHK(ldexp(1.5, 4) == 24.0);
    CHK(ldexp(-2.5, 2) == -10.0);
    CHK(ldexp(0.0, 100) == 0.0);
    CHK(ldexp(3.0f, 2) == 12.0f);
    CHK(ldexp(1.5L, 3) == 12.0L);
    CHK(ldexp(5, 3) == 40.0);       /* integer arg -> double version */
    /* negative n */
    CHK(ldexp(8.0, -3) == 1.0);
    CHK(ldexp(1.0, -1) == 0.5);
    /* round-trip with frexp */
    {
        int e;
        double m = frexp(24.0, &e);
        CHK(ldexp(m, e) == 24.0);
    }
    CHK(_Generic(ldexp(1.0f, 2), float: 1, default: 0));
    CHK(_Generic(ldexp(1.0L, 2), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
