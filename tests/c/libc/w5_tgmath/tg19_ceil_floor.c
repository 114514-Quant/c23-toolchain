// ORACLE: none — exact C23 values (7.12.9.1 ceil, 7.12.9.2 floor)
// FEATURES: libc.tgmath.ceil libc.tgmath.floor
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* ceil */
    CHK(ceil(2.3) == 3.0);
    CHK(ceil(-2.3) == -2.0);
    CHK(ceil(2.0) == 2.0);
    CHK(ceil(-0.0) == -0.0);
    CHK(ceil(2.3f) == 3.0f);
    CHK(ceil(2.3L) == 3.0L);
    CHK(ceil(3) == 3.0);
    /* floor */
    CHK(floor(2.7) == 2.0);
    CHK(floor(-2.7) == -3.0);
    CHK(floor(2.0) == 2.0);
    CHK(floor(2.7f) == 2.0f);
    CHK(floor(-2.7L) == -3.0L);
    /* ceil(x) == -floor(-x) for non-integral x */
    CHK(ceil(1.25) == -floor(-1.25));
    printf("0\n");
    return 0;
}
