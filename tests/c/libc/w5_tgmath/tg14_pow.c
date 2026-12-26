// ORACLE: none — exact C23 values (7.12.6.5 pow)
// FEATURES: libc.tgmath.pow
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(pow(2.0, 10.0) == 1024.0);
    CHK(pow(2.0f, 3.0f) == 8.0f);
    CHK(pow(2.0L, 3.0L) == 8.0L);
    CHK(pow(3, 4) == 81.0);          /* integer args -> double version */
    CHK(pow(0.0, 0.0) == 1.0);
    CHK(pow(1.0, 12345.0) == 1.0);
    CHK(pow(-2.0, 3.0) == -8.0);     /* odd integer exponent */
    CHK(pow(-2.0, 2.0) == 4.0);
    CHK(pow(4.0, 0.5) == 2.0);
    CHK(pow(0.5, -1.0) == 2.0);
    /* mixed types: usual arithmetic conversions pick the common type */
    CHK(_Generic(pow(2.0f, 3.0), double: 1, default: 0));
    CHK(_Generic(pow(2.0f, 3.0L), long double: 1, default: 0));
    CHK(_Generic(pow(2, 3), double: 1, default: 0));
    printf("0\n");
    return 0;
}
