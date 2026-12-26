// FEATURES: libc.stdlib.ldiv libc.stdlib.lldiv libc.stdlib.ldiv_t libc.stdlib.lldiv_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* ldiv/lldiv follow the same truncation rules as div. */
#include <stdlib.h>

int main(void)
{
    ldiv_t d = ldiv(-100000000000L, 7);
    if (d.quot != -14285714285L || d.rem != -5)
        return 1;
    lldiv_t e = lldiv(9000000000000000000LL, 3);
    if (e.quot != 3000000000000000000LL || e.rem != 0)
        return 2;
    e = lldiv(-9000000000000000001LL, 3);
    if (e.quot != -3000000000000000000LL || e.rem != -1)
        return 3;
    d = ldiv(42L, 5L);
    if (d.quot != 8 || d.rem != 2)
        return 4;
    return 0;
}
