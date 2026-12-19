// FEATURES: libc.stdlib.memalignment libc.stdlib.malloc libc.stdlib.aligned_alloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: none
/* C23 7.22.3.9 memalignment: returns the largest power of two that divides
 * the pointer value; 0 for a null pointer.
 * ORACLE: none — glibc 2.39 does not provide memalignment (C23 7.22.3.9). */
#include <stdlib.h>
#include <stddef.h>

int main(void)
{
    if (memalignment(NULL) != 0)
        return 1;
    void *p = malloc(32);
    if (!p)
        return 2;
    size_t m = memalignment(p);
    if (m < 16)
        return 3; /* malloc results are max_align_t aligned */
    if ((m & (m - 1)) != 0)
        return 4; /* must be a power of two */
    free(p);
    void *q = aligned_alloc(512, 128);
    if (!q)
        return 5;
    if (memalignment(q) < 512)
        return 6; /* at least the requested alignment */
    free(q);
    char c;
    if (memalignment(&c) < 1)
        return 7;
    int i;
    if (memalignment(&i) < _Alignof(int))
        return 8;
    return 0;
}
