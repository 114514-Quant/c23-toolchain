// FEATURES: libc.stdlib.malloc libc.stdlib.free libc.stddef.size_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* malloc returns a distinct, writable block for each live allocation. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(64);
    if (!p)
        return 1;
    for (int i = 0; i < 64; i++)
        p[i] = (unsigned char)(i * 3 + 1);
    for (int i = 0; i < 64; i++)
        if (p[i] != (unsigned char)(i * 3 + 1))
            return 2;
    unsigned char *q = malloc(64);
    if (!q)
        return 3;
    if (q == p)
        return 4; /* live allocations must not overlap */
    for (int i = 0; i < 64; i++)
        q[i] = (unsigned char)~i;
    for (int i = 0; i < 64; i++)
        if (p[i] != (unsigned char)(i * 3 + 1))
            return 5; /* writing q must not disturb p */
    free(p);
    free(q);
    return 0;
}
