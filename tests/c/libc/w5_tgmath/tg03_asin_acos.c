// ORACLE: none — exact C23 values (7.12.4.11 asin, 7.12.4.12 acos)
// FEATURES: libc.tgmath.asin libc.tgmath.acos
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(asin(0.0) == 0.0);
    CHK(acos(1.0) == 0.0);
    CHK(asin(0.0f) == 0.0f);
    CHK(acos(1.0f) == 0.0f);
    CHK(asin(0.0L) == 0.0L);
    CHK(acos(1.0L) == 0.0L);
    /* asin(1) == pi/2, acos(0) == pi/2 */
    {
        double p2 = 1.57079632679489661923;
        double a = asin(1.0), b = acos(0.0);
        if (a - p2 > 1e-12 || p2 - a > 1e-12) return 2;
        if (b - p2 > 1e-12 || p2 - b > 1e-12) return 3;
    }
    /* asin(x) + acos(x) == pi/2 */
    {
        double x = 0.3, s = asin(x) + acos(x), p2 = 1.57079632679489661923;
        if (s - p2 > 1e-12 || p2 - s > 1e-12) return 4;
    }
    CHK(_Generic(asin(0.0f), float: 1, default: 0));
    CHK(_Generic(acos(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
