// FEATURES: libc.stdlib.malloc libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* Interleaved alloc/free/realloc keeps surviving blocks intact. */
#include <stdlib.h>

static unsigned char *ptrs[2048];

int main(void)
{
    for (int i = 0; i < 2048; i++) {
        ptrs[i] = malloc((unsigned long)(i % 128) + 1);
        if (!ptrs[i])
            return 1;
        ptrs[i][0] = (unsigned char)i;
    }
    for (int i = 0; i < 2048; i += 3) {
        free(ptrs[i]);
        ptrs[i] = NULL;
    }
    for (int i = 0; i < 2048; i++)
        if (ptrs[i] && ptrs[i][0] != (unsigned char)i)
            return 2;
    for (int i = 1; i < 2048; i += 97) {
        if (!ptrs[i])
            continue; /* freed earlier: not a survivor */
        unsigned char *q = realloc(ptrs[i], 256);
        if (!q)
            return 3;
        if (q[0] != (unsigned char)i)
            return 4;
        ptrs[i] = q;
    }
    for (int i = 0; i < 2048; i++)
        free(ptrs[i]);
    return 0;
}
