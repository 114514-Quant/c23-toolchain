// ORACLE: none — exact C23 values (7.12.5.4 tanh)
// FEATURES: libc.tgmath.tanh
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(tanh(0.0) == 0.0);
    CHK(tanh(0.0f) == 0.0f);
    CHK(tanh(0.0L) == 0.0L);
    /* tanh(1) == (e^2 - 1)/(e^2 + 1) */
    {
        double e2 = 7.38905609893065022723;
        double t = tanh(1.0), tx = (e2 - 1.0) / (e2 + 1.0);
        CHK(t - tx < 1e-12 && tx - t < 1e-12);
    }
    /* odd function, |tanh| < 1 */
    CHK(tanh(-2.0) == -tanh(2.0));
    {
        double t = tanh(10.0);      /* 1 - 2e-9: below 1 but very close */
        CHK(t < 1.0 && t > 0.99999999);
    }
    CHK(_Generic(tanh(0.0f), float: 1, default: 0));
    CHK(_Generic(tanh(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
