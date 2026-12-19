// FEATURES: libc.stdlib.free_sized libc.stdlib.free_aligned_sized libc.stdlib.malloc libc.stdlib.aligned_alloc
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 free_sized / free_aligned_sized release blocks like free; the
 * allocator keeps working afterwards. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(48);
    if (!p)
        return 1;
    for (int i = 0; i < 48; i++)
        p[i] = (unsigned char)i;
    free_sized(p, 48);
    unsigned char *q = malloc(48);
    if (!q)
        return 2;
    free_sized(q, 48);
    void *a = aligned_alloc(128, 256);
    if (!a)
        return 3;
    free_aligned_sized(a, 128, 256);
    void *b = aligned_alloc(128, 256);
    if (!b)
        return 4;
    free_aligned_sized(b, 128, 256);
    void *c = malloc(64);
    if (!c)
        return 5;
    free(c);
    return 0;
}
