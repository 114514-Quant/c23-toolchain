// FEATURES: libc.stdlib.aligned_alloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* aligned_alloc honors the requested alignment and is writable. */
#include <stdlib.h>

int main(void)
{
    static const struct { unsigned long align, size; } cases[] = {
        { 32, 96 }, { 64, 64 }, { 64, 128 }, { 256, 512 }, { 4096, 4096 },
    };
    for (int k = 0; k < 5; k++) {
        unsigned char *p = aligned_alloc(cases[k].align, cases[k].size);
        if (!p)
            return 1;
        if ((unsigned long)p % cases[k].align != 0)
            return 2;
        for (unsigned long j = 0; j < cases[k].size; j++)
            p[j] = 0x5C;
        for (unsigned long j = 0; j < cases[k].size; j++)
            if (p[j] != 0x5C)
                return 3;
        free(p);
    }
    return 0;
}
