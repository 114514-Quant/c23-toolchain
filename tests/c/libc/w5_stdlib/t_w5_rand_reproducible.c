// FEATURES: libc.stdlib.rand libc.stdlib.srand
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.2: srand(seed) restarts the pseudo-random sequence, so the same
 * seed reproduces the same sequence of values. */
#include <stdlib.h>

int main(void)
{
    int a[32];

    srand(7);
    for (int i = 0; i < 32; i++)
        a[i] = rand();
    srand(7);
    for (int i = 0; i < 32; i++)
        if (rand() != a[i])
            return 1; /* sequence not reproducible for the same seed */
    return 0;
}
