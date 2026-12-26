// FEATURES: libc.stdlib.ldiv libc.stdlib.lldiv
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.6.2: ldiv and lldiv truncate toward zero; boundaries near
 * LONG_MIN+1 / LLONG_MIN+1 (the INT_MIN/-1 style overflow cases are UB and
 * excluded). */
#include <stdlib.h>
#include <limits.h>

int main(void)
{
    ldiv_t a = ldiv(1000000L, 7L);
    if (a.quot != 142857L || a.rem != 1L)
        return 1;
    ldiv_t b = ldiv(-1000000L, 7L);
    if (b.quot != -142857L || b.rem != -1L)
        return 2;
    ldiv_t c = ldiv(LONG_MIN + 1L, 2L);
    if (c.quot != (LONG_MIN + 1L) / 2L || c.rem != -1L)
        return 3;
    if (c.quot * 2L + c.rem != LONG_MIN + 1L)
        return 4;

    lldiv_t d = lldiv(1000000000000LL, 9LL);
    if (d.quot != 111111111111LL || d.rem != 1LL)
        return 5;
    lldiv_t e = lldiv(-1000000000000LL, 9LL);
    if (e.quot != -111111111111LL || e.rem != -1LL)
        return 6;
    lldiv_t f = lldiv(LLONG_MIN + 1LL, 3LL);
    if (f.quot * 3LL + f.rem != LLONG_MIN + 1LL)
        return 7;
    if (f.rem <= -3LL || f.rem >= 3LL)
        return 8;
    return 0;
}
