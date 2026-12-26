// ORACLE: none — exact C23 values (7.12.4.4 tan)
// FEATURES: libc.tgmath.tan
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(tan(0.0f) == 0.0f);
    CHK(tan(0.0) == 0.0);
    CHK(tan(0.0L) == 0.0L);
    CHK(tan(0) == 0.0);
    /* tan(pi/4) == 1 within tolerance */
    {
        double t = tan(0.78539816339744830962);
        if (t < 0.9999999999 || t > 1.0000000001) return 2;
    }
    /* odd function */
    {
        double t = tan(-1.5);
        if (t != -tan(1.5)) return 3;
    }
    CHK(_Generic(tan(0.0f), float: 1, default: 0));
    CHK(_Generic(tan(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
