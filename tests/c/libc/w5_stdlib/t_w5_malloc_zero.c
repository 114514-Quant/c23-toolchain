// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.1: malloc(0) returns NULL or a unique value that can be
 * successfully passed to free; two live zero-size blocks do not alias. */
#include <stdlib.h>

int main(void)
{
    void *p = malloc(0);
    void *q = malloc(0);
    if (p && q && p == q)
        return 1; /* two live zero-size blocks must not alias */
    free(p);
    free(q);
    /* allocator still works after freeing zero-size blocks */
    void *r = malloc(16);
    if (!r)
        return 2;
    free(r);
    return 0;
}
