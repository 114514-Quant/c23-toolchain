// FEATURES: libc.stdlib.div_t libc.stdlib.ldiv_t libc.stdlib.lldiv_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.6.2: div_t, ldiv_t and lldiv_t carry quot and rem members of
 * the corresponding integer types. */
#include <stdlib.h>
#include <stddef.h>

int main(void)
{
    div_t d;
    ldiv_t ld;
    lldiv_t lld;

    d.quot = 3;
    d.rem = 1;
    if (d.quot != 3 || d.rem != 1)
        return 1;
    ld.quot = -3;
    ld.rem = -1;
    if (ld.quot != -3 || ld.rem != -1)
        return 2;
    lld.quot = 1234567890123LL;
    lld.rem = -987654321098LL;
    if (lld.quot != 1234567890123LL || lld.rem != -987654321098LL)
        return 3;

    /* member types match the corresponding integer types */
    if (sizeof d.quot != sizeof(int) || sizeof d.rem != sizeof(int))
        return 4;
    if (sizeof ld.quot != sizeof(long) || sizeof ld.rem != sizeof(long))
        return 5;
    if (sizeof lld.quot != sizeof(long long) || sizeof lld.rem != sizeof(long long))
        return 6;

    /* the types are usable as object types */
    div_t arr[2] = { { 1, 2 }, { 3, 4 } };
    if (arr[0].quot != 1 || arr[1].rem != 4)
        return 7;
    return 0;
}
