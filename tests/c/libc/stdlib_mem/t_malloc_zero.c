// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* malloc(0) returns NULL or a unique pointer; both are freeable.
 * free(NULL) is a no-op. */
#include <stdlib.h>

int main(void)
{
    void *p = malloc(0);
    free(p); /* NULL or unique pointer: both must be accepted */
    void *q = malloc(0);
    if (q != NULL)
        free(q);
    free(NULL);
    free(NULL);
    return 0;
}
