// ORACLE: none — exact C23 values (7.12.4.14 atan2)
// FEATURES: libc.tgmath.atan2
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(atan2(0.0, 1.0) == 0.0);
    CHK(atan2(0.0f, 1.0f) == 0.0f);
    CHK(atan2(0.0L, 1.0L) == 0.0L);
    /* atan2(0, -1) == pi */
    {
        double pi = 3.14159265358979323846, a = atan2(0.0, -1.0);
        CHK(a - pi < 1e-12 && pi - a < 1e-12);
    }
    /* atan2(1, 1) == pi/4 */
    {
        double p4 = 0.78539816339744830962, a = atan2(1.0, 1.0);
        CHK(a - p4 < 1e-12 && p4 - a < 1e-12);
    }
    /* atan2(y, x) == atan(y/x) for x > 0 (within tolerance) */
    {
        double y = 2.5, x = 1.25, d = atan2(y, x) - atan(y / x);
        if (d < 0) d = -d;
        CHK(d < 1e-12);
    }
    /* common type of mixed float/double args picks the double version */
    CHK(_Generic(atan2(1.0f, 2.0), double: 1, default: 0));
    CHK(_Generic(atan2(1.0L, 2.0f), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
