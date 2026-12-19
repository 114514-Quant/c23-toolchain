// ORACLE: none — exact C23 values (7.12.9.7 round; halfway cases away from zero)
// FEATURES: libc.tgmath.round
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(round(2.5) == 3.0);
    CHK(round(-2.5) == -3.0);
    CHK(round(2.4) == 2.0);
    CHK(round(-2.4) == -2.0);
    CHK(round(3.5) == 4.0);
    CHK(round(0.5) == 1.0);
    CHK(round(-0.5) == -1.0);
    CHK(round(0.0) == 0.0);
    CHK(round(2.5f) == 3.0f);
    CHK(round(2.5L) == 3.0L);
    CHK(round(3) == 3.0);
    /* round is idempotent */
    CHK(round(round(2.7)) == round(2.7));
    printf("0\n");
    return 0;
}
