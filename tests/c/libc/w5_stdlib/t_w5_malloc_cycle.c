// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* 200 rounds of allocation and release with varying sizes: the allocator
 * keeps serving fresh blocks and the data survives to the end of a round. */
#include <stdlib.h>

#define ROUNDS 200

int main(void)
{
    unsigned char *p = 0;
    for (int r = 0; r < ROUNDS; r++) {
        size_t sz = (size_t)(16 + (r % 7) * 64);
        unsigned char *q = malloc(sz);
        if (!q)
            return 1;
        for (int i = 0; i < (int)sz; i++)
            q[i] = (unsigned char)(i + r);
        for (int i = 0; i < (int)sz; i++)
            if (q[i] != (unsigned char)(i + r))
                return 2;
        free(p);
        p = q;
    }
    free(p);
    return 0;
}
