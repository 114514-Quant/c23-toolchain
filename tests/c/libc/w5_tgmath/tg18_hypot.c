// ORACLE: none — exact C23 values (7.12.7.4 hypot)
// FEATURES: libc.tgmath.hypot
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(hypot(3.0, 4.0) == 5.0);
    CHK(hypot(5.0, 12.0) == 13.0);
    CHK(hypot(0.0, 0.0) == 0.0);
    CHK(hypot(3.0f, 4.0f) == 5.0f);
    CHK(hypot(3.0L, 4.0L) == 5.0L);
    /* integer args -> double version */
    CHK(hypot(3, 4) == 5.0);
    /* hypot(x, 0) == |x| */
    CHK(hypot(-7.0, 0.0) == 7.0);
    /* symmetry */
    CHK(hypot(8.0, 6.0) == hypot(6.0, 8.0));
    /* mixed types pick the common type */
    CHK(_Generic(hypot(3.0f, 4.0), double: 1, default: 0));
    CHK(_Generic(hypot(3.0L, 4.0f), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
