// FEATURES: libc.stdlib.aligned_alloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* Small power-of-two alignments (1..8) with sizes that are multiples. */
#include <stdlib.h>

int main(void)
{
    static const struct { unsigned long align, size; } cases[] = {
        { 1, 5 }, { 2, 6 }, { 4, 12 }, { 8, 24 },
    };
    for (int k = 0; k < 4; k++) {
        unsigned char *p = aligned_alloc(cases[k].align, cases[k].size);
        if (!p)
            return 1;
        if ((unsigned long)p % cases[k].align != 0)
            return 2;
        for (unsigned long j = 0; j < cases[k].size; j++)
            p[j] = (unsigned char)(j + k);
        for (unsigned long j = 0; j < cases[k].size; j++)
            if (p[j] != (unsigned char)(j + k))
                return 3;
        free(p);
    }
    return 0;
}
