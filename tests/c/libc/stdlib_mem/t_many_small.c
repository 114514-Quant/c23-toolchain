// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* 4096 live small blocks keep their contents; freeing in mixed order works. */
#include <stdlib.h>

static unsigned char *ptrs[4096];

int main(void)
{
    for (int i = 0; i < 4096; i++) {
        ptrs[i] = malloc((unsigned long)(i % 64) + 2);
        if (!ptrs[i])
            return 1;
        ptrs[i][0] = (unsigned char)i;
        ptrs[i][(i % 64) + 1] = (unsigned char)(i >> 8);
    }
    for (int i = 0; i < 4096; i++)
        if (ptrs[i][0] != (unsigned char)i || ptrs[i][(i % 64) + 1] != (unsigned char)(i >> 8))
            return 2;
    for (int i = 0; i < 4096; i += 2)
        free(ptrs[i]);
    for (int i = 1; i < 4096; i += 2)
        free(ptrs[i]);
    void *p = malloc(100); /* allocator must still work afterwards */
    if (!p)
        return 3;
    free(p);
    return 0;
}
