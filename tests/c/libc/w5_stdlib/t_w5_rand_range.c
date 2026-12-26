// FEATURES: libc.stdlib.RAND_MAX libc.stdlib.rand libc.stdlib.srand
// MODE: run
// ORACLE: any
/* C23 7.22.2.1: rand returns values in [0, RAND_MAX] and RAND_MAX is at
 * least 32767. */
#include <stdlib.h>

int main(void)
{
    if (RAND_MAX < 32767)
        return 1;
    srand(12345);
    for (int i = 0; i < 2000; i++) {
        int v = rand();
        if (v < 0 || v > RAND_MAX)
            return 2;
    }
    /* consecutive calls produce at least some variation */
    srand(99);
    int first = rand();
    int same = 1;
    for (int i = 0; i < 64; i++)
        if (rand() != first)
            same = 0;
    if (same)
        return 3; /* 65 identical values in a row: not a PRNG */
    return 0;
}
