// FEATURES: libc.stdlib.calloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.2: calloc zero-fills the block; a zero member count or zero
 * member size yields NULL or a unique pointer that free accepts. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = calloc(16, 16);
    if (!p)
        return 1;
    for (int i = 0; i < 256; i++)
        if (p[i] != 0)
            return 2;
    for (int i = 0; i < 256; i++)
        p[i] = 0xA5;
    free(p);
    /* a fresh block must be zeroed again, not recycled dirty */
    p = calloc(16, 16);
    if (!p)
        return 3;
    for (int i = 0; i < 256; i++)
        if (p[i] != 0)
            return 4;
    free(p);
    void *z = calloc(0, 8);
    if (z)
        free(z);
    z = calloc(8, 0);
    if (z)
        free(z);
    return 0;
}
