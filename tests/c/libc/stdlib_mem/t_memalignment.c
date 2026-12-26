// FEATURES: libc.stdlib.memalignment libc.stdlib.malloc libc.stdlib.aligned_alloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* memalignment reports a power-of-two alignment: >= 16 for malloc results
 * (max_align_t), >= the requested alignment for aligned_alloc results. */
#include <stdlib.h>

int main(void)
{
    void *p = malloc(32);
    if (!p)
        return 1;
    size_t m = memalignment(p);
    if (m < 16)
        return 2;
    if ((m & (m - 1)) != 0)
        return 3; /* must be a power of two */
    free(p);
    void *q = aligned_alloc(64, 128);
    if (!q)
        return 4;
    if (memalignment(q) < 64)
        return 5;
    free(q);
    char c;
    if (memalignment(&c) < 1)
        return 6;
    return 0;
}
