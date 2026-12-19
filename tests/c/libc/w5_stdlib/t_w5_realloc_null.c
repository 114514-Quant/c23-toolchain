// FEATURES: libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.5: realloc(NULL, size) behaves like malloc(size): the block is
 * writable and distinct blocks do not overlap. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = realloc(NULL, 100);
    if (!p)
        return 1;
    for (int i = 0; i < 100; i++)
        p[i] = (unsigned char)i;
    for (int i = 0; i < 100; i++)
        if (p[i] != (unsigned char)i)
            return 2;
    unsigned char *q = realloc(NULL, 32);
    if (!q)
        return 3;
    if (q == p)
        return 4; /* two live blocks must not alias */
    free(p);
    free(q);
    /* realloc(NULL, 0) is malloc(0): NULL or a unique freeable pointer */
    void *z = realloc(NULL, 0);
    if (z)
        free(z);
    return 0;
}
