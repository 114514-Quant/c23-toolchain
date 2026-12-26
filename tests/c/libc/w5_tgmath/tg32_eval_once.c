// FEATURES: libc.tgmath.sqrt libc.tgmath.pow libc.tgmath.frexp
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
/* 7.22 p4: a type-generic macro evaluates each argument exactly once. */
static int calls = 0;
static double getx(void) { ++calls; return 4.0; }
static double gety(void) { ++calls; return 3.0; }
int main(void) {
    /* single-argument macro: one evaluation */
    if (sqrt(getx()) != 2.0) return 1;
    if (calls != 1) return 2;
    /* two-argument macro: each argument evaluated once */
    calls = 0;
    if (pow(getx(), gety()) != 64.0) return 3;
    if (calls != 2) return 4;
    /* the controlling expression of the internal _Generic is not evaluated */
    {
        int e;
        calls = 0;
        (void)frexp(getx(), &e);
        if (calls != 1) return 5;
    }
    /* argument used twice inside the macro still evaluates once */
    calls = 0;
    if (sqrt(getx()) != 2.0) return 6;
    if (calls != 1) return 7;
    printf("0\n");
    return 0;
}
