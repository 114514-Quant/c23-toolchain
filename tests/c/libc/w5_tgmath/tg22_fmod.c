// ORACLE: none — exact C23 values (7.12.10.1 fmod)
// FEATURES: libc.tgmath.fmod
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(fmod(7.0, 3.0) == 1.0);
    CHK(fmod(-7.0, 3.0) == -1.0);    /* sign of the dividend */
    CHK(fmod(7.0, -3.0) == 1.0);
    CHK(fmod(-7.0, -3.0) == -1.0);
    CHK(fmod(0.0, 3.0) == 0.0);
    CHK(fmod(6.5, 2.5) == 1.5);
    CHK(fmod(7.5f, 3.0f) == 1.5f);
    CHK(fmod(7.0L, 3.0L) == 1.0L);
    CHK(fmod(9, 4) == 1.0);
    CHK(fmod(10.0, 4.0) == 2.0);
    printf("0\n");
    return 0;
}
