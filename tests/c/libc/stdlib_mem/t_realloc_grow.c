// FEATURES: libc.stdlib.realloc libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* realloc to a larger size preserves the original contents. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(16);
    if (!p)
        return 1;
    for (int i = 0; i < 16; i++)
        p[i] = (unsigned char)(i * 7 + 3);
    unsigned char *q = realloc(p, 4096);
    if (!q)
        return 2;
    for (int i = 0; i < 16; i++)
        if (q[i] != (unsigned char)(i * 7 + 3))
            return 3;
    for (int i = 16; i < 4096; i++)
        q[i] = (unsigned char)i;
    for (int i = 16; i < 4096; i++)
        if (q[i] != (unsigned char)i)
            return 4;
    free(q);
    return 0;
}
