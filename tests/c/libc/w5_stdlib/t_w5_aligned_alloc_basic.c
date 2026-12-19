// FEATURES: libc.stdlib.aligned_alloc libc.stdlib.free libc.stdint.uintptr_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.2: aligned_alloc returns a pointer aligned to `alignment`
 * for any size — C23 dropped the C11 requirement that size be a multiple
 * of alignment, so odd sizes are valid. */
#include <stdlib.h>
#include <stdint.h>

static int check(size_t align, size_t size)
{
    unsigned char *p = aligned_alloc(align, size);
    if (!p)
        return 1;
    if (((uintptr_t)p & (align - 1)) != 0)
        return 2; /* not aligned as requested */
    for (size_t i = 0; i < size; i += (size > 64 ? 7 : 1))
        p[i] = (unsigned char)i;
    for (size_t i = 0; i < size; i += (size > 64 ? 7 : 1))
        if (p[i] != (unsigned char)i)
            return 3;
    free(p);
    return 0;
}

int main(void)
{
    /* sizes deliberately not multiples of the alignment */
    struct { size_t align, size; } cases[] = {
        { 16, 24 }, { 32, 100 }, { 64, 300 }, { 128, 1000 },
        { 256, 40 }, { 512, 5000 }, { 1024, 2000 }, { 4096, 8192 },
        { 64, 1 },
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        int r = check(cases[i].align, cases[i].size);
        if (r)
            return 10 + i;
    }
    return 0;
}
