// FEATURES: libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.5: growing a block preserves the old contents up to the old
 * size; the grown tail is writable. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(32);
    if (!p)
        return 1;
    for (int i = 0; i < 32; i++)
        p[i] = (unsigned char)(i + 1);
    unsigned char *q = realloc(p, 160);
    if (!q)
        return 2;
    for (int i = 0; i < 32; i++)
        if (q[i] != (unsigned char)(i + 1))
            return 3; /* old contents lost while growing */
    for (int i = 32; i < 160; i++)
        q[i] = (unsigned char)(i * 3);
    for (int i = 32; i < 160; i++)
        if (q[i] != (unsigned char)(i * 3))
            return 4;
    free(q);
    return 0;
}
