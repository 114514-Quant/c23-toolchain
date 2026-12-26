// ORACLE: none — exact C23 values (7.12.4.13 atan)
// FEATURES: libc.tgmath.atan
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(atan(0.0) == 0.0);
    CHK(atan(0.0f) == 0.0f);
    CHK(atan(0.0L) == 0.0L);
    CHK(atan(0) == 0.0);
    /* atan(1) == pi/4 */
    {
        double p4 = 0.78539816339744830962, a = atan(1.0);
        if (a - p4 > 1e-12 || p4 - a > 1e-12) return 2;
    }
    /* odd function */
    if (atan(-0.5) != -atan(0.5)) return 3;
    CHK(_Generic(atan(0.0f), float: 1, default: 0));
    CHK(_Generic(atan(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
