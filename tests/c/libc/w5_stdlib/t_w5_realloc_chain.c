// FEATURES: libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.5: a chain of growing and shrinking reallocs preserves the
 * contents up to the lesser of the old and new sizes at every step. */
#include <stdlib.h>

static unsigned char *step(unsigned char *p, size_t old, size_t next)
{
    unsigned char *q = realloc(p, next);
    if (!q)
        return 0;
    for (size_t i = 0; i < (old < next ? old : next); i++)
        if (q[i] != (unsigned char)(i * 5 + 1))
            return 0;
    for (size_t i = 0; i < next; i++)
        q[i] = (unsigned char)(i * 5 + 1);
    return q;
}

int main(void)
{
    size_t sizes[] = { 16, 64, 256, 32, 512, 128, 4080, 4096, 96 };
    unsigned char *p = malloc(sizes[0]);
    if (!p)
        return 1;
    for (size_t i = 0; i < sizes[0]; i++)
        p[i] = (unsigned char)(i * 5 + 1);
    for (unsigned k = 1; k < sizeof(sizes) / sizeof(sizes[0]); k++) {
        p = step(p, sizes[k - 1], sizes[k]);
        if (!p)
            return 2;
    }
    free(p);
    return 0;
}
