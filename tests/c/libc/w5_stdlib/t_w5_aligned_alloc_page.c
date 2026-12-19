// FEATURES: libc.stdlib.aligned_alloc libc.stdlib.free libc.stdint.uintptr_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.2: page-aligned allocation; the whole object is writable and
 * the allocator keeps working after release. */
#include <stdlib.h>
#include <stdint.h>

int main(void)
{
    unsigned char *p = aligned_alloc(4096, 3 * 4096);
    if (!p)
        return 1;
    if (((uintptr_t)p & (size_t)4095) != 0)
        return 2; /* not page aligned */
    for (size_t i = 0; i < 3 * 4096; i += 4096)
        p[i] = 0x5A;
    p[3 * 4096 - 1] = 0xA5;
    if (p[0] != 0x5A || p[4096] != 0x5A || p[2 * 4096] != 0x5A)
        return 3;
    if (p[3 * 4096 - 1] != 0xA5)
        return 4;
    free(p);
    unsigned char *q = aligned_alloc(4096, 4096);
    if (!q)
        return 5;
    free(q);
    return 0;
}
