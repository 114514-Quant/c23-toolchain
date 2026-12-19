// FEATURES: libc.stdlib.free_aligned_sized libc.stdlib.aligned_alloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: none
/* C23 7.22.3.4 free_aligned_sized: releases an aligned_alloc block of the
 * given alignment and size.
 * ORACLE: none — glibc 2.39 does not provide free_aligned_sized
 * (C23 7.22.3.4). */
#include <stdlib.h>

int main(void)
{
    unsigned char *a = aligned_alloc(128, 512);
    if (!a)
        return 1;
    for (int i = 0; i < 128; i++)
        a[i] = (unsigned char)i;
    for (int i = 0; i < 128; i++)
        if (a[i] != (unsigned char)i)
            return 2;
    free_aligned_sized(a, 128, 512);
    unsigned char *b = aligned_alloc(128, 512);
    if (!b)
        return 3; /* allocator must keep serving aligned blocks */
    free_aligned_sized(b, 128, 512);
    free_aligned_sized(NULL, 128, 512);
    return 0;
}
