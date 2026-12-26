// FEATURES: libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.5: shrinking a block preserves the contents up to the new
 * (smaller) size. */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(128);
    if (!p)
        return 1;
    for (int i = 0; i < 128; i++)
        p[i] = (unsigned char)(255 - i);
    unsigned char *q = realloc(p, 40);
    if (!q)
        return 2;
    for (int i = 0; i < 40; i++)
        if (q[i] != (unsigned char)(255 - i))
            return 3; /* contents lost while shrinking */
    free(q);
    return 0;
}
