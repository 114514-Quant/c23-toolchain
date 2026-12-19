// FEATURES: libc.stdlib.div
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.6.2: for every representable case, n == quot*d + rem and the
 * remainder has the sign of the dividend (UB cases excluded). */
#include <stdlib.h>
#include <limits.h>

int main(void)
{
    int ns[] = { 0, 1, 7, -7, 13, -13, 100, -100, INT_MAX, INT_MIN + 1, -1, 12345, -54321 };
    int ds[] = { 1, 2, 3, -3, 7, -7, 1000, -1000 };
    for (unsigned i = 0; i < sizeof(ns) / sizeof(ns[0]); i++) {
        for (unsigned j = 0; j < sizeof(ds) / sizeof(ds[0]); j++) {
            int q = ns[i] / ds[j], r = ns[i] % ds[j];
            div_t x = div(ns[i], ds[j]);
            if (x.quot != q || x.rem != r)
                return 1;
            if (x.quot * ds[j] + x.rem != ns[i])
                return 2;
            if (x.rem != 0 && ((x.rem < 0) != (ns[i] < 0)))
                return 3;
        }
    }
    return 0;
}
