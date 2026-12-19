// FEATURES: libc.stdlib.div
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.6.2: div truncates the quotient toward zero and the remainder
 * takes the sign of the dividend. */
#include <stdlib.h>

static int check(int n, int d, int q, int r)
{
    div_t x = div(n, d);
    if (x.quot != q || x.rem != r)
        return 1;
    return 0;
}

int main(void)
{
    if (check(7, 2, 3, 1))
        return 1;
    if (check(-7, 2, -3, -1))
        return 2; /* truncation toward zero, remainder follows dividend */
    if (check(7, -2, -3, 1))
        return 3;
    if (check(-7, -2, 3, -1))
        return 4;
    if (check(3, 5, 0, 3))
        return 5;
    if (check(-3, 5, 0, -3))
        return 6;
    if (check(0, 5, 0, 0))
        return 7;
    if (check(6, 3, 2, 0))
        return 8;
    if (check(-6, 3, -2, 0))
        return 9;
    return 0;
}
