// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* 64 interleaved allocations of increasing sizes stay distinct and
 * independently writable until all are freed. */
#include <stdlib.h>

#define N 64

int main(void)
{
    unsigned char *blk[N];
    for (int i = 0; i < N; i++) {
        blk[i] = malloc((size_t)(i + 1));
        if (!blk[i])
            return 1;
        for (int j = 0; j <= i; j++)
            blk[i][j] = (unsigned char)(i * 7 + j);
    }
    for (int i = 0; i < N; i++)
        for (int j = 0; j <= i; j++)
            if (blk[i][j] != (unsigned char)(i * 7 + j))
                return 2;
    for (int i = 0; i < N; i++)
        for (int k = i + 1; k < N; k++)
            if (blk[i] == blk[k])
                return 3; /* live blocks must not overlap */
    for (int i = 0; i < N; i++)
        free(blk[i]);
    return 0;
}
