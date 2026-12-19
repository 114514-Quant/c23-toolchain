// FEATURES: libc.stdlib.div libc.stdlib.div_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* div truncates toward zero; rem has the sign of the dividend (C99+). */
#include <stdlib.h>

int main(void)
{
    div_t d;
    d = div(7, 2);
    if (d.quot != 3 || d.rem != 1)
        return 1;
    d = div(-7, 2);
    if (d.quot != -3 || d.rem != -1)
        return 2;
    d = div(7, -2);
    if (d.quot != -3 || d.rem != 1)
        return 3;
    d = div(-7, -2);
    if (d.quot != 3 || d.rem != -1)
        return 4;
    d = div(0, 5);
    if (d.quot != 0 || d.rem != 0)
        return 5;
    d = div(1000000000, 7);
    if (d.quot != 142857142 || d.rem != 6)
        return 6;
    return 0;
}
