// FEATURES: libc.tgmath.sin libc.tgmath.sqrt libc.tgmath.pow libc.tgmath.fabs
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* C23 7.22 p4: integer arguments are promoted; the double version runs */
    CHK(sin(0) == 0.0);
    CHK(sin(1) - 0.84147098480789650665 < 1e-15 && 0.84147098480789650665 - sin(1) < 1e-15);
    CHK(sqrt(4) == 2.0);
    CHK(sqrt(16) == 4.0);
    CHK(pow(2, 5) == 32.0);
    CHK(fabs(-5) == 5.0);
    /* char / short promote too */
    {
        char c = 1;
        short s = 0;
        CHK(sin(c) == sin(1.0));
        CHK(sqrt(s) == 0.0);
    }
    /* long integer argument: still the double version */
    CHK(sqrt(25L) == 5.0);
    CHK(sqrt(25UL) == 5.0);
    /* the selected return type is double for every integer kind */
    CHK(_Generic(sin(1), double: 1, default: 0));
    CHK(_Generic(sqrt(2u), double: 1, default: 0));
    CHK(_Generic(fabs(3L), double: 1, default: 0));
    printf("0\n");
    return 0;
}
