// FEATURES: libc.stdlib.calloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* calloc memory is zero-initialized (small and 1 MiB blocks). */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = calloc(16, 16);
    if (!p)
        return 1;
    for (int i = 0; i < 256; i++)
        if (p[i] != 0)
            return 2;
    free(p);
    unsigned char *q = calloc(1, 1UL << 20);
    if (!q)
        return 3;
    for (unsigned long i = 0; i < (1UL << 20); i++)
        if (q[i] != 0)
            return 4;
    free(q);
    return 0;
}
