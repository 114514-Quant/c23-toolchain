// FEATURES: libc.stdlib.realloc libc.stdlib.free libc.stdlib.malloc
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.5: realloc(p, 0) either releases the object and returns a
 * null pointer, or returns a unique pointer that can be passed to free
 * (implementation-defined); the allocator keeps working afterwards. */
#include <stdlib.h>

int main(void)
{
    void *p = malloc(64);
    if (!p)
        return 1;
    void *r = realloc(p, 0);
    if (r)
        free(r); /* unique-pointer outcome: release it explicitly */
    void *q = malloc(64);
    if (!q)
        return 2; /* allocator must still serve new blocks */
    ((unsigned char *)q)[0] = 1;
    ((unsigned char *)q)[63] = 2;
    free(q);
    return 0;
}
