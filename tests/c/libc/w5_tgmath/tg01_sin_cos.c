// ORACLE: none — exact C23 values (7.12.4.3 sin, 7.12.4.2 cos)
// FEATURES: libc.tgmath.sin libc.tgmath.cos
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
static int fails = 0;
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* float dispatch: sin/cos of 0 are exact */
    CHK(sin(0.0f) == 0.0f);
    CHK(cos(0.0f) == 1.0f);
    /* double */
    CHK(sin(0.0) == 0.0);
    CHK(cos(0.0) == 1.0);
    /* long double */
    CHK(sin(0.0L) == 0.0L);
    CHK(cos(0.0L) == 1.0L);
    /* integer argument promotes to the double version */
    CHK(sin(0) == 0.0);
    CHK(cos(0) == 1.0);
    /* _Generic sees the return type chosen by the tgmath macro */
    CHK(_Generic(sin(0.0f), float: 1, double: 0, long double: 0, default: 0));
    CHK(_Generic(cos(0.0), double: 1, default: 0));
    CHK(_Generic(sin(0.0L), long double: 1, default: 0));
    /* sin(x)^2 + cos(x)^2 == 1 for a non-trivial x */
    {
        double x = 0.7, s = sin(x), c = cos(x);
        double d = s * s + c * c - 1.0;
        if (d < 0) d = -d;
        CHK(d < 1e-12);
    }
    printf("%d\n", fails);
    return 0;
}
