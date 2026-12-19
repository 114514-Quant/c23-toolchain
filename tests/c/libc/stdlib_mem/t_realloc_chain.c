// FEATURES: libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* Repeated doubling realloc up to 1 MiB keeps all old bytes intact. */
#include <stdlib.h>

int main(void)
{
    unsigned long cap = 1;
    unsigned char *p = malloc(1);
    if (!p)
        return 1;
    p[0] = 0;
    while (cap < (1UL << 20)) {
        unsigned long ncap = cap * 2;
        unsigned char *q = realloc(p, ncap);
        if (!q)
            return 2;
        p = q;
        for (unsigned long i = 0; i < cap; i++)
            if (p[i] != (unsigned char)(i & 0xFF))
                return 3;
        for (unsigned long i = 0; i < ncap; i++)
            p[i] = (unsigned char)(i & 0xFF);
        cap = ncap;
    }
    free(p);
    return 0;
}
