// FEATURES: libc.stdlib.div_t libc.stdlib.ldiv_t libc.stdlib.lldiv_t libc.stddef.size_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* div_t/ldiv_t/lldiv_t have the specified member types and sizes. */
#include <stdlib.h>

int main(void)
{
    if (sizeof(div_t) != 2 * sizeof(int))
        return 1;
    if (sizeof(ldiv_t) != 2 * sizeof(long))
        return 2;
    if (sizeof(lldiv_t) != 2 * sizeof(long long))
        return 3;
    div_t d;
    d.quot = 1;
    d.rem = 2;
    if (d.quot != 1 || d.rem != 2)
        return 4;
    ldiv_t ld;
    ld.quot = 3;
    ld.rem = 4;
    if (ld.quot != 3 || ld.rem != 4)
        return 5;
    lldiv_t lld;
    lld.quot = 5;
    lld.rem = 6;
    if (lld.quot != 5 || lld.rem != 6)
        return 6;
    return 0;
}
