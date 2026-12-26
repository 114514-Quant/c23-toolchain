// FEATURES: libc.stdlib.rand libc.stdlib.srand libc.stdlib.RAND_MAX
// MODE: run
// EXIT: 0
// ORACLE: any
/* Standard-guaranteed properties: rand() is in [0, RAND_MAX], and the
 * same seed reproduces the same sequence. */
#include <stdlib.h>

int main(void)
{
    if (RAND_MAX < 32767)
        return 1;
    srand(12345);
    int v[64];
    for (int i = 0; i < 64; i++) {
        v[i] = rand();
        if (v[i] < 0 || (unsigned)v[i] > (unsigned)RAND_MAX)
            return 2;
    }
    srand(12345);
    for (int i = 0; i < 64; i++)
        if (rand() != v[i])
            return 3;
    return 0;
}
