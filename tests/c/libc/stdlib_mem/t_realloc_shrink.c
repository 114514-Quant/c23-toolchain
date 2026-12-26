// FEATURES: libc.stdlib.realloc libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* realloc to a smaller size keeps the first bytes intact. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(4096);
    if (!p)
        return 1;
    for (int i = 0; i < 4096; i++)
        p[i] = (unsigned char)(i ^ 0x5A);
    unsigned char *q = realloc(p, 64);
    if (!q)
        q = p; /* on failure the original block stays valid */
    for (int i = 0; i < 64; i++)
        if (q[i] != (unsigned char)(i ^ 0x5A))
            return 2;
    free(q);
    return 0;
}
