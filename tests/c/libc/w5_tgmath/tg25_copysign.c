// ORACLE: none — exact C23 values (7.12.10.2 copysign)
// FEATURES: libc.tgmath.copysign
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(copysign(2.0, 3.0) == 2.0);
    CHK(copysign(2.0, -3.0) == -2.0);
    CHK(copysign(-2.0, 3.0) == 2.0);
    CHK(copysign(-2.0, -3.0) == -2.0);
    CHK(copysign(2.5f, -1.0f) == -2.5f);
    CHK(copysign(2.5L, -1.0L) == -2.5L);
    CHK(copysign(2, -3) == -2.0);   /* integer args -> double version */
    /* sign of zero is what matters */
    CHK(copysign(1.0, 0.0) == 1.0);
    CHK(copysign(1.0, -0.0) == -1.0);
    CHK(_Generic(copysign(1.0f, 1.0f), float: 1, default: 0));
    printf("0\n");
    return 0;
}
