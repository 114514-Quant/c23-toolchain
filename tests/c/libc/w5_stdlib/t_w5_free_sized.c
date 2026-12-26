// FEATURES: libc.stdlib.free_sized libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: none
/* C23 7.22.3.4 free_sized: releases a block of the given size like free.
 * ORACLE: none — glibc 2.39 does not provide free_sized (C23 7.22.3.4). */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = malloc(96);
    if (!p)
        return 1;
    for (int i = 0; i < 96; i++)
        p[i] = (unsigned char)(i * 2);
    for (int i = 0; i < 96; i++)
        if (p[i] != (unsigned char)(i * 2))
            return 2;
    free_sized(p, 96);
    /* the allocator keeps working after free_sized */
    unsigned char *q = malloc(96);
    if (!q)
        return 3;
    q[0] = 7;
    free(q);
    /* free_sized(NULL, n) is a no-op like free(NULL) */
    free_sized(NULL, 16);
    return 0;
}
