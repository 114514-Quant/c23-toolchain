// ORACLE: none — exact C23 values (7.12.9.9 trunc)
// FEATURES: libc.tgmath.trunc
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(trunc(2.7) == 2.0);
    CHK(trunc(-2.7) == -2.0);
    CHK(trunc(2.0) == 2.0);
    CHK(trunc(-2.0) == -2.0);
    CHK(trunc(0.9) == 0.0);
    CHK(trunc(-0.9) == -0.0);
    CHK(trunc(2.7f) == 2.0f);
    CHK(trunc(2.7L) == 2.0L);
    printf("0\n");
    return 0;
}
